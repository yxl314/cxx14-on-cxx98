#!/bin/bash
# 远端执行器（在 rsync 后的仓库根目录运行；由 remote_matrix.sh 通过 ssh 调用）
# usage: remote_run.sh <label> <cc> <cxx> <cxxflags> [extra cmake args...]
set -uo pipefail
LABEL="$1"; CC="$2"; CXX="$3"; FLAGS="$4"; shift 4 || true
J=$(nproc 2>/dev/null || sysctl -n hw.ncpu 2>/dev/null || echo 2)
rm -rf build-hunt
if ! cmake -S . -B build-hunt -DCMAKE_BUILD_TYPE=Release \
      -DCMAKE_C_COMPILER="$CC" -DCMAKE_CXX_COMPILER="$CXX" \
      -DCMAKE_CXX_FLAGS="$FLAGS" -DCXX14_ENABLE_INFRA_TESTS=ON "$@" > cfg.log 2>&1; then
  # CMake < 3.13 无 -S/-B：退回 2.8 风格 out-of-source 调用
  rm -rf build-hunt && mkdir -p build-hunt && ( cd build-hunt && cmake .. \
      -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER="$CC" -DCMAKE_CXX_COMPILER="$CXX" \
      -DCMAKE_CXX_FLAGS="$FLAGS" -DCXX14_ENABLE_INFRA_TESTS=ON "$@" > ../cfg.log 2>&1 ) \
    || { echo "RESULT $LABEL rc=2 cfg-FAIL"; tail -5 cfg.log; exit 2; }
fi
targets=$(cd build-hunt && cmake --build . --target help 2>/dev/null | sed -n 's/^\.\.\. \([^ ]*\).*/\1/p' | grep -i "${TARGET_PATTERN:-functional}" | tr '\n' ' ')
[ -n "$targets" ] || { echo "RESULT $LABEL rc=2 no-functional-targets"; exit 2; }
build_ok=0
# 旧 CMake（<3.12）不支持 `cmake --build -j`；且 <3.15 的 --target 只收一个目标。
# 直接驱动生成的 Unix Makefiles（configure 用默认生成器）。
if ( cd build-hunt && make -j"$J" $targets > ../build.log 2>&1 ); then
  build_ok=1
else
  # 旧平台（CMake 2.8 / make 3.81）目标列表解析不全或依赖其它模块失败时，
  # 用 -k 全量构建：其它模块失败不阻塞 functional 目标，ctest 只跑 functional。
  ( cd build-hunt && make -k -j"$J" > ../build.log 2>&1 ) || true
  if ( cd build-hunt && ls tests/*functional* >/dev/null 2>&1 ); then
    build_ok=1
  fi
fi
if [ "$build_ok" != 1 ]; then
  echo "RESULT $LABEL rc=3 build-FAIL"; tail -6 build.log; exit 3
fi
warns=$(grep -c 'warning:' build.log || true)
# 统一用「进入构建目录」写法：ctest 各版本（2.8~3.28）均可用；
# 新版 --test-dir 在旧 ctest 上会被误当未知参数且返回 0，故不使用。
( cd build-hunt && ctest -R "${TARGET_PATTERN:-functional}" -j"$J" --output-on-failure > ../ctest.log 2>&1 )
rc=$?
summary=$(grep -E 'tests passed|tests failed' ctest.log | tail -1)
echo "RESULT $LABEL rc=$rc warns=$warns $summary"
