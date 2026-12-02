#!/bin/bash

run_dir=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd) || exit 1
exec "$run_dir/../tools/build_simulation.sh" "$@"
