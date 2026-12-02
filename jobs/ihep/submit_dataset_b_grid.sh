#!/bin/bash

set -e

JOB_DIR=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
SIMU_DIR=$(cd -- "${JOB_DIR}/../.." && pwd)
BASE="${BASE:-/lustrefs/atlas/higgs/hgg/shenqp/compton/VariousDir}"
CAMPAIGN_DIR="${CAMPAIGN_DIR:-${SIMU_DIR}/run/campaigns/epd_calo2026}"
TEMPLATE="${SIMU_DIR}/macros/support/templates/point_source_scan.mac.in"
MACRO_DIR="${CAMPAIGN_DIR}/generated_macros_datasetB"
LOG_DIR="${CAMPAIGN_DIR}/logs_datasetB"

# name              x       y       z
directions=(
  "xm12p5_ym12p5_z0 -12.5 -12.5 0"
  "xm12p5_y12p5_z0  -12.5  12.5 0"
  "x12p5_ym12p5_z0   12.5 -12.5 0"
  "x12p5_y12p5_z0    12.5  12.5 0"
  "x12p5_y0_z0       12.5   0.0 0"
  "xm12p5_y0_z0     -12.5   0.0 0"
  "x0_ym12p5_z0       0.0 -12.5 0"
  "x0_y12p5_z0        0.0  12.5 0"
  "x0_y0_z0           0.0   0.0 0"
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

    echo "Running direction: $name"
    echo "  endpoint = ($x, $y, $z) mm"
    echo "  output   = $outdir"

    # submit the job to the cluster
    echo "Submitting job for direction: $name"
    hep_sub "$JOB_DIR/run_job.sh" -argu "$macro" -g atlas -mem 3000 -wt mid \
        -o "$logfile.out" -e "$logfile.err" -np 5
    # print a new line for better readability
    echo ""
done
