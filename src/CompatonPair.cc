#include "ActionInitialization.hh"
#include "DetectorConstruction.hh"
#include "Geant4DatasetFallbacks.hh"
#include "G4SteppingVerbose.hh"
#include "G4UIExecutive.hh"
#include "G4UImanager.hh"
#include "G4VisExecutive.hh"
#include "PhysicsList.hh"
#include "Randomize.hh"

#ifdef G4MULTITHREADED
#include "G4MTRunManager.hh"
#else
#include "G4RunManager.hh"
#endif

#include <cstdlib>
#include <filesystem>
#include <stdexcept>
#include <string_view>

int main(int argc, char** argv) {
  int nextArg = 1;
  const G4String firstArg = argc > 1 ? argv[1] : "";
  const bool taperedView = firstArg == "--tapered";
  const bool explicitUi = firstArg == "--interactive";
  if (taperedView || explicitUi) {
    ++nextArg;
  }
  const char* macro = !taperedView && nextArg < argc ? argv[nextArg++] : nullptr;

  long seed = 56789121;
  try {
    if (macro && nextArg < argc) {
      const G4String value(argv[nextArg++]);
      std::size_t end = 0;
      seed = std::stol(value, &end);
      if (end != value.size() || seed <= 0) {
        throw std::invalid_argument("seed");
      }
    }
    if (nextArg != argc) {
      throw std::invalid_argument("arguments");
    }
  } catch (const std::logic_error&) {
    G4cerr << "Usage: CompatonPair [[--interactive] MACRO [POSITIVE_SEED] | --tapered]"
           << G4endl;
    return EXIT_FAILURE;
  }
  ConfigureGeant4DatasetFallbacks();
  G4Random::setTheSeed(seed);
  bool interactive = !macro || explicitUi;
  if (macro && std::getenv("G4UI_USE_QT")) {
    const auto name = std::filesystem::path(macro).filename();
    interactive = interactive || name == "detector.mac" || name == "detector_geometry.mac" ||
                  name == "initialize_viewer.mac";
  }
  G4UIExecutive* ui = nullptr;
  if (interactive) {
    ui = new G4UIExecutive(1, argv);
  }

  G4SteppingVerbose::UseBestUnit(3);

#ifdef G4MULTITHREADED
  auto* runManager = new G4MTRunManager;
  const G4int nThreads = 2;
  runManager->SetNumberOfThreads(nThreads);
  G4cout << "Using " << nThreads << " Geant4 worker thread(s)." << G4endl;
#else
  auto* runManager = new G4RunManager;
  G4cout << "Using serial Geant4 run manager." << G4endl;
#endif

  runManager->SetUserInitialization(new DetectorConstruction());
  runManager->SetUserInitialization(new PhysicsList());
  runManager->SetUserInitialization(new ActionInitialization());

  auto* visManager = new G4VisExecutive;
  visManager->Initialize();

  auto* uiManager = G4UImanager::GetUIpointer();
  uiManager->SetMacroSearchPath(COMPATON_PAIR_MACRO_PATH);
  uiManager->ParseMacroSearchPath();

  G4int macroStatus = taperedView ? uiManager->ApplyCommand("/detector/bgoTapered true") : 0;
  if (macroStatus == 0) {
    G4String startup = macro ? macro : "visualization/initialize_viewer.mac";
    std::error_code pathError;
    if (macro && !std::filesystem::exists(macro, pathError) && !pathError) {
      const auto path = std::filesystem::path(macro).lexically_normal().generic_string();
      for (const std::string_view prefix : {"../macros/", "macros/"}) {
        if (path.compare(0, prefix.size(), prefix) == 0) {
          startup = path.substr(prefix.size());
          break;
        }
      }
    }
    macroStatus = uiManager->ApplyCommand(G4String("/control/execute ") + startup);
  }
  if (ui && macroStatus == 0) {
    ui->SessionStart();
  }
  delete ui;

  delete visManager;
  delete runManager;
  return macroStatus == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
