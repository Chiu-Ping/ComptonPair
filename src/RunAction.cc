
/// RunAction.cc

#include "RunAction.hh"
#include "DetectorConstruction.hh"
#include "PrimaryGeneratorAction.hh"
// #include "Run.hh"

#include "G4AccumulableManager.hh"
#include "G4Run.hh"
#include "G4RunManager.hh"
// #include "G4LogicalVolumeStore.hh"
// #include "G4LogicalVolume.hh"
#include "EventAction.hh"
#include "G4Exception.hh"
#include "G4GenericMessenger.hh"
#include "G4SystemOfUnits.hh"
#include "G4Threading.hh"
#include "G4UnitsTable.hh"
#include "G4Version.hh"
#include "Randomize.hh"
#include <filesystem>
#include <fstream>
#include <cmath>
#include <sstream>
#include <iomanip>
#include <algorithm>
#include <stdexcept>
#include <vector>

G4String RunAction::fOutputPath = "data";
G4String RunAction::fStudyMode = "compton";
G4bool RunAction::fWriteRoot = true;
G4bool RunAction::fWriteText = false;
G4bool RunAction::fWriteCsv = false;
G4bool RunAction::fSiPMPde = true;
G4bool RunAction::fSiPMTimeSmearing = true;
G4bool RunAction::fWriteWaveforms = false;
G4bool RunAction::fWriteRawSiPMHits = false;
G4String RunAction::fRootFileName = "CompatonPair.root";
G4String RunAction::fActiveRootFile;
std::uint64_t RunAction::fResponseSeed = 0;

namespace {
G4String pdeCurveFile = "builtin";
SiPMPDECurve activePdeCurve;

SiPMPDECurve ReadPdeCurve(const G4String& path) {
  std::ifstream input(path.c_str());
  if (!input) throw std::runtime_error("Cannot open SiPM PDE curve " + path);

  SiPMPDECurve curve;
  std::string line;
  unsigned lineNumber = 0;
  while (std::getline(input, line)) {
    ++lineNumber;
    const auto first = line.find_first_not_of(" \t\r");
    if (first == std::string::npos || line[first] == '#') continue;

    std::istringstream row(line);
    double wavelength, pde;
    char separator;
    if (!(row >> wavelength >> separator >> pde) || separator != ',' ||
        (row >> std::ws).peek() != std::char_traits<char>::eof() ||
        !std::isfinite(wavelength) || wavelength <= 0 || !std::isfinite(pde) ||
        pde < 0 || pde > 1 || (!curve.empty() && wavelength <= curve.back().first)) {
      throw std::runtime_error("Invalid SiPM PDE curve " + path + " at line " +
          std::to_string(lineNumber) + ". Expected increasing wavelength_nm and PDE in [0,1].");
    }
    curve.emplace_back(wavelength, pde);
  }
  if (input.bad() || curve.size() < 2) {
    throw std::runtime_error("Expected at least two readable SiPM PDE samples in " + path);
  }
  return curve;
}

std::filesystem::path ReserveRootFile(const std::filesystem::path& requested,
                                     G4int runId, std::filesystem::path& reservation) {
  namespace fs = std::filesystem;
  const auto base = requested.extension() == ".root"
      ? requested.stem().string() : requested.filename().string();
  const std::string stem = base + "_run" + std::to_string(runId);
  fs::create_directories(requested.parent_path());
  for (unsigned suffix = 0; ; ++suffix) {
    auto name = suffix == 0 ? stem : stem + "_" + std::to_string(suffix);
    const auto path = requested.parent_path() / (name + ".root");
    const auto lock = path.string() + ".lock";
    if (fs::create_directory(lock)) {
      if (!fs::exists(path)) {
        reservation = lock;
        return path;
      }
      fs::remove(lock);
    }
  }
}
} // namespace

void RunAction::AppendPairTruthToCombinedFile(G4int eventID, const PairTruth& t) {
  std::ostringstream oss;
  oss << std::fixed << std::setprecision(6);
  oss << eventID << ","
      << t.primaryPosition.x() / mm << "," << t.primaryPosition.y() / mm << "," << t.primaryPosition.z() / mm << ","
      << t.primaryDirection.x() << "," << t.primaryDirection.y() << "," << t.primaryDirection.z() << ","
      << t.incidentGammaDir.x() << "," << t.incidentGammaDir.y() << "," << t.incidentGammaDir.z() << ","
      << t.incidentGammaEnergy / MeV << ","
      << t.pairPosition.x() / mm << "," << t.pairPosition.y() / mm << "," << t.pairPosition.z() / mm << ","
      << t.pairTime / ns << ","
      << t.electronDir.x() << "," << t.electronDir.y() << "," << t.electronDir.z() << ","
      << t.electronEnergy / MeV << ","
      << t.positronDir.x() << "," << t.positronDir.y() << "," << t.positronDir.z() << ","
      << t.positronEnergy / MeV << ","
      << t.annihilationPosition.x() / mm << "," << t.annihilationPosition.y() / mm << "," << t.annihilationPosition.z() / mm << ","
      << t.annihilationTime / ns << ","
      << t.annihGamma1Dir.x() << "," << t.annihGamma1Dir.y() << "," << t.annihGamma1Dir.z() << ","
      << t.annihGamma1Energy / MeV << ","
      << t.annihGamma2Dir.x() << "," << t.annihGamma2Dir.y() << "," << t.annihGamma2Dir.z() << ","
      << t.annihGamma2Energy / MeV << ","
      << t.nBGO511 << "," << t.bgo511EnergySum / MeV << ","
      << t.bgo511Pos1.x() / mm << "," << t.bgo511Pos1.y() / mm << "," << t.bgo511Pos1.z() / mm << ","
      << t.bgo511Pos2.x() / mm << "," << t.bgo511Pos2.y() / mm << "," << t.bgo511Pos2.z() / mm
      << std::endl;

  std::string threadFile = GetOutputPathString() + "/truth_pair_thread_"
                         + std::to_string(G4Threading::G4GetThreadId()) + ".csv";
  std::ofstream out(threadFile, std::ios::app);
  if (out.is_open()) {
    out << oss.str();
    out.close();
  }
}
//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

RunAction::RunAction() : G4UserRunAction() {

#ifdef G4MULTITHREADED
  if (G4Threading::IsMasterThread()) {
#endif
    fMessenger = new G4GenericMessenger(this, "/output/", "Output control");
    fMessenger->DeclareProperty(
        "path", fOutputPath,
        "Set output directory for event information files.");
    fMessenger->DeclareProperty(
        "studyMode", fStudyMode,
        "Set study mode: compton or pair.");
    fMessenger->DeclareProperty("writeRoot", fWriteRoot, "Write a ROOT file for the run.")
        .SetStates(G4State_Idle).SetToBeBroadcasted(false);
    fMessenger->DeclareProperty("writeText", fWriteText, "Write legacy per-event text files.")
        .SetStates(G4State_Idle).SetToBeBroadcasted(false);
    fMessenger->DeclareProperty("writeCsv", fWriteCsv, "Write the legacy combined truth CSV.")
        .SetStates(G4State_Idle).SetToBeBroadcasted(false);
    fMessenger->DeclareProperty("fileName", fRootFileName,
        "Set the ROOT file base name relative to /output/path or as an absolute path.")
        .SetStates(G4State_Idle).SetToBeBroadcasted(false);
    fMessenger->DeclareProperty("sipmPDE", fSiPMPde, "Apply wavelength-dependent PDE to ROOT SiPM hits.")
        .SetStates(G4State_Idle).SetToBeBroadcasted(false);
    fMessenger->DeclareProperty("sipmPDECurve", pdeCurveFile,
        "Use a wavelength_nm,PDE_fraction CSV for ROOT hits, or builtin for the default curve.")
        .SetStates(G4State_Idle).SetToBeBroadcasted(false);
    fMessenger->DeclareProperty("sipmTimeSmearing", fSiPMTimeSmearing,
        "Apply 50 ps Gaussian timing smearing to ROOT SiPM hits and waveforms.")
        .SetStates(G4State_Idle).SetToBeBroadcasted(false);
    fMessenger->DeclareProperty("sipmWaveforms", fWriteWaveforms, "Save sampled SiPM waveforms in ROOT.")
        .SetStates(G4State_Idle).SetToBeBroadcasted(false);
    fMessenger->DeclareProperty("writeRawSiPMHits", fWriteRawSiPMHits,
        "Save the same unfiltered photon records as the legacy text output in ROOT.")
        .SetStates(G4State_Idle).SetToBeBroadcasted(false);
#ifdef G4MULTITHREADED
  }
#endif

  // Register accumulable to the accumulable manager
  G4AccumulableManager *accumulableManager = G4AccumulableManager::Instance();

#if G4VERSION_NUMBER >= 1130
  accumulableManager->Register(fEdep);
  accumulableManager->Register(fEdep2);
  accumulableManager->Register(fnPhotons);
  accumulableManager->Register(fnPhotons2);
#else
  accumulableManager->RegisterAccumulable(fEdep);
  accumulableManager->RegisterAccumulable(fEdep2);
  accumulableManager->RegisterAccumulable(fnPhotons);
  accumulableManager->RegisterAccumulable(fnPhotons2);
#endif
  fRootOutput.Book();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......
RunAction::~RunAction() { delete fMessenger; }

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......
void RunAction::BeginOfRunAction(const G4Run* run) {
  //  G4cout<<"11111"<< G4endl;
  // inform the runManager to save random number seed
  G4RunManager::GetRunManager()->SetRandomNumberStore(false);
  if (fWriteRoot || fWriteText || fWriteCsv) {
    std::filesystem::create_directories(GetOutputPathString());
  }

  // reset accumulables to their initial values
  G4AccumulableManager *accumulableManager = G4AccumulableManager::Instance();
  accumulableManager->Reset();

  if (fWriteRoot) {
    if (IsMaster()) {
      activePdeCurve.clear();
      if (fSiPMPde && pdeCurveFile != "builtin") {
        try {
          activePdeCurve = ReadPdeCurve(pdeCurveFile);
        } catch (const std::runtime_error& error) {
          G4Exception("RunAction::BeginOfRunAction", "CompatonPairPDE", FatalException, error.what());
          return;
        }
      }
      const auto path = std::filesystem::absolute(
          std::filesystem::path(GetOutputPathString()) / std::string(fRootFileName));
      fActiveRootFile = ReserveRootFile(path, run->GetRunID(), fRootReservation).string();
      fResponseSeed = static_cast<std::uint64_t>(G4Random::getTheSeed());
      G4cout << "ROOT output: " << fActiveRootFile << G4endl;
      G4cout << "ROOT SiPM PDE: " << (fSiPMPde ? pdeCurveFile : "disabled") << G4endl;
    }
    if (!fRootOutput.Open(fActiveRootFile, run->GetRunID(), fResponseSeed,
                         fSiPMPde, activePdeCurve, fSiPMTimeSmearing,
                         fWriteWaveforms, fWriteRawSiPMHits)) {
      if (IsMaster()) {
        std::filesystem::remove(fRootReservation);
      }
      G4Exception("RunAction::BeginOfRunAction", "CompatonPair001", FatalException,
                  ("Cannot open ROOT output " + fActiveRootFile).c_str());
    }
  }

  // G4Accumulable<G4double> fEdep = 0.;
  // G4Accumulable<G4double> fEdep2 = 0.;
  // G4Accumulable<G4double> fnPhotons = 0.;
  // G4Accumulable<G4double> fnPhotons2 = 0.;

  //    std::ofstream Outfile("output.txt");
  //    Outfile <<"parentid "<< "\t"<<"eventid "<< "\t"<<"pos_x "<< "\t"<<
  //    "pos_y "  << "\t"<<  "pos_z " << "\t"
  //            <<"MomentumDirect_x"<< "\t"<< "MomentumDirect_y"  <<
  //            "\t"<<"MomentumDirect_z"<< "\t"<<"photonwavelength"<< std::endl;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

void RunAction::EndOfRunAction(const G4Run *run) {

  // Workers must flush their ntuples before the master closes the merged file.
  if (fWriteRoot) {
    const bool saved = fRootOutput.Close();
    if (IsMaster()) {
      std::filesystem::remove(fRootReservation);
    }
    if (!saved) {
      G4Exception("RunAction::EndOfRunAction", "CompatonPair002", FatalException,
                  ("Cannot finish ROOT output " + fActiveRootFile).c_str());
    }
  }

  G4int nofEvents = run->GetNumberOfEvent();
  if (nofEvents == 0)
    return;

  // Merge accumulables
  G4AccumulableManager *accumulableManager = G4AccumulableManager::Instance();
  accumulableManager->Merge();

  // Compute dose = total energy deposit in a run and its variance
  //
  G4double edep = fEdep.GetValue();
  G4cout << "tot_edep " << edep << G4endl;
  G4double edep2 = fEdep2.GetValue();
  G4double rms = edep2 - edep * edep / nofEvents;
  if (rms > 0.)
    rms = std::sqrt(rms);
  else
    rms = 0.;

  G4double photons = fnPhotons.GetValue();
  G4cout << "fnPhotons " << photons << G4endl;
  //  const auto detConstruction = static_cast<const DetectorConstruction*>(
  //    G4RunManager::GetRunManager()->GetUserDetectorConstruction());
  //  G4double mass = detConstruction->GetScoringVolume()->GetMass();
  //  G4double dose = edep/mass;
  //  G4double rmsDose = rms/mass;

  // Run conditions
  //  note: There is no primary generator action object for "master"
  //        run manager for multi-threaded mode.
  const auto generatorAction = static_cast<const PrimaryGeneratorAction *>(
      G4RunManager::GetRunManager()->GetUserPrimaryGeneratorAction());
  G4String runCondition;
  if (generatorAction) {
    const G4ParticleGun *particleGun = generatorAction->GetParticleGun();
    runCondition += particleGun->GetParticleDefinition()->GetParticleName();
    runCondition += " of ";
    G4double particleEnergy = particleGun->GetParticleEnergy();
    runCondition += G4BestUnit(particleEnergy, "Energy");
  }

  if (fWriteCsv && IsMaster()) {
    // Merge all thread-specific Compton truth files into one combined CSV file, sorted by eventID
    {
      std::string combinedPath = GetOutputPathString() + "/truth_combined.csv";
      std::vector<std::pair<G4int, std::string>> allRows;

      for (const auto& entry : std::filesystem::directory_iterator(GetOutputPathString())) {
        std::string fname = entry.path().filename().string();
        if (fname.find("truth_thread_") != std::string::npos) {
          std::ifstream tf(entry.path().string());
          std::string line;
          while (std::getline(tf, line)) {
            if (!line.empty()) {
              G4int evtId = std::stoi(line.substr(0, line.find(',')));
              allRows.emplace_back(evtId, line);
            }
          }
          tf.close();
          std::filesystem::remove(entry.path());
        }
      }

      std::sort(allRows.begin(), allRows.end(),
                [](const auto& a, const auto& b) { return a.first < b.first; });

      if (!allRows.empty()) {
        std::ofstream merged(combinedPath);
        if (merged.is_open()) {
          merged << "eventID,src_x_mm,src_y_mm,src_z_mm,primary_dir_x,primary_dir_y,primary_dir_z,inc_x,inc_y,inc_z,inc_E_MeV,compt_x_mm,compt_y_mm,compt_z_mm,"
                 << "scat_x,scat_y,scat_z,scat_E_MeV,elec_x,elec_y,elec_z,elec_E_MeV,"
                 << "phot_x_mm,phot_y_mm,phot_z_mm" << std::endl;
          for (const auto& row : allRows) {
            merged << row.second << std::endl;
          }
          merged.close();
          G4cout << "Combined Compton truth CSV written: " << combinedPath
                 << "  (" << allRows.size() << " events, sorted by eventID)" << G4endl;
        }
      }
    }

    // Merge all thread-specific pair-production truth files into one combined CSV file, sorted by eventID
    {
      std::string combinedPath = GetOutputPathString() + "/truth_pair_combined.csv";
      std::vector<std::pair<G4int, std::string>> allRows;

      for (const auto& entry : std::filesystem::directory_iterator(GetOutputPathString())) {
        std::string fname = entry.path().filename().string();
        if (fname.find("truth_pair_thread_") != std::string::npos) {
          std::ifstream tf(entry.path().string());
          std::string line;
          while (std::getline(tf, line)) {
            if (!line.empty()) {
              G4int evtId = std::stoi(line.substr(0, line.find(',')));
              allRows.emplace_back(evtId, line);
            }
          }
          tf.close();
          std::filesystem::remove(entry.path());
        }
      }

      std::sort(allRows.begin(), allRows.end(),
                [](const auto& a, const auto& b) { return a.first < b.first; });

      if (!allRows.empty()) {
        std::ofstream merged(combinedPath);
        if (merged.is_open()) {
          merged << "eventID,src_x_mm,src_y_mm,src_z_mm,primary_dir_x,primary_dir_y,primary_dir_z,"
                 << "inc_x,inc_y,inc_z,inc_E_MeV,"
                 << "pair_x_mm,pair_y_mm,pair_z_mm,pair_time_ns,"
                 << "ele_x,ele_y,ele_z,ele_E_MeV,"
                 << "pos_x,pos_y,pos_z,pos_E_MeV,"
                 << "annih_x_mm,annih_y_mm,annih_z_mm,annih_time_ns,"
                 << "annih_g1_x,annih_g1_y,annih_g1_z,annih_g1_E_MeV,"
                 << "annih_g2_x,annih_g2_y,annih_g2_z,annih_g2_E_MeV,"
                 << "nBGO511,bgo511_E_sum_MeV,"
                 << "bgo511_1_x_mm,bgo511_1_y_mm,bgo511_1_z_mm,"
                 << "bgo511_2_x_mm,bgo511_2_y_mm,bgo511_2_z_mm" << std::endl;
          for (const auto& row : allRows) {
            merged << row.second << std::endl;
          }
          merged.close();
          G4cout << "Combined pair-production truth CSV written: " << combinedPath
                 << "  (" << allRows.size() << " events, sorted by eventID)" << G4endl;
        }
      }
    }
  }
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

void RunAction::AddEdep(G4double edep) {

  fEdep += edep;
  fEdep2 += edep * edep;
}
void RunAction::AddPhoton(G4double nPhotons) {

  fnPhotons += nPhotons;
  fnPhotons2 += nPhotons * nPhotons;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

void RunAction::AppendTruthToCombinedFile(G4int eventID, const ComptonTruth& t) {
  std::ostringstream oss;
  oss << std::fixed << std::setprecision(6);
  oss << eventID << ","
      << t.primaryPosition.x() / mm << "," << t.primaryPosition.y() / mm << "," << t.primaryPosition.z() / mm << ","
      << t.primaryDirection.x() << "," << t.primaryDirection.y() << "," << t.primaryDirection.z() << ","
      << t.incidentGammaDir.x() << "," << t.incidentGammaDir.y() << "," << t.incidentGammaDir.z() << ","
      << t.incidentGammaEnergy / MeV << ","
      << t.comptonPosition.x() / mm << "," << t.comptonPosition.y() / mm << "," << t.comptonPosition.z() / mm << ","
      << t.scatteredGammaDir.x() << "," << t.scatteredGammaDir.y() << "," << t.scatteredGammaDir.z() << ","
      << t.scatteredGammaEnergy / MeV << ","
      << t.recoilElectronDir.x() << "," << t.recoilElectronDir.y() << "," << t.recoilElectronDir.z() << ","
      << t.recoilElectronEnergy / MeV << ","
      << t.photoelectricPosition.x() / mm << "," << t.photoelectricPosition.y() / mm << "," << t.photoelectricPosition.z() / mm
      << std::endl;

  // Write to thread-specific file (append mode, safe within single thread)
  std::string threadFile = GetOutputPathString() + "/truth_thread_"
                         + std::to_string(G4Threading::G4GetThreadId()) + ".csv";
  std::ofstream out(threadFile, std::ios::app);
  if (out.is_open()) {
    out << oss.str();
    out.close();
  }
}
//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......
