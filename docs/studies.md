# Study setups

All coordinates are in the detector's Geant4 frame and in millimetres. The event counts below are generated primaries. The selected yield depends on the interactions in each event.

## Common detector and event selection

- A 50 mm CsI cube is centred at the origin. Five faces carry 25 × 25 arrays of wrapped BGO bars. The BGO cores are 1.8 × 1.8 × 5 mm on a 2 mm pitch. The −Z face has no BGO array. Six generic silicon readout planes cover the six faces. Rectangular BGO and the original CsI optical surface are the defaults. The macros can enable a 1 mm taper on the CsI-facing tip and a roughened CsI surface. [Detector construction](../src/DetectorConstruction.cc)
- The active physics list registers standard electromagnetic and optical physics. The simulation records Cherenkov and scintillation photons. With ROOT output enabled, `SiPMHits` samples wavelength-dependent PDE by default. Use a measured or datasheet curve for a device-specific response study. [SiPM settings](../README.md#sipm-model-and-wavelength-dependent-pde)
- **Compton mode** requires exactly one CsI Compton interaction and one BGO photoelectric interaction, with no other counted gamma interactions inside or outside those crystals. Accepted events provide Compton truth for PGuidedTrans. [Event selection](../src/EventAction.cc)
- **Pair mode** requires exactly one gamma conversion in CsI and truth for both the electron and positron. Annihilation and BGO interactions of gamma tracks in the 0.45–0.57 MeV window are diagnostics. The ROOT output stores the pair truth for accepted events. [Event selection](../src/EventAction.cc)

## Default 1 MeV gamma line-source study

This setup reproduces the SimuCodes diagonal line source. Each 1 MeV gamma starts at a uniformly sampled point between `(−10, −10, −1005)` and `(10, 10, −1000)`. Its direction is set by an independently sampled aim point on the entrance plane at `z = −25.1`, with `x, y` uniform over `[−25, 25]`. The standalone batch preset and the seeded campaign both use these settings. [Shared source macro](../macros/support/common/gamma_1mev_diagonal_line_source.mac)

The default is 10,000 generated primaries per job. Job index `i` uses the archived seed pair `1000003 + 10000*i` and `2000003 + 20000*i`. From `run/`, `./run_line_source.sh 0 9` runs ten seeded jobs. Each local job keeps its ROOT file, rendered macro, log, and seed metadata together under `run/data/compton_line_source/job_NNNN/`. Selected Compton counts are available in `ComptonTruth`, and all 10,000 primaries appear in `EventSelectionDebug` when ROOT output is enabled. [Run commands and outputs](../README.md#quick-start)

## Batch presets

Point-source presets that use the **axial** setup aim from `(0, 0, −1000)` toward `(0, 0, −25)`. The **near-detector oblique** setup aims from `(0, 0, −28)` toward `(0.58, 0.41, −27.30)`. The aim point defines the incident direction from the source. [Generator defaults](../include/PrimaryGeneratorAction.hh)

| Preset | Primary | Source setup | Generated events |
| --- | --- | --- | --- |
| [Default line-source batch](../macros/compton.mac) | 1 MeV gamma | Diagonal line about 1 m from the detector | 10,000 |
| [600 keV single event](../macros/support/batch/gamma_600kev_single_event.mac) | 600 keV gamma | Axial | 1 |
| [600 keV oblique single event](../macros/support/batch/gamma_600kev_oblique_single_event.mac) | 600 keV gamma | Near-detector oblique | 1 |
| [1 MeV oblique sample](../macros/support/batch/gamma_1mev_100_events.mac) | 1 MeV gamma | Near-detector oblique | 100 |
| [Gamma and proton exposures](../macros/support/batch/gamma_6mev_proton_210mev.mac) | 6 MeV gamma and 210 MeV proton | Axial | 1,000 per particle |
| [Oblique gamma and proton exposures](../macros/support/batch/gamma_6mev_proton_210mev_10k.mac) | 6 MeV gamma and 210 MeV proton | Near-detector oblique | 10,000 per particle |
| [Pair production](../macros/pair_production.mac) | 8 MeV gamma | Axial, with `/output/studyMode pair` | 1,000 |

The gamma/proton presets run the two beams sequentially with separate output directories. They use the default Compton event selection. `EventSelectionDebug` covers all generated events when inspecting the proton exposure. The pair-production preset runs as its own simulation and writes its selected truth to `PairTruth`. For an explicit seed pair and custom output path, render the [pair-production template](../macros/support/templates/pair_production_point_source.mac.in). [Pair-production command](../README.md#pair-production-study)

## Compton dataset campaigns

These workflows use 1 MeV gammas. The shared [point-source scan template](../macros/support/templates/point_source_scan.mac.in) takes source and aim coordinates. The centred campaigns use the axial source at `(0, 0, −1000)`. The template runs 100,000 primaries per subjob.

| Campaign | Source | Aim points | Generated events with current defaults |
| --- | --- | --- | --- |
| [EPD CALO Dataset B](../jobs/ihep/submit_dataset_b_grid.sh) | `(0, 0, −1000)` | 9 points on a 3 × 3 grid at `z = 0`, with `x, y ∈ {−12.5, 0, 12.5}` | 5 × 100,000 per aim point |
| [EPD CALO Dataset C](../jobs/ihep/submit_dataset_c_shifted_grid.sh) | `(0, 0, −1000)` | 16 points at `z = 0`, with `x, y ∈ {−18.75, −6.25, 6.25, 18.75}` | 5 × 100,000 per aim point |
| [EPD CALO Dataset D](../jobs/ihep/submit_dataset_d_radial_scan.sh) | `(0, 0, −1000)` | 33 points at `z = 0`. Centre plus four rings at radii of 6.25, 12.5, 18.75, and 25 mm, with eight azimuths per ring | 5 × 100,000 per aim point |
| [EPD CALO Dataset E](../jobs/ihep/submit_dataset_e_shifted_source.sh) | `(5, 5, −28)` | 8 points from the shifted grid at `z = 0` | 5 × 100,000 per aim point |
| [HEP CONF fixed direction](../jobs/ihep/submit_fixed_direction.sh) | `(0, 0, −42)` | `(−5, −5, −25)` | 100,000 |
| [HEP CONF 3D source scan](../jobs/ihep/submit_source_scan_3d.sh) | 100 train/validation, 16 interpolation, and 8 extrapolation source positions | Same eight shifted-grid aim points at `z = 0` for all source positions by default. `ENDPOINT_MODE=16` uses the full grid | 5 × 100,000 per source/aim combination by default. `NP` sets the subjob count |
| [HEP CONF diagonal line source](../jobs/ihep/run_line_source_job.sh) | Uniformly sampled from `(−10, −10, −1005)` to `(10, 10, −1000)` | Independently uniform over `x, y ∈ [−25, 25]` at `z = −25.1` | 10,000 per seed pair by default, with configurable event counts |

The 3D train/validation grid uses `x, y ∈ {−10, −5, 0, 5, 10}` and `z ∈ {−40, −36, −32, −28}`. The split assigns 80 complete source positions to training and 20 to validation. The interpolation points are inside that volume with `x, y` drawn from `{−9, −3, 3, 9}` and `z ∈ {−34, −30}`. The extrapolation points lie at `z = −42` with transverse coordinates using magnitudes of 7 and 13 mm. The default eight aim points give 640 training, 160 validation, 128 interpolation, and 64 extrapolation configurations.

For a short line-source run, use the [local pilot workflow](../README.md#quick-start). The default ROOT files feed the [training workflow](../README.md#train-pguidedtrans-from-root). To use the [legacy line-source merge utility](../analysis/merge_line_source_jobs.sh), enable both `/output/writeText true` and `/output/writeCsv true` in the [line-source job template](../macros/support/templates/line_source.mac.in).

## Archived campaign configurations

- The historical EPD CALO runs include Datasets B–E. The archived Dataset B macros request 1,000,000 events per subjob. The current template requests 100,000. For archived macros with implicit source positions, recover the coordinates from the archived run's executable or recorded truth.
- The historical HEP CONF runs include both a normal-incidence fixed run from `(0, 0, −42)` toward `(0, 0, −25)` and the oblique fixed-direction run. They also include the 800 train/validation configurations for the 3D scan and line-source production jobs `0000`–`0100` with 100,000 events per job, plus smaller pilot macros. The archived macros predate the current ROOT PDE settings.
