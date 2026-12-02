#!/bin/bash

set -e

JOB_DIR=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
SIMU_DIR=$(cd -- "${JOB_DIR}/../.." && pwd)
BASE="${BASE:-/lustrefs/atlas/higgs/hgg/shenqp/compton/DatasetC_ShiftedGrid}"
CAMPAIGN_DIR="${CAMPAIGN_DIR:-${SIMU_DIR}/run/campaigns/epd_calo2026}"
TEMPLATE="${SIMU_DIR}/macros/support/templates/point_source_scan.mac.in"
MACRO_DIR="${CAMPAIGN_DIR}/generated_macros_datasetC"
LOG_DIR="${CAMPAIGN_DIR}/logs_datasetC"

# Dataset C: shifted-grid interpolation sample
# Keep only points inside inner circle: sqrt(x^2 + y^2) <= 25 mm
#
# Original shifted grid:
# x, y = -18.75, -6.25, 6.25, 18.75 mm
#
# Removed four outside-circle corners:
# (-18.75, -18.75), (-18.75, 18.75),
# ( 18.75, -18.75), ( 18.75, 18.75)

# Dataset C additional grey-x corner-region directions
#
# These four points are outside the inner circle r <= 25 mm,
# but still inside the full 50 x 50 mm endpoint face.
#
# r = sqrt(18.75^2 + 18.75^2) = 26.52 mm

# name                  x        y        z
directions=(
  "xm6p25_ym18p75_z0   -6.25   -18.75   0"
  "x6p25_ym18p75_z0     6.25   -18.75   0"

  "xm18p75_ym6p25_z0  -18.75    -6.25   0"
  "xm6p25_ym6p25_z0    -6.25    -6.25   0"
  "x6p25_ym6p25_z0      6.25    -6.25   0"
  "x18p75_ym6p25_z0    18.75    -6.25   0"

  "xm18p75_y6p25_z0   -18.75     6.25   0"
  "xm6p25_y6p25_z0     -6.25     6.25   0"
  "x6p25_y6p25_z0       6.25     6.25   0"
  "x18p75_y6p25_z0     18.75     6.25   0"

  "xm6p25_y18p75_z0    -6.25    18.75   0"
  "x6p25_y18p75_z0      6.25    18.75   0"
  
  "xm18p75_ym18p75_z0  -18.75   -18.75   0"
  "x18p75_ym18p75_z0    18.75   -18.75   0"
  "xm18p75_y18p75_z0   -18.75    18.75   0"
  "x18p75_y18p75_z0     18.75    18.75   0"
)

mkdir -p "$MACRO_DIR" "$LOG_DIR"

for item in "${directions[@]}"; do
    read -r name x y z <<< "$item"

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

    echo "Running Dataset C direction: $name"
    echo "  endpoint = ($x, $y, $z) mm"
    echo "  output   = $outdir"
    echo "  macro    = $macro"

    # Submit the job to the cluster
    echo "Submitting job for direction: $name"
    hep_sub "$JOB_DIR/run_job.sh" -argu "$macro" -g atlas -mem 3000 -wt mid \
        -o "$logfile.out" -e "$logfile.err" -np 5

    echo ""
done
