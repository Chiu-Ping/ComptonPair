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
/// \file B1/include/DetectorConstruction.hh
/// \brief Definition of the B1::DetectorConstruction class

#ifndef B1DetectorConstruction_h
#define B1DetectorConstruction_h 1

#include "G4VUserDetectorConstruction.hh"
#include "globals.hh"
#include "G4SystemOfUnits.hh"
#include <fstream>
#include <map>
#include <vector>
#include <sstream>
#include "G4Material.hh"
#include "G4OpticalSurface.hh"
#include "G4LogicalBorderSurface.hh"
#include "G4LogicalSkinSurface.hh"
#include "G4MaterialPropertiesTable.hh"

class G4VPhysicalVolume;
class G4LogicalVolume;
class G4GenericMessenger;

/// Detector construction class to define materials and geometry.


class DetectorConstruction : public G4VUserDetectorConstruction
{
  public:
    DetectorConstruction();
    ~DetectorConstruction();

    G4VPhysicalVolume* Construct();

   // G4LogicalVolume* GetScoringVolume() const { return fScoringVolume; }

//  protected:

private:
    void DefineMaterials();
    void ConstructCsI();
   void ConstructBGOArray();
    void ConstructSiPM();
    void SetupOpticalProperties();
    void SetupSurfaces();
    void SetupRoughenedCsISurface();
   void SetVisualization();

    // 材料定义
//    G4Material* worldMat;
    G4Material* CsI;
    G4Material* BGO;
    G4Material* teflon;
    G4Material* Si;
    G4Material* air;
    G4Material* silicone;

    G4double csiSize;
    G4double bgoCrossSection;
    G4double bgoLength;
    G4double siliconeThickness;
    G4double sipmSizeXY;
    G4double sipmThickness;
    G4bool bgoTapered = false;
    G4bool csiRoughened = false;
    G4GenericMessenger* detectorMessenger = nullptr;

    // 光学表面
    G4OpticalSurface* siliconeSurface;
    G4OpticalSurface* sipmSurface;
    G4OpticalSurface* csiSurface;
    G4OpticalSurface* bgoSurface;

    G4LogicalVolume* worldLV;
    G4LogicalVolume* csiLV;
    G4LogicalVolume* bgoLV;
    G4LogicalVolume* siliconeLV;
    G4LogicalVolume* sipmLV;
    std::vector<G4VPhysicalVolume*> bgoPhysVolumes;
    std::vector<G4VPhysicalVolume*> sipmPhysVolumes;

};


//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

#endif
