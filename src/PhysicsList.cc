/////////////////////////////////////////////////////////
//
// Apr/2015  E. Nacher -> PhysicsList.cc
//
// Physics List is a simplification of the LXePhysicsList
// ($G4INSTALL/examples/extended/optical/LXe). EM physics
// just registering G4EmStandardPhysics and no Decay Physics.
//
////////////////////////////////////////////////////////

#include "PhysicsList.hh"
#include "G4EmStandardPhysics.hh"
#include "G4OpticalParameters.hh"
#include "G4OpticalPhoton.hh"
#include "G4OpticalPhysics.hh"
#include "G4ProcessManager.hh"
#include "G4Scintillation.hh"
// #include "G4OpticalProcessIndex.hh"
#include "G4Cerenkov.hh"
#include "G4Material.hh"
#include "G4OpAbsorption.hh"
#include "G4OpBoundaryProcess.hh"
#include "G4OpMieHG.hh"
#include "G4OpRayleigh.hh"
#include "G4OpticalParameters.hh"
#include "G4ParticleDefinition.hh"
#include "G4ParticleTable.hh"
#include "G4ParticleTypes.hh"
#include "G4ProcessManager.hh"
#include "G4Scintillation.hh"
#include "G4SystemOfUnits.hh"
#include "G4VModularPhysicsList.hh"
#include "G4VUserPhysicsList.hh"
#include "globals.hh"

#include "G4MaterialTable.hh"

PhysicsList::PhysicsList(G4int ver) {
  RegisterPhysics(new G4EmStandardPhysics());
  AddTransportation();

  G4OpticalPhysics *opticalPhysics = new G4OpticalPhysics();
  // opticalPhysics->SetFiniteRiseTime(true);
  // G4OpticalParameters->SetScintFiniteRiseTime(true);
  // G4Scintillation::SetFiniteRiseTime(true);
  RegisterPhysics(opticalPhysics);
}

void PhysicsList::SetCuts() { SetCutsWithDefault(); }
