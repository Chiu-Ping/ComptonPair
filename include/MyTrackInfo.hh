// MyTrackInfo.hh
#include "G4VUserTrackInformation.hh"

class MyTrackInfo : public G4VUserTrackInformation {
public:
  MyTrackInfo() : interactionCount(0) {}
  void IncrementInteraction() { interactionCount++; }
  G4int GetInteractionCount() const { return interactionCount; }

private:
  G4int interactionCount;
};