
/// PrimaryGeneratorAction.cc

#include "PrimaryGeneratorAction.hh"

#include "G4Box.hh"
#include "G4GenericMessenger.hh"
#include "G4LogicalVolume.hh"
#include "G4LogicalVolumeStore.hh"
#include "G4ParticleDefinition.hh"
#include "G4ParticleGun.hh"
#include "G4ParticleTable.hh"
#include "G4RunManager.hh"
#include "G4SystemOfUnits.hh"
#include "Randomize.hh"

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

PrimaryGeneratorAction::PrimaryGeneratorAction() {
  G4int n_particle = 1;

  fParticleGun = new G4ParticleGun(n_particle);

  // default particle kinematic
  G4ParticleTable *particleTable = G4ParticleTable::GetParticleTable();
  G4String particleName;
  G4ParticleDefinition *particle =
      particleTable->FindParticle(particleName = "gamma"); // e-
  fParticleGun->SetParticleDefinition(particle);
  fParticleGun->SetParticleEnergy(1 * MeV);
  fMessenger =
      new G4GenericMessenger(this, "/primary/", "Primary generator control");
  fMessenger->DeclarePropertyWithUnit("sourcePoint", "mm", fSourcePoint,
                                      "Fixed point-source position x y z");
  fMessenger->DeclarePropertyWithUnit("endPoint", "mm", fEndPoint,
                                      "Fixed point-source direction reference x y z.");
  
  // ------------------------------------------------------------
  // Finite-distance line-source mode
  // ------------------------------------------------------------

  fMessenger->DeclareProperty(
    "useLineSource", fUseLineSource, "Use a uniformly sampled finite line source");

  fMessenger->DeclarePropertyWithUnit(
    "lineStart", "mm", fLineStart, "Line-source first endpoint: x y z");

  fMessenger->DeclarePropertyWithUnit(
    "lineEnd", "mm", fLineEnd, "Line-source second endpoint: x y z");

  fMessenger->DeclarePropertyWithUnit(
    "incidentPlaneZ", "mm", fIncidentPlaneZ, "Target detector entrance-plane z coordinate");

  fMessenger->DeclarePropertyWithUnit(
    "planeHalfX", "mm", fPlaneHalfX, "Half-width of target illumination plane in x");

  fMessenger->DeclarePropertyWithUnit(
    "planeHalfY", "mm", fPlaneHalfY, "Half-width of target illumination plane in y");

  //  G4ParticleDefinition* alpha =
  //  G4ParticleTable::GetParticleTable()->FindParticle("alpha");
  //  fParticleGun->SetParticleMomentumDirection(G4ThreeVector(0.,0.,1.));
  //  fParticleGun->SetParticleDefinition(alpha);
  //  fParticleGun->SetParticleEnergy(5.486 * MeV);
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......fEdep

PrimaryGeneratorAction::~PrimaryGeneratorAction() {
  delete fParticleGun;
  delete fMessenger;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

void PrimaryGeneratorAction::GeneratePrimaries(G4Event *anEvent)
{
  G4ThreeVector sourcePosition;
  G4ThreeVector direction;

  if (fUseLineSource) {

    // ----------------------------------------------------------
    // Sample uniformly along the configured source segment.
    // ----------------------------------------------------------
    const G4double u = G4UniformRand();
    sourcePosition = fLineStart + u * (fLineEnd - fLineStart);

    // ----------------------------------------------------------
    // Sample uniformly on the detector entrance plane:
    // x_target, y_target in [-25, 25] mm
    // z_target = -25.1 mm
    // ----------------------------------------------------------
    const G4double targetX = (2.0 * G4UniformRand() - 1.0) * fPlaneHalfX;
    const G4double targetY = (2.0 * G4UniformRand() - 1.0) * fPlaneHalfY;
    const G4ThreeVector targetPosition(targetX, targetY, fIncidentPlaneZ);

    direction = targetPosition - sourcePosition;

    if (direction.mag2() == 0.0) {
      G4Exception(
          "PrimaryGeneratorAction::GeneratePrimaries",
          "PrimaryGeneratorLine001",
          FatalException,
          "The sampled source and target positions are identical."
      );
    }

    fParticleGun->SetParticlePosition(sourcePosition);
    fParticleGun->SetParticleMomentumDirection(direction.unit());

  } else {

    // Original fixed point-source operation
    direction = fEndPoint - fSourcePoint;

    if (direction.mag2() == 0.0) {
      G4Exception(
          "PrimaryGeneratorAction::GeneratePrimaries",
          "PrimaryGeneratorPoint001",
          FatalException,
          "Gamma endpoint must differ from source point."
      );
    }

    fParticleGun->SetParticlePosition(fSourcePoint);
    fParticleGun->SetParticleMomentumDirection(direction.unit());
  }

  fParticleGun->GeneratePrimaryVertex(anEvent);
}

/*void PrimaryGeneratorAction::GeneratePrimaries(G4Event *anEvent) {
  ///////////////////////////////////////////////////////////////////////////////////////////////
  G4double cosTheta = 2. * G4UniformRand() - 1.;   // cosθ均匀分布
  G4double phi = 2. * CLHEP::pi * G4UniformRand(); // φ均匀分布
  G4double sinTheta = std::sqrt(1. - cosTheta * cosTheta);
  G4double dx = sinTheta * std::cos(phi);
  G4double dy = sinTheta * std::sin(phi);
  G4double dz = cosTheta;

  // fParticleGun->SetParticleMomentumDirection(G4ThreeVector(-12.5 - 0, -12.5
  // -0 , 0-(-28)));//0.7,0.5,0.85//0.2,-0.7,0.91
  G4ThreeVector direction = fEndPoint - fSourcePoint;
  if (direction.mag2() == 0.) {
    G4Exception("PrimaryGeneratorAction::GeneratePrimaries",
                "PrimaryGenerator001", FatalException,
                "Gamma end point must be different from the source position.");
  }
  G4cout << "Gamma incident direction: " << direction.unit() << G4endl;
  fParticleGun->SetParticleMomentumDirection(direction.unit());

  //    G4double x0 = (2 * G4UniformRand() - 1) * 49; // X ∈ [-50,50]
  //    G4double y0 = (2 * G4UniformRand() - 1) * 49; // Y ∈ [-50,50]
  //    G4double z0 = (2 * G4UniformRand() - 1) * 24; // Z ∈ [-50,50]

  //%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%
  fParticleGun->SetParticlePosition(fSourcePoint); //-28
  fParticleGun->GeneratePrimaryVertex(anEvent);
  G4int eventID = anEvent->GetEventID();
}*/

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......
