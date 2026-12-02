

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

//    G4Element* C = nist->FindOrBuildElement("C");
//    G4Element* H = nist->FindOrBuildElement("H");
//    G4Material* EJ232 = new G4Material("EJ232", 1.032*g/cm3, 2);
//    EJ232->AddElement(C, 0.929); // 5.13
//    EJ232->AddElement(H, 0.071);//4.66

G4Element* Bi = nist->FindOrBuildElement("Bi");
G4Element* Ge = nist->FindOrBuildElement("Ge");
G4Element* O = nist->FindOrBuildElement("O");

G4Material* BGO = new G4Material("BGO", 7.13*g/cm3, 3);
BGO->AddElement(Bi, 4);
BGO->AddElement(Ge, 3);
BGO->AddElement(O, 12);


    G4Material* silicone = new G4Material("Silicone", 0.99*g/cm3, 4);//pdms
    silicone->AddElement(nist->FindOrBuildElement("C"), 2);
    silicone->AddElement(nist->FindOrBuildElement("H"), 6);
    silicone->AddElement(nist->FindOrBuildElement("O"), 1);
    silicone->AddElement(nist->FindOrBuildElement("Si"), 1);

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

    G4Box* siBox = new G4Box("si", 5.035 * cm, 5.035 * cm, 2.535 * cm);//0.2mm
    G4LogicalVolume* siLog = new G4LogicalVolume(siBox, Si, "SiLog");
    auto physSi=new G4PVPlacement(0, G4ThreeVector(), siLog, "Si", worldLog, false, 0,checkOverlaps);

    G4Box* SiliconeBox = new G4Box("Silicone", 5.015 * cm, 5.015 * cm, 2.515 * cm);//0.15
    G4LogicalVolume* SiliconeLog = new G4LogicalVolume(SiliconeBox, silicone, "SiLog");
    auto physSilicone=new G4PVPlacement(0, G4ThreeVector(), SiliconeLog, "Silicone", siLog, false, 0,checkOverlaps);

    // 定义闪烁体几何
    G4Box* scintillatorBox = new G4Box("Scintillator", 5 * cm, 5 * cm, 2.5 * cm);//10x10x5cm尺寸
    G4LogicalVolume* scintillatorLog = new G4LogicalVolume(scintillatorBox, BGO, "ScintillatorLog");
    auto physSci=new G4PVPlacement(0, G4ThreeVector(), scintillatorLog, "Scintillator",  SiliconeLog, false, 0,checkOverlaps);

////////////////////////////////////////////////////////////////////////

    G4MaterialPropertiesTable* mpt = new G4MaterialPropertiesTable();

    // 定义闪烁光波长分布
    //340     350      360      370      380       390      400        410        420       430       440     450      460  nm
    //3.64     3.54     3.44    3.35     3.26       3.18     3.1       3.02        2.95     2.88       2.81    2.75     2.69


    const G4int num = 8;
G4double energies[num] = {

    1.77*eV,  // 700 nm
          1.91*eV  ,  //650 nm
         2.07*eV,  // 600 nm
         2.25*eV,  // 550 nm (峰值)
         2.48*eV,  // 500 nm
         2.76*eV  , //450nm
         3.10*eV ,  // 400 nm
         3.54*eV ,//350nm
};
G4double emissionSpectrum[num] = {

    0.01,   // 700 nm
    0.18,
    0.4,
    0.6,
    1,   // 500 nm
    0.82,   // 450 nm
    0.2,
    0.02
};
    mpt->AddProperty("SCINTILLATIONCOMPONENT1", energies, emissionSpectrum, num);


    // 定义折射率

    G4double refractiveIndex[num] = {2.08, 2.1, 2.12, 2.13, 2.15, 2.16, 2.2, 2.3};           // 折射率
    mpt->AddProperty("RINDEX", energies, refractiveIndex, num);

 const G4int num2 = 8;
G4double energies2[num2] = {
    1.77*eV,  // 700 nm
            1.91*eV  ,  //650 nm
           2.07*eV,  // 600 nm
           2.25*eV,  // 550 nm (峰值)
           2.48*eV,  // 500 nm
           2.76*eV  , //450nm
           3.10*eV ,  // 400 nm
           3.54*eV ,//350nm
};
G4double absorption[num2] = {
    12*cm,
    11*cm,
    10.5*cm,
    10.2*cm,
    9.8*cm,
    8.5*cm,
    8*cm,
    7*cm
};

    mpt -> AddProperty("ABSLENGTH", energies2, absorption,num2);
    // 定义闪烁光时间特性
    mpt->AddConstProperty("SCINTILLATIONRISETIME1", 2.8*ns);//0.35*ns
    mpt->AddConstProperty("SCINTILLATIONTIMECONSTANT1", 300*ns);
    mpt->AddConstProperty("SCINTILLATIONYIELD", 8000 / MeV);     // 光产额
    mpt->AddConstProperty("RESOLUTIONSCALE", 1.0);                // 分辨率

    BGO->SetMaterialPropertiesTable(mpt);


    //G4double photonEnergy[2] = { 2.69 * eV,3.64 * eV}; // 光子能量
    G4MaterialPropertiesTable* mptAir = new G4MaterialPropertiesTable();
    G4double refractiveIndexAir[] = {1.0, 1.0,1.0, 1.0,1.0};        // 空气的折射率
    mptAir->AddProperty("RINDEX", energies, refractiveIndexAir, 5);
    air->SetMaterialPropertiesTable(mptAir);

    G4MaterialPropertiesTable* mptsilicone = new G4MaterialPropertiesTable();
    G4double refractiveIndexsilicone[] = {1.4, 1.4,1.4, 1.4,1.4 };
    G4double absorblengthsilicone[] = {10 *m , 10 *m, 10 *m, 10 *m, 10 *m};
    mptsilicone->AddProperty("RINDEX", energies, refractiveIndexsilicone, 5);
    mptsilicone -> AddProperty("ABSLENGTH", energies, absorblengthsilicone,5);
    silicone->SetMaterialPropertiesTable(mptsilicone);

    // 300    400   450   500   600   700   800   900   nm
    // 4.13  3.10   2.75   2.48  2.06  1.77 1.55  1.38   eV
    // 0.15   0.47   0.52  0.47  0.3  0.16  0.09   0.04

    G4MaterialPropertiesTable* sipmMPT = new G4MaterialPropertiesTable();
    G4double pde_e[] = {1.38, 1.55, 1.77, 2.06, 2.48, 2.75, 3.1, 4.13};
    //G4double pde[] = {0.04, 0.09, 0.16, 0.3, 0.47, 0.52, 0.47, 0.15};
    G4double pde[] = {1,1,1,1,1,1,1,1};
    G4double refractiveIndexsi[]={3.48,3.48,3.48,3.48,3.48};
    G4double REF[] =  {0,0,0,0,0,0,0,0};
    sipmMPT->AddProperty("EFFICIENCY", pde_e, pde, 8);     // 探测效率
    sipmMPT->AddProperty("REFLECTIVITY", pde_e,REF, 8);// 无反射
    sipmMPT->AddProperty("RINDEX", energies, refractiveIndexsi, num);
    Si->SetMaterialPropertiesTable(sipmMPT);




    // 定义光学表面
    G4OpticalSurface* plasticSiliconeSurf = new G4OpticalSurface("PlasticSilicone");
    plasticSiliconeSurf->SetType(dielectric_dielectric);
    plasticSiliconeSurf->SetModel(unified);
    plasticSiliconeSurf->SetFinish(ground);
    plasticSiliconeSurf->SetSigmaAlpha(0.1);
    G4LogicalBorderSurface* surface = new G4LogicalBorderSurface("Surface", physSci, physSilicone, plasticSiliconeSurf);
   // G4MaterialPropertiesTable* psSurfMPT = new G4MaterialPropertiesTable();
   // psSurfMPT->AddConstProperty("SIGMA_ALPHA", 0.1); // 表面粗糙度
  //  plasticSiliconeSurf->SetMaterialPropertiesTable(psSurfMPT);
  //  new G4LogicalSkinSurface("PlasticSurface", plasticLV, plasticSiliconeSurf);

//    G4OpticalSurface* opticalSurface = new G4OpticalSurface("OpticalSurface");
//    opticalSurface->SetType(dielectric_dielectric);
//    opticalSurface->SetFinish(polished);
//    opticalSurface->SetModel(glisur);

    // 将光学表面应用到闪烁体的6个面
   // G4LogicalBorderSurface* surface = new G4LogicalBorderSurface("Surface", physSci, physSilicone, plasticSiliconeSurf);



    //

    G4OpticalSurface* sipmSurface = new G4OpticalSurface("SiPMSurface");
    sipmSurface->SetType(dielectric_metal);
    sipmSurface->SetModel(unified);
    sipmSurface->SetFinish(ground);
    plasticSiliconeSurf->SetSigmaAlpha(0.1);
    G4LogicalBorderSurface* RefCrySurface =   new G4LogicalBorderSurface("SiPMSurface",physSilicone, physSi,sipmSurface);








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