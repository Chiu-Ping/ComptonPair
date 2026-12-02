// EventAction.hh
#ifndef EVENTACTION_HH
#define EVENTACTION_HH

#include "G4UserEventAction.hh"
#include "globals.hh"
#include <map>
#include <vector>
#include <tuple>
#include "G4UserEventAction.hh"
#include "G4Event.hh"
#include "G4Track.hh"
#include "G4VProcess.hh"
#include "G4Gamma.hh"
#include "G4Electron.hh"
#include "G4Positron.hh"
#include <set>
#include <fstream>

#include "RunAction.hh"

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

class EventAction : public G4UserEventAction
{
public:
    // 添加带参数的构造函数
    EventAction(RunAction* runAction = nullptr);
    virtual ~EventAction();

    virtual void BeginOfEventAction(const G4Event*);
    virtual void EndOfEventAction(const G4Event*);

    void AddGammaInteraction(G4int trackID, G4ThreeVector position, G4ThreeVector direction, G4double energy,
                           G4String processName, G4String volumeName, G4double time);

    void StoreOpticalPhoton(const G4Step& step, G4int photonType);
    void RecordRootStep(const G4Step& step);
    void StoreSecondaryElectron(const G4Step* aStep, G4ThreeVector initialDirection);

    /// Set Compton truth from stepping action: incident gamma (preStep) and scattered gamma + recoil electron
    void SetComptonTruth(
        G4ThreeVector incidentDir, G4double incidentE,
        G4ThreeVector comptonPos,
        G4ThreeVector scatteredDir, G4double scatteredE,
        G4ThreeVector electronDir, G4double electronE);
    /// Set photoelectric position (second interaction point in BGO)
    void SetPhotoelectricPosition(G4ThreeVector pos);

    /// Set pair-production truth from gamma conversion in CsI
    void SetPairProductionTruth(
        G4ThreeVector incidentDir, G4double incidentE,
        G4ThreeVector pairPos, G4double pairTime);

    /// Store the initial e-/e+ secondaries from pair production
    void StorePairLeptonTruth(
        G4String particleName, G4ThreeVector direction, G4double energy);

    /// Store positron-annihilation truth
    void SetAnnihilationTruth(G4ThreeVector pos, G4double time);
    void StoreAnnihilationGammaTruth(G4ThreeVector direction, G4double energy);

    /// Count 511 keV gamma interactions in BGO for pair-event diagnostics
    void AddBGO511Hit(G4int trackID, G4ThreeVector position, G4double energy);

private:
    RunAction* fRunAction;

    std::map<G4int, bool> eventValid;
    std::map<G4int, G4int> comptonEvents;
    std::map<G4int, int> comptonInCSI; // 修改：记录CSI中康普顿散射次数
    std::map<G4int, int> photoelectricInBGO; // 修改：记录BGO中光电效应
    std::map<G4int, bool> hasOtherInteractions; ; // 标记是否有其他类型相互作用
    std::map<G4int, bool> hasInteractionsOutside; // 新增：标记是否有CSI/BGO之外的相互作用
    std::vector<OpticalHit> fOpticalHits;
    RootEventData fRootEvent;
    std::map<G4int, std::vector<std::tuple<G4ThreeVector, G4ThreeVector, G4ThreeVector, G4double, G4double>>> comptonElectronMap;
    std::map<G4int, ComptonTruth> eventTruthMap;

    std::map<G4int, int> pairInCSI;
    std::map<G4int, PairTruth> pairTruthMap;
    std::map<G4int, std::set<G4int>> bgo511TrackIDMap;

};

#endif
