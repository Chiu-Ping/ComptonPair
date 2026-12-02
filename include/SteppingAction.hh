
/// \file B1/include/SteppingAction.hh
/// \brief Definition of the B1::SteppingAction class

#ifndef SteppingAction_h
#define SteppingAction_h 1

#include "G4UserSteppingAction.hh"
#include "globals.hh"

class G4LogicalVolume;

/// Stepping action class
///

//namespace B1
//{

class EventAction;

class SteppingAction : public G4UserSteppingAction
{
  public:
    SteppingAction(EventAction* eventAction);
    ~SteppingAction() override = default;

    // method from the base class
    void UserSteppingAction(const G4Step*) override;

  private:
    EventAction* fEventAction = nullptr;
    G4LogicalVolume* fScoringVolume = nullptr;
};

//}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

#endif

//#ifndef SteppingAction_h
//#define SteppingAction_h 1
//
//#include "G4UserSteppingAction.hh"
//#include "G4Step.hh"
//#include "G4ThreeVector.hh"
//#include "globals.hh"
//#include <fstream>
//#include <vector>
//#include <map>
//
//class SteppingAction : public G4UserSteppingAction
//{
//public:
//    SteppingAction(EventAction* eventAction);
//    virtual ~SteppingAction();
//
//    virtual void UserSteppingAction(const G4Step* step);
//
//private:
//    std::ofstream fComptonFile;
//    std::ofstream fSiPMFile;
//
//    // 当前事件的统计
//    struct ComptonEvent {
//        G4int eventID;
//        G4ThreeVector electronPos;
//        G4double electronEnergy;
//        G4ThreeVector electronDir;
//        G4ThreeVector photonPos;
//        G4double photonEnergy;
//        G4ThreeVector photonDir;
//    };
//
//    struct SiPMHit {
//        G4int eventID;
//        G4int sipmID;
//        G4ThreeVector position;
//        G4double energy;
//        G4double time;
//    };
//
//    std::vector<ComptonEvent> fComptonEvents;
//    std::vector<SiPMHit> fSiPMHits;
//
//    // 记录已经处理的康普顿事件，避免重复计数
//    std::map<G4int, bool> fProcessedComptonEvents;
//
//    // 检查是否为康普顿散射
//    G4bool IsComptonScattering(const G4Step* step);
//
//    // 检查是否在SiPM上
//    G4bool IsSiPMHit(const G4Step* step);
//
//    // 获取SiPM的ID
//    G4int GetSiPMID(const G4Step* step);
//
//    // 写入当前事件的数据到文件
//    void WriteEventData(G4int eventID);
//};
//
//#endif