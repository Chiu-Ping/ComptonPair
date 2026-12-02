// SteppingAction.cc
#include "SteppingAction.hh"
#include "EventAction.hh"
#include "G4Electron.hh"
#include "G4Gamma.hh"
#include "G4OpticalPhoton.hh"
#include "G4Positron.hh"
#include "G4RunManager.hh"
#include "G4Step.hh"
#include "G4Track.hh"
#include "G4VProcess.hh"

SteppingAction::SteppingAction(EventAction *eventAction)
    : G4UserSteppingAction(), fEventAction(eventAction) {}

void SteppingAction::UserSteppingAction(const G4Step *aStep) {
  G4Track *track = aStep->GetTrack();
  
  G4StepPoint *preStep = aStep->GetPreStepPoint();
  G4StepPoint *postStep = aStep->GetPostStepPoint();

  G4VPhysicalVolume *postVolume = postStep->GetPhysicalVolume();
  G4String postVolumeName = postVolume ? postVolume->GetName() : "";
  
  const G4VProcess *process = postStep->GetProcessDefinedStep();
  G4String processName = process ? process->GetProcessName() : "";

  if (RunAction::WritesRoot()) {
    fEventAction->RecordRootStep(*aStep);
  }

  //-------------------------------------------------------------------------------
  // 1. 记录伽马相互作用
  if (track->GetParticleDefinition() == G4Gamma::GammaDefinition()) {
    
    G4VPhysicalVolume* preVolume = preStep->GetPhysicalVolume();
    G4String preVolumeName = preVolume ? preVolume->GetName() : "";
    
    fEventAction->AddGammaInteraction(
        track->GetTrackID(), 
        preStep->GetPosition(),
        track->GetMomentumDirection(), 
        track->GetKineticEnergy(), 
        processName,
        postVolumeName, 
        track->GetGlobalTime());

    // Record photoelectric position (second interaction point) for truth
    bool isBGO_vol = (postVolumeName.find("BGO") != std::string::npos ||
                      postVolumeName.find("Bgo") != std::string::npos ||
                      postVolumeName.find("bgo") != std::string::npos);
    if (isBGO_vol && processName == "phot") {
      fEventAction->SetPhotoelectricPosition(postStep->GetPosition());
    }

    // Pair-production truth in CsI: gamma conversion process, usually named "conv".
    bool isCSI_vol = (postVolumeName.find("CSI") != std::string::npos ||
                      postVolumeName.find("CsI") != std::string::npos ||
                      postVolumeName.find("csi") != std::string::npos);
    if (isCSI_vol && processName == "conv") {
      fEventAction->SetPairProductionTruth(
          preStep->GetMomentumDirection(),
          preStep->GetKineticEnergy(),
          postStep->GetPosition(),
          postStep->GetGlobalTime());

      if (aStep->GetNumberOfSecondariesInCurrentStep() > 0) {
        const G4TrackVector *secondaries = aStep->GetSecondary();
        for (size_t i = 0; i < secondaries->size(); ++i) {
          G4Track *secTrack = (*secondaries)[i];
          if (secTrack->GetParticleDefinition() ==
              G4Electron::ElectronDefinition()) {
            fEventAction->StorePairLeptonTruth(
                "e-",
                secTrack->GetMomentumDirection(),
                secTrack->GetKineticEnergy());
          } else if (secTrack->GetParticleDefinition() ==
                     G4Positron::PositronDefinition()) {
            fEventAction->StorePairLeptonTruth(
                "e+",
                secTrack->GetMomentumDirection(),
                secTrack->GetKineticEnergy());
          }
        }
      }
    }

  }

  // 2. 记录光学光子
  // 修改：不再直接写入文件，而是调用存储函数暂存起来
  if (track->GetParticleDefinition() == G4OpticalPhoton::OpticalPhotonDefinition()) {

    // 检查是否进入SiPM体积（根据您的几何名称调整）
    if (postVolumeName.find("SiPM") != std::string::npos ||
        postVolumeName.find("sipm") != std::string::npos ||
        postVolumeName.find("SIPM") != std::string::npos) {

      // 检查光子是否被吸收（探测）

      G4String creatorProcessName =
          track->GetCreatorProcess()
              ? track->GetCreatorProcess()->GetProcessName()
              : "";

      G4int photon_type = -1;
      if (creatorProcessName == "Cerenkov") {
        photon_type = 0;
      } else if (creatorProcessName == "Scintillation") {
        photon_type = 1;
      }

      // 记录被SiPM探测到的光子
      fEventAction->StoreOpticalPhoton(*aStep, photon_type);

      // 可以在这里终止光子跟踪，因为它已经被探测到了
      track->SetTrackStatus(fStopAndKill);
    }
  }

  // 3. 新增：记录康普顿效应产生的次级电子
  // 检查当前步骤是否产生了次级粒子

  //// 在记录次级电子的部分
  // if (aStep->GetNumberOfSecondariesInCurrentStep() >= 0) {
  //    const G4TrackVector* secondaries = aStep->GetSecondary();
  //    for (size_t i = 0; i < secondaries->size(); ++i) {
  //        G4Track* secTrack = (*secondaries)[i];
  //        if (secTrack->GetParticleDefinition() ==
  //        G4Electron::ElectronDefinition()) {
  //            const G4VProcess* creatorProcess =
  //            secTrack->GetCreatorProcess(); if (creatorProcess &&
  //            creatorProcess->GetProcessName() == "compt") {
  //                // 获取电子的初始方向（产生时的方向）
  //                G4ThreeVector initialDirection ;
  //                 if (secTrack->GetCurrentStepNumber() == 1) {
  //                    initialDirection =
  //                    secTrack->GetStep()->GetPreStepPoint()->GetMomentumDirection();
  //                }
  //                // 传递初始方向到EventAction
  //                fEventAction->StoreSecondaryElectron(aStep,
  //                initialDirection);
  //            }
  //        }
  //    }
  // }

  // SteppingAction.cc
  if (track->GetParticleDefinition() == G4Gamma::GammaDefinition() &&
      processName == "compt") {
    // 获取入射光子方向
    G4ThreeVector photonDirection = track->GetMomentumDirection();

    // 获取次级电子（如果有）
    if (aStep->GetNumberOfSecondariesInCurrentStep() > 0) {
      const G4TrackVector *secondaries = aStep->GetSecondary();
      for (size_t i = 0; i < secondaries->size(); ++i) {
        G4Track *secTrack = (*secondaries)[i];
        if (secTrack->GetParticleDefinition() ==
            G4Electron::ElectronDefinition()) {

          // 电子初始方向就是创建时的动量方向
          G4ThreeVector initialDirection = secTrack->GetMomentumDirection();

          fEventAction->StoreSecondaryElectron(aStep, initialDirection);

          // Record full Compton truth:
          //   preStep  = incident gamma (before Compton)
          //   postStep = position where Compton actually occurred
          //   track    = scattered gamma (after Compton)
          //   secTrack = recoil electron
          fEventAction->SetComptonTruth(
              preStep->GetMomentumDirection(),   // incident gamma direction
              preStep->GetKineticEnergy(),        // incident gamma energy
              postStep->GetPosition(),            // Compton position (actual interaction point)
              track->GetMomentumDirection(),      // scattered gamma direction
              track->GetKineticEnergy(),          // scattered gamma energy
              secTrack->GetMomentumDirection(),   // recoil electron direction
              secTrack->GetKineticEnergy()        // recoil electron energy
          );
        }
      }
    }
  }

  // 4. Record positron annihilation and the two 511 keV gammas.
  if (track->GetParticleDefinition() == G4Positron::PositronDefinition() &&
      processName == "annihil") {
    fEventAction->SetAnnihilationTruth(
        postStep->GetPosition(),
        postStep->GetGlobalTime());

    if (aStep->GetNumberOfSecondariesInCurrentStep() > 0) {
      const G4TrackVector *secondaries = aStep->GetSecondary();
      for (size_t i = 0; i < secondaries->size(); ++i) {
        G4Track *secTrack = (*secondaries)[i];
        if (secTrack->GetParticleDefinition() == G4Gamma::GammaDefinition()) {
          fEventAction->StoreAnnihilationGammaTruth(
              secTrack->GetMomentumDirection(),
              secTrack->GetKineticEnergy());
        }
      }
    }
  }

}
