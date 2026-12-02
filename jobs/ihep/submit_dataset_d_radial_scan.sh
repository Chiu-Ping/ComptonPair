#!/bin/bash

set -e

JOB_DIR=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
SIMU_DIR=$(cd -- "${JOB_DIR}/../.." && pwd)
BASE="${BASE:-/lustrefs/atlas/higgs/hgg/shenqp/compton/DatasetD_RadialRingTest}"
CAMPAIGN_DIR="${CAMPAIGN_DIR:-${SIMU_DIR}/run/campaigns/epd_calo2026}"
TEMPLATE="${SIMU_DIR}/macros/support/templates/point_source_scan.mac.in"
MACRO_DIR="${CAMPAIGN_DIR}/generated_macros_datasetD"
LOG_DIR="${CAMPAIGN_DIR}/logs_datasetD"

# Dataset D: radial-ring independent test set
#
# Model was trained using Dataset A: random continuous directions.
# Therefore Dataset D should be structured, not random.
#
# This dataset tests performance as a function of incident angle:
#
#   source = (0, 0, -1000) mm from the current primary generator
#   endpoint = (x, y, 0) mm
#   theta = atan(sqrt(x^2 + y^2) / 1000)
#
# Rings:
#   r = 0, 6.25, 12.5, 18.75, 25.0 mm
#
# The maximum ring r = 25 mm corresponds to the boundary of
# the inscribed circle of the 50 x 50 mm incident face.

# name                    x        y        z
directions=(
  # ==========================================================
  # Center point
  # theta = 0 degrees
  # ==========================================================
  "x0_y0_z0                0.00     0.00   0"

  # ==========================================================
  # Ring 1: r = 6.25 mm
  # ==========================================================
  "r6p25_phi0_z0           6.25     0.00   0"
  "r6p25_phi45_z0          4.42     4.42   0"
  "r6p25_phi90_z0          0.00     6.25   0"
  "r6p25_phi135_z0        -4.42     4.42   0"
  "r6p25_phi180_z0        -6.25     0.00   0"
  "r6p25_phi225_z0        -4.42    -4.42   0"
  "r6p25_phi270_z0         0.00    -6.25   0"
  "r6p25_phi315_z0         4.42    -4.42   0"

  # ==========================================================
  # Ring 2: r = 12.5 mm
  # ==========================================================
  "r12p5_phi0_z0          12.50     0.00   0"
  "r12p5_phi45_z0          8.84     8.84   0"
  "r12p5_phi90_z0          0.00    12.50   0"
  "r12p5_phi135_z0        -8.84     8.84   0"
  "r12p5_phi180_z0       -12.50     0.00   0"
  "r12p5_phi225_z0        -8.84    -8.84   0"
  "r12p5_phi270_z0         0.00   -12.50   0"
  "r12p5_phi315_z0         8.84    -8.84   0"

  # ==========================================================
  # Ring 3: r = 18.75 mm
  # ==========================================================
  "r18p75_phi0_z0         18.75     0.00   0"
  "r18p75_phi45_z0        13.26    13.26   0"
  "r18p75_phi90_z0         0.00    18.75   0"
  "r18p75_phi135_z0      -13.26    13.26   0"
  "r18p75_phi180_z0      -18.75     0.00   0"
  "r18p75_phi225_z0      -13.26   -13.26   0"
  "r18p75_phi270_z0        0.00   -18.75   0"
  "r18p75_phi315_z0       13.26   -13.26   0"

  # ==========================================================
  # Ring 4: r = 25.0 mm
  # Boundary of the inscribed circle of the 50 x 50 mm face.
  # ==========================================================
  "r25_phi0_z0            25.00     0.00   0"
  "r25_phi45_z0           17.68    17.68   0"
  "r25_phi90_z0            0.00    25.00   0"
  "r25_phi135_z0         -17.68    17.68   0"
  "r25_phi180_z0         -25.00     0.00   0"
  "r25_phi225_z0         -17.68   -17.68   0"
  "r25_phi270_z0           0.00   -25.00   0"
  "r25_phi315_z0          17.68   -17.68   0"
)

mkdir -p "$MACRO_DIR" "$LOG_DIR"

for item in "${directions[@]}"; do
    read -r name x y z <<< "$item"
    echo $name $x $y $z

    outdir="${BASE}/${name}"
    macro="${MACRO_DIR}/run_${name}.mac"
    logfile="${LOG_DIR}/${name}"

    mkdir -p "$outdir"

    sed \
      -e "s|OUTPUT_PATH_PLACEHOLDER|${outdir}|g" \
      -e "s|SOURCE_X|0|g" \
      -e "s|SOURCE_Y|0|g" \
      -e "s|SOURCE_Z|-1000|g" \
      -e "s|ENDPOINT_X|${x}|g" \
      -e "s|ENDPOINT_Y|${y}|g" \
      -e "s|ENDPOINT_Z|${z}|g" \
      "$TEMPLATE" > "$macro"

    echo "Running Dataset D direction: $name"
    echo "  endpoint = ($x, $y, $z) mm"
    echo "  output   = $outdir"
    echo "  macro    = $macro"

    hep_sub "$JOB_DIR/run_job.sh" -argu "$macro" -g atlas -mem 8000 -wt mid \
        -o "$logfile.out" -e "$logfile.err" -np 5

    echo ""
done
