// TrackingAction.cc
// #include "TrackingInfo.hh"
#include "TrackingAction.hh"
#include "EventAction.hh"
#include "G4Gamma.hh"
#include "G4Track.hh"
// void TrackingAction::PreUserTrackingAction(const G4Track* track) {
//   if (track->GetParticleDefinition() == G4Gamma::Gamma()) {
//     track->SetUserInformation(new TrackInfo());
//   }
// }
TrackingAction::TrackingAction(EventAction *eventAction)
    : eventAction(eventAction) {}

void TrackingAction::PreUserTrackingAction(const G4Track *track) {
  //    if (track->GetParticleDefinition() == G4Gamma::Gamma()) {
  //        track->SetUserInformation(new MyTrackInfo());  // 使用正确类名
  //    }
}