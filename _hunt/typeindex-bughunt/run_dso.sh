#!/usr/bin/env bash
set -uo pipefail
H=_hunt/typeindex-bughunt
cd "$(git rev-parse --show-toplevel)"
for mode in default hidden; do
  flag=""
  [ "$mode" = hidden ] && flag="-fvisibility=hidden"
  g++ -std=c++14 -O2 -g -fPIC -shared $flag -DTI_EXPORT_VIS -I include -I $H -DTI_TU=dso $H/tu_export.cpp -o $H/libtu_$mode.so 2>$H/logs/dso_build_$mode.err || { echo "BUILD_FAIL lib $mode"; head -3 $H/logs/dso_build_$mode.err; continue; }
  g++ -std=c++98 -O1 -g -I include -I $H $H/dso_main.cpp -L $H -ltu_$mode -Wl,-rpath,$PWD/$H -o $H/dso_main_$mode 2>$H/logs/dso_link_$mode.err || { echo "LINK_FAIL $mode"; head -3 $H/logs/dso_link_$mode.err; continue; }
  echo "--- DSO $mode ---"; $H/dso_main_$mode 2>&1 | tail -3
done
