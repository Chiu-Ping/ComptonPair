

// DetectorConstruction.cc

#include "DetectorConstruction.hh"

#include "G4Box.hh"
#include "G4Colour.hh"
#include "G4ExtrudedSolid.hh"
#include "G4GenericMessenger.hh"
#include "G4LogicalBorderSurface.hh"
#include "G4LogicalVolume.hh"
#include "G4Material.hh"
#include "G4MaterialPropertiesTable.hh"
#include "G4MaterialTable.hh"
#include "G4NistManager.hh"
#include "G4OpticalSurface.hh"
#include "G4PVPlacement.hh"
#include "G4RunManager.hh"
#include "G4Scintillation.hh"
#include "G4SubtractionSolid.hh"
#include "G4SystemOfUnits.hh"
#include "G4Tubs.hh"
#include "G4VisAttributes.hh"
#include <fstream>
#include <sstream>

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

DetectorConstruction::DetectorConstruction()
    : air(nullptr), CsI(nullptr), BGO(nullptr), Si(nullptr), silicone(nullptr),
      worldLV(nullptr), csiLV(nullptr), siliconeSurface(nullptr),
      sipmSurface(nullptr), csiSurface(nullptr) {
  csiSize = 5.0 * cm;
  bgoCrossSection = 0.18 * cm;
  bgoLength = 0.5 * cm;
  siliconeThickness = 0.01 * cm;
  sipmSizeXY = csiSize;
  sipmThickness = 0.2 * cm;
  DefineMaterials();
  SetupOpticalProperties();

  detectorMessenger = new G4GenericMessenger(this, "/detector/", "Detector geometry");
  detectorMessenger->DeclareProperty("bgoTapered", bgoTapered,
      "Use a 1 mm tapered tip on the CsI-facing end of each BGO bar.")
      .SetStates(G4State_PreInit).SetToBeBroadcasted(false);
  detectorMessenger->DeclareProperty("csiRoughened", csiRoughened,
      "Use the rough CsI optical surface with sigma alpha of 0.05 radians.")
      .SetStates(G4State_PreInit).SetToBeBroadcasted(false);
}
DetectorConstruction::~DetectorConstruction() { delete detectorMessenger; }

void DetectorConstruction::DefineMaterials() {

  G4NistManager *nist = G4NistManager::Instance();

  // 使用成员变量而不是局部变量
  Si = nist->FindOrBuildMaterial("G4_Si");

  G4Element *Cs = nist->FindOrBuildElement("Cs");
  G4Element *I = nist->FindOrBuildElement("I");
  CsI = new G4Material("CsI", 4.51 * g / cm3, 2);
  CsI->AddElement(Cs, 1);
  CsI->AddElement(I, 1);

  G4Element *Bi = nist->FindOrBuildElement("Bi");
  G4Element *Ge = nist->FindOrBuildElement("Ge");
  G4Element *O = nist->FindOrBuildElement("O");
  BGO = new G4Material("BGO", 7.13 * g / cm3, 3);
  BGO->AddElement(Bi, 4);
  BGO->AddElement(Ge, 3);
  BGO->AddElement(O, 12);

  silicone = new G4Material("Silicone", 0.99 * g / cm3, 4); // pdms
  silicone->AddElement(nist->FindOrBuildElement("C"), 2);
  silicone->AddElement(nist->FindOrBuildElement("H"), 6);
  silicone->AddElement(nist->FindOrBuildElement("O"), 1);
  silicone->AddElement(nist->FindOrBuildElement("Si"), 1);

  air = nist->FindOrBuildMaterial("G4_AIR");
}

void DetectorConstruction::SetupOpticalProperties() {
  // CsI的光学性质
  G4MaterialPropertiesTable *csiMPT = new G4MaterialPropertiesTable();

  // CsI发射光谱
  const G4int csiNumEntries = 10;
  G4double photonEnergy[csiNumEntries] = {
      1.550 * eV, // 800 nm (最低能量)
      1.653 * eV, // 750 nm
      1.771 * eV, // 700 nm
      1.907 * eV, // 650 nm
      2.066 * eV, // 600 nm
      2.254 * eV, // 550 nm
      2.480 * eV, // 500 nm
      2.755 * eV, // 450 nm
      3.100 * eV, // 400 nm
      3.542 * eV  // 350 nm (最高能量)
  };

  G4double scintillationIntensity[csiNumEntries] = {
      1.0, // 800 nm
      1.8, // 750 nm
      3.0, // 700 nm
      4.6, // 650 nm
      7.0, // 600 nm
      8.4, // 550 nm
      6.0, // 500 nm
      2.2, // 450 nm
      1.8, // 400 nm
      0.2  // 350 nm
  };
  const G4int numEntriesAbs = 6;
  G4double photonEnergyAbs[numEntriesAbs] = {
      1.550 * eV, // 800 nm
      1.771 * eV, // 700 nm
      2.066 * eV, // 600 nm
      2.480 * eV, // 500 nm
      3.100 * eV, // 400 nm
      3.542 * eV  // 350 nm
  };

  G4double absorptionLength[numEntriesAbs] = {
      46.0 * cm, // 800 nm
      38.0 * cm, // 700 nm
      34.0 * cm, // 600 nm
      28.0 * cm, // 500 nm
      22.0 * cm, // 400 nm
      18.0 * cm  // 350 nm
  };
  csiMPT->AddProperty("SCINTILLATIONCOMPONENT1", photonEnergy,
                      scintillationIntensity, csiNumEntries);
  csiMPT->AddProperty("ABSLENGTH", photonEnergyAbs, absorptionLength,
                      numEntriesAbs);

  csiMPT->AddConstProperty("SCINTILLATIONYIELD", 55000. / MeV); // 光子产额55000
  csiMPT->AddConstProperty("RESOLUTIONSCALE", 1.0);
  csiMPT->AddConstProperty("SCINTILLATIONRISETIME1", 15.0 * ns);
  csiMPT->AddConstProperty("SCINTILLATIONTIMECONSTANT1", 1020. * ns);
  // 折射率
  G4double csiRindex[csiNumEntries] = {1.8, 1.8, 1.8, 1.8, 1.8,
                                       1.8, 1.8, 1.8, 1.8, 1.8};
  csiMPT->AddProperty("RINDEX", photonEnergy, csiRindex, csiNumEntries);
  CsI->SetMaterialPropertiesTable(csiMPT);

  // BGO的光学性质
  G4MaterialPropertiesTable *mpt = new G4MaterialPropertiesTable();
  const G4int num = 8;
  G4double energies[num] = {
      1.77 * eV, // 700 nm
      1.91 * eV, // 650 nm
      2.07 * eV, // 600 nm
      2.25 * eV, // 550 nm (峰值)
      2.48 * eV, // 500 nm
      2.76 * eV, // 450nm
      3.10 * eV, // 400 nm
      3.54 * eV, // 350nm
  };
  G4double emissionSpectrum[num] = {0.01, 0.18, 0.4, 0.6, 1, 0.82, 0.2, 0.02};
  mpt->AddProperty("SCINTILLATIONCOMPONENT1", energies, emissionSpectrum, num);

  // 定义折射率
  G4double refractiveIndex[num] = {2.08, 2.1,  2.12, 2.13,
                                   2.15, 2.16, 2.2,  2.3}; // 折射率
  mpt->AddProperty("RINDEX", energies, refractiveIndex, num);

  const G4int num2 = 8;
  G4double energies2[num2] = {1.77 * eV, 1.91 * eV, 2.07 * eV, 2.25 * eV,
                              2.48 * eV, 2.76 * eV, 3.10 * eV, 3.54 * eV};
  G4double absorption[num2] = {12 * cm,  11 * cm,  10.5 * cm, 10.2 * cm,
                               9.8 * cm, 8.5 * cm, 8 * cm,    7 * cm};
  mpt->AddProperty("ABSLENGTH", energies2, absorption, num2);
  // 定义闪烁光时间特性
  mpt->AddConstProperty("SCINTILLATIONRISETIME1", 2.8 * ns); // 0.35*ns
  mpt->AddConstProperty("SCINTILLATIONTIMECONSTANT1", 300 * ns);
  mpt->AddConstProperty("SCINTILLATIONYIELD", 8000 / MeV); // 光产额
  mpt->AddConstProperty("RESOLUTIONSCALE", 1.0);           // 分辨率

  BGO->SetMaterialPropertiesTable(mpt);

  // Teflon的光学性质（反射层）
  G4MaterialPropertiesTable *siliconeMPT = new G4MaterialPropertiesTable();

  G4double siliconeEnergy[2] = {1.0 * eV, 6.0 * eV};
  G4double siliconeReflectivity[2] = {0.95, 0.95}; // 高反射率
  G4double siliconeRindex[2] = {1.35, 1.35};

  siliconeMPT->AddProperty("REFLECTIVITY", siliconeEnergy, siliconeReflectivity,
                           2);
  siliconeMPT->AddProperty("RINDEX", siliconeEnergy, siliconeRindex, 2);

  silicone->SetMaterialPropertiesTable(siliconeMPT);

  // air
  G4MaterialPropertiesTable *mptAir = new G4MaterialPropertiesTable();
  G4double refractiveIndexAir[] = {1.0, 1.0, 1.0, 1.0,
                                   1.0, 1,   1,   1}; // 空气的折射率
  mptAir->AddProperty("RINDEX", energies, refractiveIndexAir, 8);
  air->SetMaterialPropertiesTable(mptAir);

  // sipm
  G4MaterialPropertiesTable *sipmMPT = new G4MaterialPropertiesTable();
  G4double pde_e[] = {1.38, 1.55, 1.77, 2.06, 2.48, 2.75, 3.1, 4.13};
  // G4double pde[] = {0.04, 0.09, 0.16, 0.3, 0.47, 0.52, 0.47, 0.15};
  G4double pde[] = {1, 1, 1, 1, 1, 1, 1, 1};
  G4double refractiveIndexsi[] = {3.48, 3.48, 3.48, 3.48, 3.48, 3.48, 3.48, 3.48};
  G4double REF[] = {0, 0, 0, 0, 0, 0, 0, 0};
  sipmMPT->AddProperty("EFFICIENCY", pde_e, pde, 8);   // 探测效率
  sipmMPT->AddProperty("REFLECTIVITY", pde_e, REF, 8); // 无反射
  sipmMPT->AddProperty("RINDEX", energies, refractiveIndexsi, 8);
  Si->SetMaterialPropertiesTable(sipmMPT);
}

G4VPhysicalVolume *DetectorConstruction::Construct() {

  G4bool checkOverlaps = true;
  G4double worldSize = 20.0 * cm;
  G4double world_Zlength = 120.0 * cm;
  G4Box *worldSolid =
      new G4Box("World", worldSize / 2, worldSize / 2, world_Zlength);
  worldLV = new G4LogicalVolume(worldSolid, air, "World");
  G4VPhysicalVolume *worldPV = new G4PVPlacement(
      0, G4ThreeVector(), worldLV, "World", 0, false, 0, checkOverlaps);

  ConstructCsI();
  ConstructBGOArray();
  ConstructSiPM();
  //      SetVisualization();
  // 设置光学表面
  SetupSurfaces();
  if (csiRoughened) {
    SetupRoughenedCsISurface();
  }

  return worldPV;
}

void DetectorConstruction::SetupRoughenedCsISurface() {
  csiSurface = new G4OpticalSurface("CsIRoughSurface");
  csiSurface->SetType(dielectric_dielectric);
  csiSurface->SetModel(unified);
  csiSurface->SetFinish(ground);
  csiSurface->SetSigmaAlpha(0.05);

  G4double energy[] = {1.0 * eV, 6.0 * eV};
  G4double zero[] = {0.0, 0.0};
  auto* properties = new G4MaterialPropertiesTable;
  properties->AddProperty("SPECULARLOBECONSTANT", energy, zero, 2);
  properties->AddProperty("SPECULARSPIKECONSTANT", energy, zero, 2);
  properties->AddProperty("BACKSCATTERCONSTANT", energy, zero, 2);
  csiSurface->SetMaterialPropertiesTable(properties);
  new G4LogicalSkinSurface("CsIRoughSkinSurface", csiLV, csiSurface);
}

void DetectorConstruction::ConstructCsI() {
  G4Box *csiSolid = new G4Box("CsI", csiSize / 2, csiSize / 2, csiSize / 2);
  csiLV = new G4LogicalVolume(csiSolid, CsI, "CsI");
  new G4PVPlacement(0, G4ThreeVector(), csiLV, "CsI", worldLV, false, 0);
}

void DetectorConstruction::ConstructBGOArray() {

  const G4double halfWidth = bgoCrossSection / 2;
  const G4double halfLength = bgoLength / 2;
  G4VSolid* bgoCoreSolid;
  if (bgoTapered) {
    const std::vector<G4TwoVector> outline = {
        {-halfWidth, -halfWidth}, {-halfWidth, halfWidth},
        {halfWidth, halfWidth}, {halfWidth, -halfWidth}};
    const std::vector<G4ExtrudedSolid::ZSection> sections = {
        {-halfLength, {}, 0.1 * mm / halfWidth},
        {-halfLength + 1.0 * mm, {}, 1.0},
        {halfLength, {}, 1.0}};
    bgoCoreSolid = new G4ExtrudedSolid("BGO_Tapered", outline, sections);
  } else {
    bgoCoreSolid = new G4Box("BGO_box", halfWidth, halfWidth, halfLength);
  }

  // 带Teflon包裹的BGO条
  G4double totalCrossSection = bgoCrossSection + 2 * siliconeThickness;
  G4Box *bgoWithTeflonSolid = new G4Box("BGO_WithTeflon", totalCrossSection / 2,
                                        totalCrossSection / 2, bgoLength / 2);

  // 创建逻辑体积
  bgoLV = new G4LogicalVolume(bgoCoreSolid, BGO, "BGO");
  siliconeLV =
      new G4LogicalVolume(bgoWithTeflonSolid, silicone, "Teflon_Wrapper");

  // 在Teflon中放置BGO
  G4VPhysicalVolume *bgoInTeflon =
      new G4PVPlacement(0, G4ThreeVector(), bgoLV, "BGO", siliconeLV, false, 0);

  // 计算每个面的BGO条数量
  G4int nBarsPerSide = G4int(csiSize / totalCrossSection);
  G4double startPos = -csiSize / 2 + totalCrossSection / 2;

  // 在五个面放置BGO阵列
  G4RotationMatrix *rot;
  G4ThreeVector pos;
  G4int copyNo = 0;
  // G4PVPlacement takes a passive rotation. Point the local -Z tips inward.
  const auto faceRotation = (bgoTapered ? -90.0 : 90.0) * deg;

  // +X面
  rot = new G4RotationMatrix();
  rot->rotateY(faceRotation);
  for (G4int i = 0; i < nBarsPerSide; i++) {
    for (G4int j = 0; j < nBarsPerSide; j++) {
      pos.setX(csiSize / 2 + bgoLength / 2);
      pos.setY(startPos + i * totalCrossSection);
      pos.setZ(startPos + j * totalCrossSection);
      G4VPhysicalVolume *physVol = new G4PVPlacement(
          rot, pos, siliconeLV, "BGO_Array", worldLV, false, copyNo++);
      bgoPhysVolumes.push_back(physVol);
    }
  }

  // -X面
  rot = new G4RotationMatrix();
  rot->rotateY(-faceRotation);
  for (G4int i = 0; i < nBarsPerSide; i++) {
    for (G4int j = 0; j < nBarsPerSide; j++) {
      pos.setX(-csiSize / 2 - bgoLength / 2);
      pos.setY(startPos + i * totalCrossSection);
      pos.setZ(startPos + j * totalCrossSection);
      G4VPhysicalVolume *physVol = new G4PVPlacement(
          rot, pos, siliconeLV, "BGO_Array", worldLV, false, copyNo++);
      bgoPhysVolumes.push_back(physVol);
    }
  }

  // +Y面
  rot = new G4RotationMatrix();
  rot->rotateX(-faceRotation);
  for (G4int i = 0; i < nBarsPerSide; i++) {
    for (G4int j = 0; j < nBarsPerSide; j++) {
      pos.setY(csiSize / 2 + bgoLength / 2);
      pos.setX(startPos + i * totalCrossSection);
      pos.setZ(startPos + j * totalCrossSection);
      G4VPhysicalVolume *physVol = new G4PVPlacement(
          rot, pos, siliconeLV, "BGO_Array", worldLV, false, copyNo++);
      bgoPhysVolumes.push_back(physVol);
    }
  }

  // -Y面
  rot = new G4RotationMatrix();
  rot->rotateX(faceRotation);
  for (G4int i = 0; i < nBarsPerSide; i++) {
    for (G4int j = 0; j < nBarsPerSide; j++) {
      pos.setY(-csiSize / 2 - bgoLength / 2);
      pos.setX(startPos + i * totalCrossSection);
      pos.setZ(startPos + j * totalCrossSection);
      G4VPhysicalVolume *physVol = new G4PVPlacement(
          rot, pos, siliconeLV, "BGO_Array", worldLV, false, copyNo++);
      bgoPhysVolumes.push_back(physVol);
    }
  }

  // +Z面
  for (G4int i = 0; i < nBarsPerSide; i++) {
    for (G4int j = 0; j < nBarsPerSide; j++) {
      pos.setZ(csiSize / 2 + bgoLength / 2);
      pos.setX(startPos + i * totalCrossSection);
      pos.setY(startPos + j * totalCrossSection);
      G4VPhysicalVolume *physVol = new G4PVPlacement(
          0, pos, siliconeLV, "BGO_Array", worldLV, false, copyNo++);
      bgoPhysVolumes.push_back(physVol);
    }
  }
}

void DetectorConstruction::ConstructSiPM() {

  G4Box *sipmSolid =
      new G4Box("SiPM", sipmSizeXY / 2, sipmSizeXY / 2, sipmThickness / 2);
  sipmLV = new G4LogicalVolume(sipmSolid, Si, "SiPM");

  G4double sipmOffset = csiSize / 2 + bgoLength + sipmThickness / 2;

  G4RotationMatrix *rot;

  // +X面
  rot = new G4RotationMatrix();
  rot->rotateY(90 * deg); // 使SiPM面向-X方向
  sipmPhysVolumes.push_back(
      new G4PVPlacement(rot, G4ThreeVector(sipmOffset, 0, 0), sipmLV, "SiPM+X",
                        worldLV, false, 0));

  // -X面
  rot = new G4RotationMatrix();
  rot->rotateY(-90 * deg); // 使SiPM面向+X方向
  sipmPhysVolumes.push_back(
      new G4PVPlacement(rot, G4ThreeVector(-sipmOffset, 0, 0), sipmLV, "SiPM-X",
                        worldLV, false, 1));

  // +Y面
  rot = new G4RotationMatrix();
  rot->rotateX(-90 * deg); // 使SiPM面向-Y方向
  sipmPhysVolumes.push_back(
      new G4PVPlacement(rot, G4ThreeVector(0, sipmOffset, 0), sipmLV, "SiPM+Y",
                        worldLV, false, 2));

  // -Y面
  rot = new G4RotationMatrix();
  rot->rotateX(90 * deg); // 使SiPM面向+Y方向
  sipmPhysVolumes.push_back(
      new G4PVPlacement(rot, G4ThreeVector(0, -sipmOffset, 0), sipmLV, "SiPM-Y",
                        worldLV, false, 3));

  sipmPhysVolumes.push_back(new G4PVPlacement(
      0, G4ThreeVector(0, 0, sipmOffset), sipmLV, "SiPM+Z", worldLV, false, 4));
  sipmPhysVolumes.push_back(
      new G4PVPlacement(0, G4ThreeVector(0, 0, -sipmOffset + bgoLength), sipmLV,
                        "SiPM-Z", worldLV, false, 5));
}

void DetectorConstruction::SetupSurfaces() {
  //        // Teflon-air表面（高反射）
  siliconeSurface = new G4OpticalSurface("TeflonSurface");
  siliconeSurface->SetType(dielectric_metal);
  siliconeSurface->SetFinish(polished);
  siliconeSurface->SetModel(unified);

  G4MaterialPropertiesTable *siliconeSurfaceMPT =
      new G4MaterialPropertiesTable();
  G4double photonEnergy[2] = {1.0 * eV, 6.0 * eV};
  G4double reflectivity[2] = {0.95, 0.95};

  siliconeSurfaceMPT->AddProperty("REFLECTIVITY", photonEnergy, reflectivity,
                                  2);
  siliconeSurface->SetMaterialPropertiesTable(siliconeSurfaceMPT);

  // 为所有Teflon包裹体应用表面属性
  new G4LogicalSkinSurface("TeflonSurface", siliconeLV, siliconeSurface);
  //
  //        // SiPM表面（探测表面）
  sipmSurface = new G4OpticalSurface("SiPMSurface");
  sipmSurface->SetType(dielectric_dielectric);
  sipmSurface->SetFinish(polished);
  sipmSurface->SetModel(glisur);

  G4MaterialPropertiesTable *sipmSurfaceMPT = new G4MaterialPropertiesTable();
  G4double pde_e[8] = {1.38, 1.55, 1.77, 2.06, 2.48, 2.75, 3.1, 4.13};
  // G4double efficiency[8] = {0.04, 0.09, 0.16, 0.3, 0.47, 0.52, 0.47, 0.15};
  G4double efficiency[8] = {1, 1, 1, 1, 1, 1, 1, 1};
  G4double REF[] = {0, 0, 0, 0, 0, 0, 0, 0};
  sipmSurfaceMPT->AddProperty("EFFICIENCY", pde_e, efficiency, 8);
  sipmSurfaceMPT->AddProperty("REFLECTIVITY", pde_e, REF, 8);
  sipmSurface->SetMaterialPropertiesTable(sipmSurfaceMPT);

  // 为SiPM应用表面属性
  new G4LogicalSkinSurface("SiPMSurface", sipmLV, sipmSurface);
}
