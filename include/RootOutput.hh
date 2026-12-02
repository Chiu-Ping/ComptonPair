#ifndef COMPATONPAIR_ROOTOUTPUT_HH
#define COMPATONPAIR_ROOTOUTPUT_HH

#include "G4ThreeVector.hh"
#include "SiPMResponse.hh"
#include "globals.hh"

#include <cstdint>
#include <vector>

struct ComptonTruth;
struct PairTruth;

struct GammaInteraction {
  G4ThreeVector position;
  G4ThreeVector scatteredDirection;
  G4ThreeVector incidentDirection;
  G4ThreeVector electronDirection;
  G4ThreeVector bgoCenter;
  G4String process;
  G4String volume;
  G4double time = 0;
  G4double preEnergy = 0;
  G4double postEnergy = 0;
  G4double electronEnergy = 0;
  G4double energyDeposit = 0;
  G4int trackId = 0;
  G4int parentId = 0;
  G4int stepNumber = 0;
  G4int bgoBarId = -1;
};

struct OpticalHit {
  G4ThreeVector prePosition;
  G4ThreeVector hitPosition;
  G4String vertexVolume;
  G4double energy;
  G4double time;
  G4int photonType;
  G4int parentId = 0;
  G4int sipmId = -1;
};

struct RootEventData {
  std::vector<GammaInteraction> interactions;
  G4double totalEdep = 0;
  G4double csiEdep = 0;
  G4double bgoEdep = 0;
};

struct EventSelection {
  G4int comptonInCsI;
  G4int photoelectricInBGO;
  G4int pairInCsI;
  bool otherInteractions;
  bool interactionsOutside;
  bool pairMode;
  bool accepted;
};

class RootOutput {
public:
  void Book();
  bool Open(const G4String& path, G4int runId, std::uint64_t responseSeed,
            bool applyPde, const SiPMPDECurve& pdeCurve, bool smearTimes,
            bool writeWaveforms, bool writeRawHits);
  bool Close();
  void WriteSelection(G4int eventId, const RootEventData& event,
                      const EventSelection& selection);
  void WriteSelectedEvent(G4int eventId, const RootEventData& event,
                          const std::vector<OpticalHit>& hits);
  void WriteComptonTruth(G4int eventId, const ComptonTruth& truth);
  void WritePairTruth(G4int eventId, const PairTruth& truth);

private:
  G4int fRunId = 0;
  std::uint64_t fResponseSeed = 0;
  bool fApplyPde = true;
  SiPMPDECurve fPdeCurve;
  bool fSmearTimes = true;
  bool fWriteWaveforms = false;
  bool fWriteRawHits = false;
  std::vector<float> fWaveform;
};

#endif
