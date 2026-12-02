//
// ********************************************************************
// * License and Disclaimer                                           *
// *                                                                  *
// * The  Geant4 software  is  copyright of the Copyright Holders  of *
// * the Geant4 Collaboration.  It is provided  under  the terms  and *
// * conditions of the Geant4 Software License,  included in the file *
// * LICENSE and available at  http://cern.ch/geant4/license .  These *
// * include a list of copyright holders.                             *
// *                                                                  *
// * Neither the authors of this software system, nor their employing *
// * institutes,nor the agencies providing financial support for this *
// * work  make  any representation or  warranty, express or implied, *
// * regarding  this  software system or assume any liability for its *
// * use.  Please see the license in the file  LICENSE  and URL above *
// * for the full disclaimer and the limitation of liability.         *
// *                                                                  *
// * This  code  implementation is the result of  the  scientific and *
// * technical work of the GEANT4 collaboration.                      *
// * By using,  copying,  modifying or  distributing the software (or *
// * any work based  on the software)  you  agree  to acknowledge its *
// * use  in  resulting  scientific  publications,  and indicate your *
// * acceptance of all terms of the Geant4 Software license.          *
// ********************************************************************
//
//
/// \file B1/include/RunAction.hh
/// \brief Definition of the B1::RunAction class

#ifndef B1RunAction_h
#define B1RunAction_h 1

#include "G4UserRunAction.hh"
#include "G4Accumulable.hh"
#include "globals.hh"
#include "G4ThreeVector.hh"
#include "RootOutput.hh"

#include <filesystem>

class G4Run;
class G4GenericMessenger;

/// Truth-level information for a valid Compton+photoelectric coincidence event
struct ComptonTruth {
  G4ThreeVector primaryPosition;
  G4ThreeVector primaryDirection;
  G4ThreeVector incidentGammaDir;
  G4double incidentGammaEnergy;
  G4ThreeVector comptonPosition;
  G4ThreeVector scatteredGammaDir;
  G4double scatteredGammaEnergy;
  G4ThreeVector recoilElectronDir;
  G4double recoilElectronEnergy;
  G4ThreeVector photoelectricPosition;
  G4bool comptonSet;
  G4bool photoelectricSet;
};

/// Truth-level information for a valid pair-production event in CsI
struct PairTruth {
  G4ThreeVector primaryPosition;
  G4ThreeVector primaryDirection;
  G4ThreeVector incidentGammaDir;
  G4double incidentGammaEnergy = 0.;

  G4ThreeVector pairPosition;
  G4double pairTime = 0.;

  G4ThreeVector electronDir;
  G4double electronEnergy = 0.;
  G4ThreeVector positronDir;
  G4double positronEnergy = 0.;

  G4ThreeVector annihilationPosition;
  G4double annihilationTime = 0.;
  G4ThreeVector annihGamma1Dir;
  G4double annihGamma1Energy = 0.;
  G4ThreeVector annihGamma2Dir;
  G4double annihGamma2Energy = 0.;

  G4int nBGO511 = 0;
  G4double bgo511EnergySum = 0.;
  G4ThreeVector bgo511Pos1;
  G4ThreeVector bgo511Pos2;

  G4bool pairSet = false;
  G4bool electronSet = false;
  G4bool positronSet = false;
  G4bool annihilationSet = false;
};

/// Run action class
///
/// In EndOfRunAction(), it calculates the dose in the selected volume
/// from the energy deposit accumulated via stepping and event actions.
/// The computed dose is then printed on the screen.


class RunAction : public G4UserRunAction
{
  public:
    RunAction();
    ~RunAction() override;

    void BeginOfRunAction(const G4Run*) override;
    void   EndOfRunAction(const G4Run*) override;

    void AddEdep (G4double edep);
    void AddPhoton(G4double nPhotons);
    static std::string GetOutputPathString() { return std::string(fOutputPath); }
    static std::string GetStudyModeString() { return std::string(fStudyMode); }
    static bool IsPairMode() { return std::string(fStudyMode) == "pair"; }
    static bool WritesRoot() { return fWriteRoot; }
    static bool WritesText() { return fWriteText; }
    static bool WritesCsv() { return fWriteCsv; }
    RootOutput& GetRootOutput() { return fRootOutput; }
    /// Append a single Compton truth event line to the thread-local combined CSV file
    static void AppendTruthToCombinedFile(G4int eventID, const ComptonTruth& t);
    /// Append a single pair-production truth event line to the thread-local combined CSV file
    static void AppendPairTruthToCombinedFile(G4int eventID, const PairTruth& t);
  private:
    // public:
    G4GenericMessenger* fMessenger = nullptr;
    G4Accumulable<G4double> fEdep = 0.;
    G4Accumulable<G4double> fEdep2 = 0.;
    G4Accumulable<G4double> fnPhotons = 0.;
    G4Accumulable<G4double> fnPhotons2 = 0.;
    static G4String fOutputPath;
    static G4String fStudyMode;  // "compton" or "pair"
    static G4bool fWriteRoot;
    static G4bool fWriteText;
    static G4bool fWriteCsv;
    static G4bool fSiPMPde;
    static G4bool fSiPMTimeSmearing;
    static G4bool fWriteWaveforms;
    static G4bool fWriteRawSiPMHits;
    static G4String fRootFileName;
    static G4String fActiveRootFile;
    static std::uint64_t fResponseSeed;
    std::filesystem::path fRootReservation;
    RootOutput fRootOutput;
public:
    G4double xmin,ymin;
    G4double xmax,ymax;
    G4int binsize,xbinsize,ybinsize;
    G4int nbins,xnbins,ynbins;


};


#endif

