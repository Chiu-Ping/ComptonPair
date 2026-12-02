# ComptonPair

ComptonPair is a Geant4 project derived from `SimuCodes`. It generates datasets for configurable point and line sources, including Compton coincidences and pair-production truth. It includes ROOT output and detector and SiPM options from G4Simulation. The executable is named `CompatonPair`.

The [study setups](docs/studies.md) list the detector geometry, event selection, source coordinates, beam energies, and generated event counts for the batch presets and dataset campaigns.

## Quick start

The default batch study generates **10,000 primary 1 MeV gammas per seed pair** using the original SimuCodes diagonal line source. Build the executable using the instructions below, then run ten independent jobs with indices 0–9 from `run/`.

```bash
./run_line_source.sh 0 9
```

`./run_line_source.sh` runs job 0. The first and last indices are inclusive. Each index `i` uses the archived seed pair `1000003 + 10000*i` and `2000003 + 20000*i`. Job 0 uses `1000003 2000003`, and job 1 uses `1010003 2020003`. A third argument overrides the number of primaries per job. For a short check, run `DATASET_NAME=LineSourcePilot ./run_line_source.sh 0 1 100`.

The launcher uses `build/CompatonPair` and runs the jobs sequentially. Each job keeps its simulation output and the settings used to produce it together.

```text
run/data/compton_line_source/job_0000/
  CompatonPair_run0.root
  run.mac
  run.log
  job_info.txt
```

To repeat a seed pair in a fresh directory, set `DATASET_NAME` to a new name. Set `DATA_BASE` to store the job directories on a different volume. Set `CAMPAIGN_DIR` if you need to send the macro, log, and seed metadata to a separate location.

For one standalone batch run using the installed executable, run this from the same folder.

```bash
CompatonPair compton.mac
```

This writes to `data/compton_line_source/` and accepts an optional positive seed as the second argument. The launcher is the multi-seed entry point with separate job directories and both seeds recorded. The original one-event check is available as `CompatonPair batch/gamma_600kev_single_event.mac`.

### Build and install from `run/`

Building requires CMake, a C++17 compiler, and Geant4 with its physics datasets. Run `./build_simulation.sh` from `run/` to build for the multi-seed launcher. To also use the bare `CompatonPair` command, build and install with a prefix that has its `bin/` on your `PATH`. The example uses `/opt/homebrew`.

```bash
./build_simulation.sh -DCMAKE_INSTALL_PREFIX=/opt/homebrew
cmake --install ../build --component Runtime
```

After a rebuild, rerun the install command to refresh the executable on your `PATH`. The build launcher uses CMake and finds Geant4 on the external SSD when mounted. For a different Geant4 installation, pass `-DGeant4_DIR=/path/to/lib/cmake/Geant4` to the launcher. Geant4 dataset environment variables can override the detected paths.

## Pair-production study

From `run/`, run the separate 8 MeV gamma preset. It generates 1,000 primaries from an axial point source and writes ROOT output under `data/pair_production/`.

```bash
CompatonPair pair_production.mac
```

The line-source macros select `/output/studyMode compton`. The 8 MeV pair-production macro selects `/output/studyMode pair`. The study mode controls which events qualify and whether the selected truth goes into `ComptonTruth` or `PairTruth`. Both use Geant4's standard electromagnetic transport. A 1 MeV gamma is below the 1.022 MeV threshold for gamma conversion into an electron–positron pair. At 8 MeV, a gamma can also scatter by the Compton process during transport. [Geant4 electromagnetic models](https://geant4.web.cern.ch/documentation/dev/plg_html/PhysicsListGuide/electromagnetic/Opt0.html) · [Gamma conversion threshold](https://geant4.web.cern.ch/documentation/dev/plg_pdf/PhysicsListGuide.pdf#page=45)

## Qt visualization

From `run/`, launch the viewer with a Geant4 build that supports Qt and OpenGL.

```bash
G4UI_USE_QT=1 CompatonPair
```

The viewer opens on the detector with tapered BGO, a roughened CsI surface, and a 10 mm scale. Enter `/run/beamOn 1` in the Qt session field to draw one event.

With the installed executable, you can also open the detector macro directly. Use `CompatonPair --interactive /path/to/custom.mac` for a custom interactive macro.

```bash
G4UI_USE_QT=1 CompatonPair detector.mac
```

## Detector and ROOT settings

Study macros place the optional geometry commands just before `/run/initialize`. Uncomment either command in a fresh session. The default batch study uses rectangular BGO bars and the original CsI optical surface.

```text
/detector/bgoTapered true
/detector/csiRoughened true
```

ROOT is the default simulation output. For a single study, put output overrides after `/control/execute common/batch_output.mac` and before `/run/beamOn`. For seeded line-source jobs, edit [`line_source.mac.in`](macros/support/templates/line_source.mac.in). The shared [batch output macro](macros/support/common/batch_output.mac) lists the defaults and optional controls. To also save legacy `.txt` files or a combined truth `.csv`, uncomment either command in the study macro or template.

```text
/output/writeText true
/output/writeCsv true
```

Set `/output/writeRoot false` if you want only the legacy formats you enabled. Each run with ROOT enabled writes a file under `/output/path`, such as `CompatonPair_run0.root` or `CompatonPair_run1.root`. Reusing a directory adds a numeric suffix if a ROOT filename is taken. Give concurrent jobs separate output directories when saving legacy files.

In visualization macros, uncomment and edit an output setting to override the current value. The offscreen export macro accepts a fresh session or reuses the scene from an open viewer.

| Command after initialization | Default | Purpose |
| --- | --- | --- |
| `/output/writeRoot` | `true` | Save ROOT ntuples for the run |
| `/output/writeText` | `false` | Save legacy per-event optical photon, interaction, and lepton text files |
| `/output/writeCsv` | `false` | Save `truth_combined.csv` for Compton mode or `truth_pair_combined.csv` for pair mode when truth rows are available |
| `/output/fileName` | `CompatonPair.root` | Set the base name before the run-number suffix |
| `/output/sipmPDE` | `true` | Sample wavelength-dependent photon detection efficiency for ROOT hits |
| `/output/sipmPDECurve` | `builtin` | Use the generic curve or supply a device-specific CSV path |
| `/output/sipmTimeSmearing` | `true` | Apply 50 ps Gaussian timing smearing to ROOT hits and waveforms |
| `/output/sipmWaveforms` | `false` | Save sampled SiPM waveforms in ROOT |
| `/output/writeRawSiPMHits` | `false` | Save legacy-equivalent unfiltered photon records in the `RawSiPMHits` tree |

`EventSelectionDebug` records every simulated event and its selection result. `EventSummary`, `GammaInteractions`, `SiPMHits`, and the study-specific `ComptonTruth` or `PairTruth` tree record selected events. The interaction tree includes BGO bar IDs and global bar center coordinates. `SiPMHits` stores wavelength in nm, positions in mm, and times in ns. With smearing disabled, `SmearedHitTime` equals `HitTime`. Optional `SiPMWaveforms` stores one amplitude vector per hit SiPM, sampled every 50 ps over 10 µs. The readout samples use a separate random stream from the physics. The legacy text hit files record photons entering the SiPMs.

### SiPM model and wavelength-dependent PDE

The simulation uses six generic 50 × 50 × 2 mm silicon readout planes. The package records no manufacturer or part number for the current model. The [built-in curve](include/SiPMResponse.hh) inherited from G4Simulation has PDE values of 15%, 30%, 45%, 35%, and 20% in the 300–400, 400–450, 450–500, 500–550, and 550–700 nm bands, respectively, with zero response outside 300–700 nm. Each optical photon entering the readout is sampled once when building `SiPMHits`. `RawSiPMHits` and legacy text contain pre-PDE photon records.

For a device-specific study, use the measured curve or the datasheet curve for the chosen sensor at the operating overvoltage and temperature. As a benchmark, Hamamatsu specifies the S14160-6050HS at a typical peak PDE of 50% at 450 nm and 2.7 V overvoltage, with a 6 × 6 mm photosensitive area. The macro option applies the sensor's spectral response across the modeled silicon planes. A study of actual tiling, dead area, or optical coupling needs a corresponding geometry model. [Hamamatsu S14160-6050HS specifications](https://www.hamamatsu.com/us/en/product/optical-sensors/mppc/mppc_mppc-array/S14160-6050HS.html)

Set these commands after `/run/initialize` and before `/run/beamOn`. Use an absolute path for cluster jobs and quote paths that contain spaces.

```text
/output/sipmPDE true
/output/sipmPDECurve /absolute/path/to/sipm_pde.csv
```

The CSV contains at least two rows of `wavelength_nm,PDE_fraction`, with strictly increasing wavelengths and PDE values from 0 to 1. Prefix any header or comment with `#`. The simulator interpolates linearly between samples and uses zero outside the tabulated range. Use `/output/sipmPDECurve builtin` to restore the generic response. Keep the CSV and its source, sensor model, temperature, and overvoltage with the campaign macro for reproducibility.

## Train PGuidedTrans from ROOT

This workflow uses the companion `Preprocessing/` and `PGuidedTrans/` projects. From a workspace containing both projects and the `ComptonPair/` checkout, convert one or more original ROOT run files and pass the packed HDF5 file to the trainer.

```bash
python3 Preprocessing/root_to_pguidedtrans.py \
  ComptonPair/run/data/compton_line_source/job_*/CompatonPair_run0.root \
  -o datasets/compton_line_1mev.h5
python3 PGuidedTrans/training.py --dataset datasets/compton_line_1mev.h5 --out-dir training/compton
```

The converter requires NumPy, h5py, and uproot. Run the trainer in your PyTorch environment. The converter joins photon hits to `ComptonTruth` and writes the same 12 photon columns used by the trainer in one HDF5 group per matched event. It uses 2 mm pixels, 50 ps bins, a 1 ns prompt cut, and flight-time correction from the event source to its Compton vertex. Pass `--source-position 0 0 -1000` to use the nominal source from the merged line-source notebook.

The converter defaults to `--hits recorded`, using `SiPMHits` even when the same file also contains `RawSiPMHits`. For wavelength-dependent training, generate the input ROOT files with `/output/sipmPDE true`. The converter uses the recorded photon counts directly and applies pixel and time binning. `--time-column SmearedHitTime` also uses the simulator's timing smearing when enabled. To reproduce the historical flat 60% PDE, enable `/output/writeRawSiPMHits true` and convert with `--hits raw`. Explicit `--hits auto` retains the historical raw-first tree selection.

Pass each original ROOT file separately so restarted event IDs stay distinct. The current trainer uses Compton labels. For the existing Slurm submission path, export `PGT_DATASET` as the absolute training HDF5 path before submitting.

## Macros

Run the three everyday macros from `run/`.

| Macro | Purpose |
| --- | --- |
| [`compton.mac`](macros/compton.mac) | 10,000 primaries from the 1 MeV diagonal line source |
| [`pair_production.mac`](macros/pair_production.mac) | 1,000 primaries from the 8 MeV axial point source |
| [`detector.mac`](macros/detector.mac) | Interactive detector view with `G4UI_USE_QT=1` |

Edit `/run/beamOn` in the study macro to change the number of primaries. For a short Compton test or several seed pairs, use `./run_line_source.sh`.

`macros/support/` holds the [benchmark presets and study setups](docs/studies.md#batch-presets), shared settings, [offscreen export](macros/support/visualization/export_offscreen_views.mac), and job templates. The point-source campaigns share one template. Geant4 resolves existing macro names such as `batch/gamma_600kev_single_event.mac` and `visualization/detector_geometry.mac` through the package search path.

## Dataset campaigns

The [IHEP scripts](jobs/ihep) generate job macros, write campaign logs, and launch jobs through `hep_sub`. They can be invoked from any working directory. Use an absolute `/output/path` in macros submitted to the cluster.

| Task | Script |
| --- | --- |
| Submit one rendered macro | `jobs/ihep/submit_macro.sh PATH_TO_MACRO` |
| Submit a regular grid, shifted grid, radial scan, or shifted-source set | `jobs/ihep/submit_dataset_b_grid.sh`, `submit_dataset_c_shifted_grid.sh`, `submit_dataset_d_radial_scan.sh`, `submit_dataset_e_shifted_source.sh` |
| Submit the fixed-direction campaign | `jobs/ihep/submit_fixed_direction.sh` |
| Generate or submit the 3D source-position campaigns | `jobs/ihep/submit_source_scan_3d.sh {trainval\|test_interp\|test_extra\|all}` with optional `DRY_RUN=1` |
| Run a range of seed pairs locally | `run/run_line_source.sh FIRST_JOB LAST_JOB [EVENTS_PER_JOB]` |
| Launch or submit line-source jobs | `jobs/ihep/run_line_source_job.sh {local\|local-range\|batch\|submit\|submit-range} ...` |
| Run line-source job 0 under a pilot dataset name | `tools/run_line_source_test.sh [N_EVENTS]` |
| Merge legacy line-source truth CSVs and link event text files | `analysis/merge_line_source_jobs.sh FIRST_JOB LAST_JOB` with both legacy formats enabled in the simulation |

From `run/` on IHEP, `../jobs/ihep/run_line_source_job.sh submit-range 0 9` submits ten jobs with 10,000 events and 20 workers per job. Pass an event count and a worker count after the last index to override either default. Cluster modes use the IHEP dataset location unless `DATA_BASE` is set.

IHEP campaign macros, manifests, and logs default to `run/campaigns/`, and line-source job data use the cluster's `job_NNNN/HitsOneMeV/` layout. Set `CAMPAIGN_DIR` to put new bookkeeping elsewhere. Use `BASE` for grid and fixed-direction output, `PROJECT_BASE` for the 3D scan, and `DATA_BASE` for line-source output. `SIMUCODES_SITE_DIR` configures the cluster environment directory containing `setup.sh`. The merge tool accepts `DATASET_DIR` and `OUTPUT_TESTDIR` and reads both the local job layout and the cluster layout.

## Package layout

| Directory | Contents |
| --- | --- |
| `src/`, `include/` | Geant4 application and active detector model |
| `macros/` | Three everyday macros and a `support/` folder for benchmarks, templates, shared settings, and additional visualization macros |
| `build/` | CMake outputs and the `CompatonPair` executable |
| `run/` | Build and multi-seed launchers, datasets, and logs |
| `jobs/ihep/`, `tools/` | Cluster campaigns and local build and test commands |
| `analysis/` | Line-source dataset merge utility |
| `materials/` | Reference material properties and alternative detector implementations |
| `docs/` | Study setups and campaign reference |

## Comparison with G4Simulation

Both packages use Geant4's standard electromagnetic and optical physics, a 50 mm CsI cube, five faces of wrapped BGO bars, and SiPM readout. Both track Cherenkov and scintillation photons. They differ in source geometry, event selection, and the files consumed by downstream analysis.

| Area | CompatonPair | G4Simulation |
| --- | --- | --- |
| Geometry | Optional tapered BGO tips and a roughened CsI surface. The world extends from −120 to +120 cm along Z for distant sources | Optional tapered BGO tips in a 20 cm cubic world |
| Source | Macro-configurable point and aim coordinates or a sampled finite line aimed at a sampled entrance-plane point | Fixed source position and incidence direction in C++, with particle and energy settable in macros |
| Event selection | Compton coincidence mode requires one CsI Compton interaction and one BGO photoelectric interaction with no other gamma interactions. Pair mode records CsI conversion and lepton truth, with optional 511 keV diagnostics | Selected event summaries require one CsI Compton interaction and more deposited energy in CsI than in BGO |
| Optical hits | Wavelength-dependent SiPM response in ROOT and raw SiPM entry records in text | Wavelength-dependent SiPM response in ROOT |
| Data products | ROOT ntuples with study truth and optional per-event text and combined truth CSVs | ROOT ntuples for gamma interactions, SiPM hits, event summaries, and selection diagnostics |
| Typical use | Simulated datasets across source positions and directions with IHEP campaign tools | Detector-geometry studies, event analysis, energy calibration, and reconstruction notebooks |
