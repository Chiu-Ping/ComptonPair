#!/bin/bash

set -e

JOB_DIR=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
SIMU_DIR=$(cd -- "${JOB_DIR}/../.." && pwd)
BASE="${BASE:-/lustrefs/atlas/higgs/hgg/shenqp/compton/DatasetE_SourceShift_x5y5}"
CAMPAIGN_DIR="${CAMPAIGN_DIR:-${SIMU_DIR}/run/campaigns/epd_calo2026}"
TEMPLATE="${SIMU_DIR}/macros/support/templates/point_source_scan.mac.in"
MACRO_DIR="${CAMPAIGN_DIR}/generated_macros_datasetE"
LOG_DIR="${CAMPAIGN_DIR}/logs_datasetE"

# Shifted source point
SOURCE_X=5.0
SOURCE_Y=5.0
SOURCE_Z=-28.0

# Compact Dataset E:
# source = (5, 5, -28) mm
# 8 non-B shifted-grid endpoints
#
# These endpoints avoid Dataset B special points:
# x,y = -12.5, 0, 12.5

# name                            endpoint_x endpoint_y endpoint_z
directions=(
  "xm18p75_ym18p75_z0_srcx5y5    -18.75    -18.75      0"
  "xm6p25_ym18p75_z0_srcx5y5      -6.25    -18.75      0"
  "x6p25_ym18p75_z0_srcx5y5        6.25    -18.75      0"
  "x18p75_ym6p25_z0_srcx5y5       18.75     -6.25      0"

  "x18p75_y18p75_z0_srcx5y5       18.75     18.75      0"
  "x6p25_y18p75_z0_srcx5y5         6.25     18.75      0"
  "xm6p25_y18p75_z0_srcx5y5       -6.25     18.75      0"
  "xm18p75_y6p25_z0_srcx5y5      -18.75      6.25      0"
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
      -e "s|SOURCE_X|${SOURCE_X}|g" \
      -e "s|SOURCE_Y|${SOURCE_Y}|g" \
      -e "s|SOURCE_Z|${SOURCE_Z}|g" \
      -e "s|ENDPOINT_X|${x}|g" \
      -e "s|ENDPOINT_Y|${y}|g" \
      -e "s|ENDPOINT_Z|${z}|g" \
      "$TEMPLATE" > "$macro"

    echo "Running Dataset E compact shifted-source direction: $name"
    echo "  source   = (${SOURCE_X}, ${SOURCE_Y}, ${SOURCE_Z}) mm"
    echo "  endpoint = ($x, $y, $z) mm"
    echo "  output   = $outdir"
    echo "  macro    = $macro"

    hep_sub "$JOB_DIR/run_job.sh" -argu "$macro" -g atlas -mem 3000 -wt mid \
        -o "$logfile.out" -e "$logfile.err" -np 5

    echo ""
done
