

//DetectorConstruction.cc

#include "DetectorConstruction.hh"

#include "G4RunManager.hh"
#include "G4NistManager.hh"
#include "G4Box.hh"
#include "G4Tubs.hh"
#include "G4LogicalVolume.hh"
#include "G4PVPlacement.hh"
#include "G4SystemOfUnits.hh"
#include "G4OpticalSurface.hh"
#include "G4MaterialPropertiesTable.hh"
#include "G4Material.hh"
#include "G4MaterialTable.hh"
#include "G4PVPlacement.hh"
#include "G4LogicalBorderSurface.hh"
#include "G4OpticalSurface.hh"
#include "G4Scintillation.hh"
#include "G4SubtractionSolid.hh"
namespace B1
{

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

G4VPhysicalVolume* DetectorConstruction::Construct()
{
  // Get nist material manager
  G4NistManager* nist = G4NistManager::Instance();
  G4Material* Si = nist->FindOrBuildMaterial("G4_Si");


    G4Material* PbF2 = new G4Material("PbF2", 7.77*g/cm3, 2); // 密度为5.75 g/cm³
    PbF2->AddElement(nist->FindOrBuildElement("Pb"), 1); // 添加1个Pb原子
    PbF2->AddElement(nist->FindOrBuildElement("F"), 2);  // 添加2个F原子

    // 定义空气材料
    G4Material* air = nist->FindOrBuildMaterial("G4_AIR");

    G4bool checkOverlaps = true;
    // 定义世界几何
    G4Box* worldBox = new G4Box("World", 10 * cm, 10 * cm, 10 * cm);
    G4LogicalVolume* worldLog = new G4LogicalVolume(worldBox, air, "WorldLog");
    auto physWorld = new G4PVPlacement(nullptr,  // no rotation
        G4ThreeVector(),                           // at (0,0,0)
        worldLog,                                // its logical volume
        "physWorld",                                   // its name
        nullptr,                                   // its mother  volume
        false,                                     // no boolean operation
        0,                                         // copy number
        checkOverlaps);                            // overlaps checking



    G4Box* siBox = new G4Box("si", 5.1 * cm, 5.1 * cm, 5.1 * cm);
    G4LogicalVolume* siLog = new G4LogicalVolume(siBox, Si, "SiLog");

    auto physSi=new G4PVPlacement(0, G4ThreeVector(), siLog, "Si", worldLog, false, 0,checkOverlaps);

    // 定义闪烁体几何
    G4Box* scintillatorBox = new G4Box("Scintillator", 5 * cm, 5 * cm, 5 * cm);
    G4LogicalVolume* scintillatorLog = new G4LogicalVolume(scintillatorBox, PbF2, "ScintillatorLog");
    auto physSci=new G4PVPlacement(0, G4ThreeVector(), scintillatorLog, "Scintillator",  siLog, false, 0,checkOverlaps);



    G4MaterialPropertiesTable* mpt = new G4MaterialPropertiesTable();

    // 定义折射率
    // 300   400   500   600   700   800  nm
    // 4.13  3.10  2.48  2.07  1.77  1.55 eV
    // 1.94  1.82  1.78  1.77  1.76  1.75
    G4double photonEnergy[6] = {1.55 * eV, 1.77 * eV, 2.07 * eV , 2.48 * eV ,3.10 * eV, 4.13 * eV}; // 光子能量
    G4double refractiveIndex[6] = {1.75, 1.76, 1.77, 1.78, 1.82, 1.94};           // 折射率
    mpt->AddProperty("RINDEX", photonEnergy, refractiveIndex, 6);

    // 定义闪烁光波长分布
    //200   250   300    350    400   nm
    //6.2   4.96  4.13   3.54   3.10  eV
    //0.1    0.5    1    0.7    0.3
    G4double scintEnergy[] = {3.1 * eV, 3.54 * eV, 4.13 * eV, 4.96 * eV, 6.2 * eV}; // 光子能量
    G4double scintSpectrum[] = {0.3, 0.7, 1 , 0.5, 0.1};              // 波长分布强度
    mpt->AddProperty("SCINTILLATIONCOMPONENT1", scintEnergy, scintSpectrum, 5);

   // G4double absorblength[] = {10 *cm, 10 *cm, 10 *cm , 10 *cm , 10 *cm , 10 *cm};
    G4double absorblength[] = {15 *cm, 25 *cm, 70 *cm , 70 *cm , 150 *cm , 200 *cm};
    mpt -> AddProperty("ABSLENGTH", photonEnergy, absorblength,6);
    // 定义闪烁光时间特性
    mpt->AddConstProperty("SCINTILLATIONTIMECONSTANT1", 5 * ns); // 时间常数
    mpt->AddConstProperty("SCINTILLATIONYIELD", 1000 / MeV);     // 光产额
    mpt->AddConstProperty("RESOLUTIONSCALE", 1.0);                // 分辨率

    // 将光学属性附加到PbF2材料
    PbF2->SetMaterialPropertiesTable(mpt);

    G4MaterialPropertiesTable* mptAir = new G4MaterialPropertiesTable();
    G4double refractiveIndexAir[] = {1.0, 1.0, 1.0, 1.0, 1.0, 1.0};        // 空气的折射率
    mptAir->AddProperty("RINDEX", photonEnergy, refractiveIndexAir, 6);
    air->SetMaterialPropertiesTable(mptAir);

    G4MaterialPropertiesTable* mptSi = new G4MaterialPropertiesTable();
    G4double refractiveIndexSi[] = {1.4, 1.4, 1.4, 1.4, 1.4, 1.4};
    G4double absorblengthSi[] = {0.001 *mm, 0.001 *mm, 0.001 *mm ,0.001 *mm , 0.001 *mm , 0.001 *mm};
    mptSi->AddProperty("RINDEX", photonEnergy, refractiveIndexSi, 6);
    mptSi -> AddProperty("ABSLENGTH", photonEnergy, absorblengthSi,6);
    Si->SetMaterialPropertiesTable(mptSi);

    // 定义光学表面
    G4OpticalSurface* opticalSurface = new G4OpticalSurface("OpticalSurface");
    opticalSurface->SetType(dielectric_dielectric);
    opticalSurface->SetFinish(polished);
    opticalSurface->SetModel(glisur);

    // 将光学表面应用到闪烁体的6个面
    G4LogicalBorderSurface* surface = new G4LogicalBorderSurface("Surface", physSci, physSi, opticalSurface);

//    G4OpticalSurface* OPALGAGGSurface =
//                new G4OpticalSurface("ALGAGGSurface");
//
//    OPALGAGGSurface->SetType(dielectric_metal);
//    OPALGAGGSurface->SetModel(glisur);
//    OPALGAGGSurface->SetFinish(polished);
//
//    G4LogicalBorderSurface* RefCrySurface =
//            new G4LogicalBorderSurface("ALGAGGSurface",phyGAGG,
//                                       phyAL,OPALGAGGSurface);

  //
  return physWorld;


//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

}
}