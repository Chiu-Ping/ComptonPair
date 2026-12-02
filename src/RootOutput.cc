#include "RootOutput.hh"

#include "G4AnalysisManager.hh"
#include "G4PhysicalConstants.hh"
#include "G4SystemOfUnits.hh"
#include "RunAction.hh"

#include <algorithm>
#include <array>
#include <cmath>
#include <initializer_list>
#include <map>
#include <random>

namespace {
enum Ntuple {
  GammaInteractions,
  SiPMHits,
  EventSummary,
  EventSelectionDebug,
  ComptonTruthNtuple,
  PairTruthNtuple,
  SiPMWaveforms,
  RawSiPMHits
};

enum ColumnType { Real, Integer, Text };
struct Column {
  const char* name;
  ColumnType type = Real;
};

void BookNtuple(const char* name, const char* title,
                std::initializer_list<Column> columns) {
  auto* analysis = G4AnalysisManager::Instance();
  const auto id = analysis->CreateNtuple(name, title);
  for (const auto& column : columns) {
    switch (column.type) {
      case Real: analysis->CreateNtupleDColumn(id, column.name); break;
      case Integer: analysis->CreateNtupleIColumn(id, column.name); break;
      case Text: analysis->CreateNtupleSColumn(id, column.name); break;
    }
  }
  analysis->FinishNtuple(id);
}

class Row {
public:
  explicit Row(Ntuple id) : fId(id) {}

  template<class... Values>
  void Write(const Values&... values) {
    (Add(values), ...);
    fAnalysis.AddNtupleRow(fId);
  }

private:
  void Add(G4int value) { fAnalysis.FillNtupleIColumn(fId, fColumn++, value); }
  void Add(G4double value) { fAnalysis.FillNtupleDColumn(fId, fColumn++, value); }
  void Add(const G4String& value) { fAnalysis.FillNtupleSColumn(fId, fColumn++, value); }
  void Add(const G4ThreeVector& v) { Add(v.x()); Add(v.y()); Add(v.z()); }

  G4AnalysisManager& fAnalysis = *G4AnalysisManager::Instance();
  Ntuple fId;
  G4int fColumn = 0;
};

constexpr double hitWindowNs = 10000.0;
constexpr double waveformStepNs = 0.05;
constexpr int waveformSamples = 200000;

void AddPulse(std::vector<float>& waveform, double timeNs) {
  // G4Simulation's 0.2 ns rise and 3 ns fall, truncated after 25 ns.
  static const auto pulse = [] {
    std::array<float, 500> samples{};
    for (std::size_t i = 0; i < samples.size(); ++i) {
      const double t = i * waveformStepNs;
      samples[i] = std::exp(-t / 3.0) - std::exp(-t / 0.2);
    }
    return samples;
  }();
  const int first = static_cast<int>(std::floor(timeNs / waveformStepNs));
  for (int i = std::max(0, -first);
       i < std::min(static_cast<int>(pulse.size()), waveformSamples - first); ++i) {
    waveform[first + i] += pulse[i];
  }
}
} // namespace

void RootOutput::Book() {
  auto* analysis = G4AnalysisManager::Instance();
  analysis->SetDefaultFileType("root");
#ifdef G4MULTITHREADED
  analysis->SetNtupleMerging(true);
#endif
  analysis->SetNtupleRowWise(false, true);

  BookNtuple("GammaInteractions", "Gamma interactions in selected events", {
      {"EventID", Integer}, {"PositionX"}, {"PositionY"}, {"PositionZ"},
      {"ScatPhEnergy"}, {"ScatPhDirX"}, {"ScatPhDirY"}, {"ScatPhDirZ"},
      {"ProcessName", Text}, {"VolumeName", Text}, {"TrackGlobalTime"},
      {"SecEleEnergy"}, {"SecEleDirX"}, {"SecEleDirY"}, {"SecEleDirZ"},
      {"IncidentEnergy"}, {"IncidentDirX"}, {"IncidentDirY"}, {"IncidentDirZ"},
      {"ScatterAngle"}, {"TrackID", Integer}, {"ParentID", Integer}, {"StepNumber"},
      {"PreKinE"}, {"PostKinE"}, {"DeltaKinE"}, {"StepEdep"}, {"BGOBarID", Integer},
      {"BGOCenterX"}, {"BGOCenterY"}, {"BGOCenterZ"}, {"RunID", Integer}});
  BookNtuple("SiPMHits", "SiPM hits in selected events", {
      {"EventID", Integer}, {"HitX"}, {"HitY"}, {"HitZ"}, {"HitTime"}, {"Wavelength"},
      {"PhotonType", Integer}, {"TimeSegment", Integer}, {"ParentTrackID", Integer},
      {"VertexVolume", Text}, {"SiPMID", Integer}, {"SmearedHitTime"}, {"PhotonEnergy"},
      {"RunID", Integer}});
  BookNtuple("EventSummary", "Selected events", {
      {"RunID", Integer}, {"EventID", Integer}, {"TotalEdep"}, {"TotalPhotons"},
      {"EdepInCsI"}, {"EdepInBGO"}, {"RawSiPMPhotons", Integer}});
  BookNtuple("EventSelectionDebug", "Selection inputs and result for every event", {
      {"EventID", Integer}, {"ComptonInCsI", Integer}, {"EdepInCsI"}, {"EdepInBGO"},
      {"PhotoelectricInBGO", Integer}, {"PairInCsI", Integer}, {"OtherInteractions", Integer},
      {"InteractionsOutside", Integer}, {"Accepted", Integer}, {"StudyMode", Text},
      {"RunID", Integer}});
  BookNtuple("ComptonTruth", "Selected Compton coincidence truth", {
      {"eventID", Integer}, {"src_x_mm"}, {"src_y_mm"}, {"src_z_mm"},
      {"primary_dir_x"}, {"primary_dir_y"}, {"primary_dir_z"}, {"inc_x"}, {"inc_y"},
      {"inc_z"}, {"inc_E_MeV"}, {"compt_x_mm"}, {"compt_y_mm"}, {"compt_z_mm"},
      {"scat_x"}, {"scat_y"}, {"scat_z"}, {"scat_E_MeV"}, {"elec_x"}, {"elec_y"},
      {"elec_z"}, {"elec_E_MeV"}, {"phot_x_mm"}, {"phot_y_mm"}, {"phot_z_mm"}, {"RunID", Integer}});
  BookNtuple("PairTruth", "Selected pair production and annihilation truth", {
      {"eventID", Integer}, {"src_x_mm"}, {"src_y_mm"}, {"src_z_mm"},
      {"primary_dir_x"}, {"primary_dir_y"}, {"primary_dir_z"}, {"inc_x"}, {"inc_y"},
      {"inc_z"}, {"inc_E_MeV"}, {"pair_x_mm"}, {"pair_y_mm"}, {"pair_z_mm"}, {"pair_time_ns"},
      {"ele_x"}, {"ele_y"}, {"ele_z"}, {"ele_E_MeV"}, {"pos_x"}, {"pos_y"}, {"pos_z"}, {"pos_E_MeV"},
      {"annih_x_mm"}, {"annih_y_mm"}, {"annih_z_mm"}, {"annih_time_ns"},
      {"annih_g1_x"}, {"annih_g1_y"}, {"annih_g1_z"}, {"annih_g1_E_MeV"},
      {"annih_g2_x"}, {"annih_g2_y"}, {"annih_g2_z"}, {"annih_g2_E_MeV"},
      {"nBGO511", Integer}, {"bgo511_E_sum_MeV"}, {"bgo511_1_x_mm"}, {"bgo511_1_y_mm"},
      {"bgo511_1_z_mm"}, {"bgo511_2_x_mm"}, {"bgo511_2_y_mm"}, {"bgo511_2_z_mm"},
      {"AnnihilationRecorded", Integer}, {"RunID", Integer}});

  const auto waveform = analysis->CreateNtuple("SiPMWaveforms", "Sampled SiPM pulses");
  analysis->CreateNtupleIColumn(waveform, "RunID");
  analysis->CreateNtupleIColumn(waveform, "EventID");
  analysis->CreateNtupleIColumn(waveform, "SiPMID");
  analysis->CreateNtupleDColumn(waveform, "SamplePeriodNs");
  analysis->CreateNtupleFColumn(waveform, "Amplitude", fWaveform);
  analysis->FinishNtuple(waveform);
  BookNtuple("RawSiPMHits", "Unfiltered photons with legacy hit coordinates", {
      {"EventID", Integer}, {"HitX"}, {"HitY"}, {"HitZ"}, {"PhotonEnergy"}, {"HitTime"},
      {"PhotonType", Integer}, {"RunID", Integer}});
}

bool RootOutput::Open(const G4String& path, G4int runId, std::uint64_t responseSeed,
                      bool applyPde, const SiPMPDECurve& pdeCurve, bool smearTimes,
                      bool writeWaveforms, bool writeRawHits) {
  fRunId = runId;
  fResponseSeed = responseSeed;
  fApplyPde = applyPde;
  fPdeCurve = pdeCurve;
  fSmearTimes = smearTimes;
  fWriteWaveforms = writeWaveforms;
  fWriteRawHits = writeRawHits;
  return G4AnalysisManager::Instance()->OpenFile(path);
}

bool RootOutput::Close() {
  auto* analysis = G4AnalysisManager::Instance();
  const bool written = analysis->Write();
  const bool closed = analysis->CloseFile();
  return written && closed;
}

void RootOutput::WriteSelection(G4int eventId, const RootEventData& event,
                                const EventSelection& selection) {
  Row(EventSelectionDebug).Write(eventId, selection.comptonInCsI, event.csiEdep / MeV,
      event.bgoEdep / MeV, selection.photoelectricInBGO, selection.pairInCsI,
      static_cast<int>(selection.otherInteractions), static_cast<int>(selection.interactionsOutside),
      static_cast<int>(selection.accepted), G4String(selection.pairMode ? "pair" : "compton"), fRunId);
}

void RootOutput::WriteSelectedEvent(G4int eventId, const RootEventData& event,
                                    const std::vector<OpticalHit>& hits) {
  for (const auto& step : event.interactions) {
    const auto cosAngle = std::clamp(step.incidentDirection.dot(step.scatteredDirection), -1.0, 1.0);
    Row(GammaInteractions).Write(eventId, step.position / mm, step.postEnergy / MeV,
        step.scatteredDirection, step.process, step.volume, step.time / ns,
        step.electronEnergy / MeV, step.electronDirection, step.preEnergy / MeV,
        step.incidentDirection, std::acos(cosAngle), step.trackId, step.parentId,
        static_cast<double>(step.stepNumber), step.preEnergy / MeV, step.postEnergy / MeV,
        (step.preEnergy - step.postEnergy) / MeV, step.energyDeposit / MeV,
        step.bgoBarId, step.bgoCenter / mm, fRunId);
  }

  // Sample the readout independently so ROOT/PDE settings cannot change transport or selection.
  std::seed_seq eventSeed{static_cast<std::uint32_t>(fResponseSeed),
                          static_cast<std::uint32_t>(fResponseSeed >> 32),
                          static_cast<std::uint32_t>(fRunId), static_cast<std::uint32_t>(eventId)};
  std::mt19937 response(eventSeed);
  std::uniform_real_distribution<double> uniform;
  std::normal_distribution<double> timeSmear(0.0, 0.05);
  std::map<int, std::vector<float>> waveforms;
  int detected = 0;
  for (const auto& hit : hits) {
    const double timeNs = hit.time / ns;
    if (fWriteRawHits) {
      Row(RawSiPMHits).Write(eventId, hit.prePosition / mm, hit.energy / eV,
          timeNs, hit.photonType, fRunId);
    }
    if (timeNs > hitWindowNs || hit.energy <= 0) {
      continue;
    }
    const double wavelengthNm = (h_Planck * c_light) / hit.energy / nm;
    if (fApplyPde && uniform(response) >= GetSiPMPDE(wavelengthNm, fPdeCurve)) {
      continue;
    }

    // Keep the same PDE draw sequence when timing smearing is disabled.
    const double timeOffset = timeSmear(response);
    const double smearedTime = fSmearTimes ? timeNs + timeOffset : timeNs;
    const int segment = static_cast<int>(std::floor(timeNs / 5.0)) + 1;
    Row(SiPMHits).Write(eventId, hit.hitPosition / mm, timeNs, wavelengthNm, hit.photonType,
        segment, hit.parentId, hit.vertexVolume, hit.sipmId, smearedTime, hit.energy / eV, fRunId);
    ++detected;
    if (fWriteWaveforms && hit.sipmId >= 0) {
      auto& waveform = waveforms.try_emplace(hit.sipmId, waveformSamples, 0.0f).first->second;
      AddPulse(waveform, smearedTime);
    }
  }
  Row(EventSummary).Write(fRunId, eventId, event.totalEdep / MeV, static_cast<double>(detected),
      event.csiEdep / MeV, event.bgoEdep / MeV, static_cast<int>(hits.size()));

  for (auto& [sipmId, waveform] : waveforms) {
    fWaveform.swap(waveform);
    Row(SiPMWaveforms).Write(fRunId, eventId, sipmId, waveformStepNs);
    fWaveform.clear();
  }
}

void RootOutput::WriteComptonTruth(G4int eventId, const ComptonTruth& t) {
  Row(ComptonTruthNtuple).Write(eventId, t.primaryPosition / mm, t.primaryDirection,
      t.incidentGammaDir, t.incidentGammaEnergy / MeV, t.comptonPosition / mm,
      t.scatteredGammaDir, t.scatteredGammaEnergy / MeV, t.recoilElectronDir,
      t.recoilElectronEnergy / MeV, t.photoelectricPosition / mm, fRunId);
}

void RootOutput::WritePairTruth(G4int eventId, const PairTruth& t) {
  Row(PairTruthNtuple).Write(eventId, t.primaryPosition / mm, t.primaryDirection,
      t.incidentGammaDir, t.incidentGammaEnergy / MeV, t.pairPosition / mm, t.pairTime / ns,
      t.electronDir, t.electronEnergy / MeV, t.positronDir, t.positronEnergy / MeV,
      t.annihilationPosition / mm, t.annihilationTime / ns, t.annihGamma1Dir, t.annihGamma1Energy / MeV,
      t.annihGamma2Dir, t.annihGamma2Energy / MeV, t.nBGO511, t.bgo511EnergySum / MeV,
      t.bgo511Pos1 / mm, t.bgo511Pos2 / mm, static_cast<int>(t.annihilationSet), fRunId);
}
