///////////////////////////////////////////////////////////////////////////
#include "EventAction.hh"
#include "G4Electron.hh"
#include "G4Event.hh"
#include "G4Gamma.hh"
#include "G4OpticalPhoton.hh"
#include "G4RunManager.hh"
#include "G4Step.hh"
#include "G4LogicalVolume.hh"
#include "G4SystemOfUnits.hh"
#include "G4TouchableHistory.hh"
#include "G4Track.hh"
#include "G4VPhysicalVolume.hh"
#include "G4VProcess.hh"
#include "RunAction.hh"
#include "G4PrimaryParticle.hh"
#include "G4PrimaryVertex.hh"
#include <filesystem>
#include <fstream>
#include <iostream>

EventAction::EventAction(RunAction *runAction)
    : G4UserEventAction(), fRunAction(runAction) {}

EventAction::~EventAction() {}

void EventAction::BeginOfEventAction(const G4Event *event) {
  G4int eventID = event->GetEventID();
  eventValid[eventID] = false;
  comptonInCSI[eventID] = 0;             // CSI康普顿计数清零
  photoelectricInBGO[eventID] = 0;       // BGO光电计数清零
  hasOtherInteractions[eventID] = false; // 无其他相互作用
  hasInteractionsOutside[eventID] = false;
  fOpticalHits.clear();
  fRootEvent.interactions.clear();
  fRootEvent.totalEdep = 0;
  fRootEvent.csiEdep = 0;
  fRootEvent.bgoEdep = 0;
  if (RunAction::WritesText()) {
    comptonElectronMap[eventID].clear();
  }
  // Initialize Compton truth record
  eventTruthMap[eventID] = ComptonTruth();
  auto& truth = eventTruthMap[eventID];
  truth.comptonSet = false;
  truth.photoelectricSet = false;

  // Initialize pair-production truth record
  pairInCSI[eventID] = 0;
  pairTruthMap[eventID] = PairTruth();
  bgo511TrackIDMap[eventID].clear();

  // Save the actual generated primary gamma vertex.
  // For the line source, this is the sampled point on:
  //
  // (-10, -10, -1005) mm -> (10, 10, -1000) mm
  const auto* primaryVertex = event->GetPrimaryVertex(0);
  if (primaryVertex) {
    truth.primaryPosition = primaryVertex->GetPosition();
    const auto* primaryParticle = primaryVertex->GetPrimary(0);
    if (primaryParticle) {
      truth.primaryDirection = primaryParticle->GetMomentumDirection();
    }
  }

  auto& pairTruth = pairTruthMap[eventID];
  pairTruth.primaryPosition = truth.primaryPosition;
  pairTruth.primaryDirection = truth.primaryDirection;

}

void EventAction::EndOfEventAction(const G4Event *event) {
  G4int eventID = event->GetEventID();

  const bool pairMode = RunAction::IsPairMode();

  // Compton mode selection:
  //   exactly one Compton interaction in CsI
  //   exactly one photoelectric interaction in BGO
  //   no other gamma interactions in/outside CsI/BGO
  G4bool validCompton = (comptonInCSI[eventID] == 1);
  G4bool validPhoto = (photoelectricInBGO[eventID] == 1);
  G4bool noOtherInteractions = !hasOtherInteractions[eventID];
  G4bool noInteractionsOutside = !hasInteractionsOutside[eventID];

  // Pair-production mode selection:
  //   exactly one gamma conversion in CsI
  //   require both e- and e+ truth from this conversion
  //   do not require 511 keV BGO hits, because missing/escaping 511 keV photons
  //   are useful diagnostics rather than a hard validity condition.
  const auto& pairTruth = pairTruthMap[eventID];
  G4bool validPair = (pairInCSI[eventID] == 1 &&
                      pairTruth.pairSet &&
                      pairTruth.electronSet &&
                      pairTruth.positronSet);

  G4bool acceptEvent = false;
  if (pairMode) {
    acceptEvent = validPair;
  } else {
    acceptEvent = (validCompton && validPhoto &&
                   noOtherInteractions && noInteractionsOutside);
  }

  const bool writeRoot = RunAction::WritesRoot();
  const bool writeText = RunAction::WritesText();
  const bool writeCsv = RunAction::WritesCsv();
  if (writeRoot) {
    fRunAction->GetRootOutput().WriteSelection(eventID, fRootEvent, {
        comptonInCSI[eventID], photoelectricInBGO[eventID], pairInCSI[eventID],
        !noOtherInteractions, !noInteractionsOutside, pairMode, acceptEvent});
  }

  if (acceptEvent) {
    eventValid[eventID] = true;
    if (writeRoot) {
      fRunAction->GetRootOutput().WriteSelectedEvent(eventID, fRootEvent, fOpticalHits);
    }

    // Write temporarily stored optical photon information.
    if (writeText && !fOpticalHits.empty()) {
      std::ofstream opticalFile(RunAction::GetOutputPathString() +
                                "/optical_photons_event_" +
                                std::to_string(eventID) + ".txt");
      std::cout << "Writing optical photon data to: "
                << RunAction::GetOutputPathString() +
                       "/optical_photons_event_" + std::to_string(eventID) +
                       ".txt"
                << std::endl;
      for (const auto& photon : fOpticalHits) {
        const auto& pos = photon.prePosition;
        opticalFile << pos.x() / mm << "  " << pos.y() / mm << "  "
                    << pos.z() / mm << "  " << photon.energy / eV << "  "
                    << photon.time / ns << "  " << photon.photonType << std::endl;
      }
      opticalFile.close();
    }

    if (pairMode) {
      if (writeCsv) {
        RunAction::AppendPairTruthToCombinedFile(eventID, pairTruth);
      }
      if (writeRoot) {
        fRunAction->GetRootOutput().WritePairTruth(eventID, pairTruth);
      }

      if (writeText) {
        std::ofstream leptonFile(RunAction::GetOutputPathString() +
                                 "/pair_leptons_event_" +
                                 std::to_string(eventID) + ".txt");
        leptonFile << "pair_pos_mm "
                   << pairTruth.pairPosition.x() / mm << " "
                   << pairTruth.pairPosition.y() / mm << " "
                   << pairTruth.pairPosition.z() / mm << "\n";
        leptonFile << "electron_dir "
                   << pairTruth.electronDir.x() << " "
                   << pairTruth.electronDir.y() << " "
                   << pairTruth.electronDir.z() << " electron_E_MeV "
                   << pairTruth.electronEnergy / MeV << "\n";
        leptonFile << "positron_dir "
                   << pairTruth.positronDir.x() << " "
                   << pairTruth.positronDir.y() << " "
                   << pairTruth.positronDir.z() << " positron_E_MeV "
                   << pairTruth.positronEnergy / MeV << "\n";
        leptonFile << "nBGO511 " << pairTruth.nBGO511
                   << " bgo511_E_sum_MeV " << pairTruth.bgo511EnergySum / MeV
                   << "\n";
      }
    } else {
      // Write Compton electron information.
      if (writeText && !comptonElectronMap[eventID].empty()) {
        std::ofstream electronFile(RunAction::GetOutputPathString() +
                                   "/compton_electrons_event_" +
                                   std::to_string(eventID) + ".txt");
        std::cout << "Writing Compton electron data to: "
                  << RunAction::GetOutputPathString() +
                         "/compton_electrons_event_" + std::to_string(eventID) +
                         ".txt"
                  << std::endl;
        for (const auto &electron : comptonElectronMap[eventID]) {
          G4ThreeVector pos = std::get<0>(electron);
          G4ThreeVector dir = std::get<1>(electron);
          G4ThreeVector initialDir = std::get<2>(electron);
          G4double energy = std::get<3>(electron);
          G4double time = std::get<4>(electron);

          electronFile << "Pos(mm): " << pos.x() / mm << ", "
                       << pos.y() / mm << ", " << pos.z() / mm
                       << " | Current Dir: " << dir.x() << ", "
                       << dir.y() << ", " << dir.z()
                       << " | Initial Dir: " << initialDir.x() << ", "
                       << initialDir.y() << ", " << initialDir.z()
                       << " | Energy(MeV): " << energy / MeV
                       << " | Time(ns): " << time / ns << std::endl;
        }
        electronFile.close();
      }

      if (eventTruthMap[eventID].comptonSet &&
          eventTruthMap[eventID].photoelectricSet) {
        const auto &t = eventTruthMap[eventID];
        if (writeCsv) {
          RunAction::AppendTruthToCombinedFile(eventID, t);
        }
        if (writeRoot) {
          fRunAction->GetRootOutput().WriteComptonTruth(eventID, t);
        }
      }
    }

  } else if (writeText) {
    std::string interactionFile = RunAction::GetOutputPathString() +
                                  "/interactions_event_" +
                                  std::to_string(eventID) + ".txt";
    if (std::filesystem::exists(interactionFile)) {
      std::filesystem::remove(interactionFile);
    }
  }

  comptonElectronMap.erase(eventID);
  eventTruthMap.erase(eventID);
  pairTruthMap.erase(eventID);
  bgo511TrackIDMap.erase(eventID);
  comptonInCSI.erase(eventID);
  photoelectricInBGO.erase(eventID);
  pairInCSI.erase(eventID);
  hasOtherInteractions.erase(eventID);
  hasInteractionsOutside.erase(eventID);
}

void EventAction::AddGammaInteraction(G4int trackID, G4ThreeVector position,
                                      G4ThreeVector direction, G4double energy,
                                      G4String processName, G4String volumeName,
                                      G4double time) {
  G4int eventID =
      G4RunManager::GetRunManager()->GetCurrentEvent()->GetEventID();

  bool isCSI = (volumeName.find("CSI") != std::string::npos ||
                volumeName.find("CsI") != std::string::npos ||
                volumeName.find("csi") != std::string::npos);

  bool isBGO = (volumeName.find("BGO") != std::string::npos ||
                volumeName.find("Bgo") != std::string::npos ||
                volumeName.find("bgo") != std::string::npos);

  const bool isCsIConversion = isCSI && processName == "conv";
  const bool isInteraction = processName != "Transportation" && processName != "StepLimiter";
  const char* interactionLabel = nullptr;
  if (isCsIConversion) {
    pairInCSI[eventID]++;
    interactionLabel = "CSI_pair";
  } else if (isInteraction) {
    // Count unique BGO gamma tracks in a window around 511 keV for pair diagnostics.
    if (RunAction::IsPairMode() && isBGO && energy > 0.45 * MeV && energy < 0.57 * MeV) {
      AddBGO511Hit(trackID, position, energy);
    }

    if (isCSI && processName == "compt") {
      comptonInCSI[eventID]++;
      interactionLabel = "CSI_compt";
    } else if (isBGO && processName == "phot") {
      photoelectricInBGO[eventID]++;
      interactionLabel = "BGO_phot";
    } else if (isCSI || isBGO) {
      hasOtherInteractions[eventID] = true;
    } else {
      hasInteractionsOutside[eventID] = true;
    }
  }

  if (RunAction::WritesText() && interactionLabel) {
    const auto path = RunAction::GetOutputPathString() + "/interactions_event_" +
                      std::to_string(eventID) + ".txt";
    std::ofstream interactionFile(path, std::ios::app);
    if (!isCsIConversion) {
      std::cout << "Logging interaction to: " << path << std::endl;
    }
    interactionFile << interactionLabel << ": trackID=" << trackID << ", pos=("
                    << position.x() / mm << "," << position.y() / mm << ","
                    << position.z() / mm << ")"
                    << ", dir=(" << direction.x() << "," << direction.y()
                    << "," << direction.z() << ")"
                    << ", energy=" << energy / MeV << " MeV"
                    << ", time=" << time / ns << " ns" << std::endl;
  }
}

void EventAction::StoreOpticalPhoton(const G4Step& step, G4int photonType) {
  if (!RunAction::WritesRoot() && !RunAction::WritesText()) {
    return;
  }

  const auto* track = step.GetTrack();
  auto& hit = fOpticalHits.emplace_back();
  hit.prePosition = step.GetPreStepPoint()->GetPosition();
  hit.energy = track->GetKineticEnergy();
  hit.time = track->GetGlobalTime();
  hit.photonType = photonType;
  if (RunAction::WritesRoot()) {
    const auto* post = step.GetPostStepPoint();
    hit.hitPosition = post->GetPosition();
    hit.parentId = track->GetParentID();
    if (const auto* vertex = track->GetLogicalVolumeAtVertex()) {
      hit.vertexVolume = vertex->GetName();
    }
    if (const auto& touchable = post->GetTouchableHandle()) {
      hit.sipmId = touchable->GetCopyNumber();
    }
  }
}

void EventAction::RecordRootStep(const G4Step& step) {
  const auto* pre = step.GetPreStepPoint();
  const auto* post = step.GetPostStepPoint();
  const auto* track = step.GetTrack();
  const bool isGamma = track->GetParticleDefinition() == G4Gamma::GammaDefinition();
  const auto deposit = step.GetTotalEnergyDeposit();
  if (!isGamma && deposit == 0) {
    return;
  }
  const auto* volume = pre->GetPhysicalVolume();
  const G4String volumeName = volume ? volume->GetName() : "";
  fRootEvent.totalEdep += deposit;
  if (volumeName == "CsI") {
    fRootEvent.csiEdep += deposit;
  } else if (volumeName == "BGO") {
    fRootEvent.bgoEdep += deposit;
  }

  const auto* process = post->GetProcessDefinedStep();
  if (!isGamma || !process || process->GetProcessType() == fTransportation) {
    return;
  }
  auto& interaction = fRootEvent.interactions.emplace_back();
  interaction.position = post->GetPosition();
  interaction.scatteredDirection = post->GetMomentumDirection();
  interaction.incidentDirection = pre->GetMomentumDirection();
  interaction.process = process->GetProcessName();
  interaction.volume = volumeName;
  interaction.time = post->GetGlobalTime();
  interaction.preEnergy = pre->GetKineticEnergy();
  interaction.postEnergy = post->GetKineticEnergy();
  interaction.energyDeposit = deposit;
  interaction.trackId = track->GetTrackID();
  interaction.parentId = track->GetParentID();
  interaction.stepNumber = track->GetCurrentStepNumber();

  for (const auto* secondary : *step.GetSecondaryInCurrentStep()) {
    if (secondary->GetParticleDefinition() == G4Electron::ElectronDefinition()) {
      interaction.electronEnergy = secondary->GetKineticEnergy();
      interaction.electronDirection = secondary->GetMomentumDirection();
      break;
    }
  }
  const auto& touchable = pre->GetTouchableHandle();
  if (touchable && (volumeName == "BGO" || volumeName == "BGO_Array")) {
    const auto depth = touchable->GetHistoryDepth();
    const int wrapper = volumeName == "BGO" && depth > 0 ? 1 : 0;
    interaction.bgoBarId = touchable->GetCopyNumber(wrapper);
    interaction.bgoCenter =
        touchable->GetHistory()->GetTransform(depth - wrapper).Inverse().NetTranslation();
  }
}

void EventAction::StoreSecondaryElectron(const G4Step* aStep,
                                         G4ThreeVector initialDirection) {
  if (!RunAction::WritesText()) {
    return;
  }

  G4int eventID =
      G4RunManager::GetRunManager()->GetCurrentEvent()->GetEventID();
  G4Track *track = aStep->GetTrack();

  // 获取电子的信息
  G4ThreeVector position = track->GetPosition();
  G4ThreeVector direction = track->GetMomentumDirection();
  G4double energy = track->GetKineticEnergy();
  G4double time = track->GetGlobalTime();

  // 存储到map中，包含初始方向
  comptonElectronMap[eventID].push_back(
      std::make_tuple(position, direction, initialDirection, energy, time));
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

void EventAction::SetComptonTruth(G4ThreeVector incidentDir, G4double incidentE,
                                  G4ThreeVector comptonPos,
                                  G4ThreeVector scatteredDir, G4double scatteredE,
                                  G4ThreeVector electronDir, G4double electronE) {
  G4int eventID =
      G4RunManager::GetRunManager()->GetCurrentEvent()->GetEventID();
  auto &t = eventTruthMap[eventID];
  t.incidentGammaDir    = incidentDir;
  t.incidentGammaEnergy = incidentE;
  t.comptonPosition     = comptonPos;
  t.scatteredGammaDir   = scatteredDir;
  t.scatteredGammaEnergy = scatteredE;
  t.recoilElectronDir   = electronDir;
  t.recoilElectronEnergy = electronE;
  t.comptonSet = true;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

void EventAction::SetPhotoelectricPosition(G4ThreeVector pos) {
  G4int eventID =
      G4RunManager::GetRunManager()->GetCurrentEvent()->GetEventID();
  eventTruthMap[eventID].photoelectricPosition = pos;
  eventTruthMap[eventID].photoelectricSet = true;
}

void EventAction::SetPairProductionTruth(G4ThreeVector incidentDir,
                                         G4double incidentE,
                                         G4ThreeVector pairPos,
                                         G4double pairTime) {
  G4int eventID =
      G4RunManager::GetRunManager()->GetCurrentEvent()->GetEventID();
  auto &t = pairTruthMap[eventID];
  t.incidentGammaDir = incidentDir;
  t.incidentGammaEnergy = incidentE;
  t.pairPosition = pairPos;
  t.pairTime = pairTime;
  t.pairSet = true;
}

void EventAction::StorePairLeptonTruth(G4String particleName,
                                       G4ThreeVector direction,
                                       G4double energy) {
  G4int eventID =
      G4RunManager::GetRunManager()->GetCurrentEvent()->GetEventID();
  auto &t = pairTruthMap[eventID];

  if (particleName == "e-") {
    t.electronDir = direction;
    t.electronEnergy = energy;
    t.electronSet = true;
  } else if (particleName == "e+") {
    t.positronDir = direction;
    t.positronEnergy = energy;
    t.positronSet = true;
  }
}

void EventAction::SetAnnihilationTruth(G4ThreeVector pos, G4double time) {
  G4int eventID =
      G4RunManager::GetRunManager()->GetCurrentEvent()->GetEventID();
  auto &t = pairTruthMap[eventID];
  if (!t.annihilationSet) {
    t.annihilationPosition = pos;
    t.annihilationTime = time;
    t.annihilationSet = true;
  }
}

void EventAction::StoreAnnihilationGammaTruth(G4ThreeVector direction,
                                              G4double energy) {
  G4int eventID =
      G4RunManager::GetRunManager()->GetCurrentEvent()->GetEventID();
  auto &t = pairTruthMap[eventID];

  if (t.annihGamma1Energy <= 0.) {
    t.annihGamma1Dir = direction;
    t.annihGamma1Energy = energy;
  } else if (t.annihGamma2Energy <= 0.) {
    t.annihGamma2Dir = direction;
    t.annihGamma2Energy = energy;
  }
}

void EventAction::AddBGO511Hit(G4int trackID,
                               G4ThreeVector position,
                               G4double energy) {
  G4int eventID =
      G4RunManager::GetRunManager()->GetCurrentEvent()->GetEventID();

  auto inserted = bgo511TrackIDMap[eventID].insert(trackID).second;
  if (!inserted) {
    return;
  }

  auto &t = pairTruthMap[eventID];
  t.nBGO511 += 1;
  t.bgo511EnergySum += energy;

  if (t.nBGO511 == 1) {
    t.bgo511Pos1 = position;
  } else if (t.nBGO511 == 2) {
    t.bgo511Pos2 = position;
  }
}
