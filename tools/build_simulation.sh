#!/bin/bash

project_dir=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd) || exit 1

# Let CMake find the workstation installation on a fresh checkout.
geant4_prefix=/Volumes/ExtremeSSD/Software/geant4-install
if [[ -f "$geant4_prefix/lib/cmake/Geant4/Geant4Config.cmake" ]]; then
    export CMAKE_PREFIX_PATH="${CMAKE_PREFIX_PATH:+$CMAKE_PREFIX_PATH:}$geant4_prefix"
fi

cmake -S "$project_dir" -B "$project_dir/build" "$@" || exit 1
exec cmake --build "$project_dir/build"
