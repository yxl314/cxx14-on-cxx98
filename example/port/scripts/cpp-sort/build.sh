#!/usr/bin/env bash
# =============================================================================
# cpp-sort 1.17.3 —— C++14 消费方移植验证：配置 + 构建 + ctest
#
# 用法：
#   scripts/cpp-sort/build.sh              # 默认 g++(gcc 15.2), -std=c++14, -j8
#   CXX=clang++ JOBS=4 scripts/cpp-sort/build.sh
#   BUILD_DIR=build-clang scripts/cpp-sort/build.sh
#
# 关键点：
#   * 消费方仍用 -std=c++14 编译；本库（cxx14_on_cxx98）头文件以 **-isystem**
#     注入（第三方库，不产生宿主告警，cpp-sort 自身仍按项目 -Wall -Wextra ... 编译）。
#   * cpp-sort 的 tests/CMakeLists.txt 在 UNIX+GNU 下硬编码 `-fuse-ld=gold`，
#     本环境只装了 bfd ld。脚本在 logs/ld-shims/ 下生成 `ld.gold` -> bfd ld 的垫片
#     并前置到 PATH，不修改任何基线源码/CMake。
#   * Catch2 3.10 / RapidCheck 由 CMake FetchContent 自动下载（首次配置需要网络）。
#     若网络不稳（RapidCheck 会拉 GitHub 子模块 ext/googletest、ext/catch），可先
#     本地 clone 后复用：
#       CATCH2_SRC=/tmp/Catch2      scripts/cpp-sort/build.sh
#       RAPIDCHECK_SRC=/tmp/RapidCheck scripts/cpp-sort/build.sh
#     下载失败时脚本退出码非 0，直接重跑通常可恢复。
# 产物：
#   example/port/logs/cpp-sort-{configure,build,ctest}.log
# 退出码：0 = 配置+构建+ctest 全通过；非 0 = 失败（日志保留）。
# =============================================================================
set -u -o pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PORT_ROOT="$(cd "${SCRIPT_DIR}/../.." && pwd)"        # example/port
EXAMPLE_DIR="$(cd "${PORT_ROOT}/.." && pwd)"          # example
WT_ROOT="$(cd "${EXAMPLE_DIR}/.." && pwd)"            # cxx14-on-cxx98 worktree

SRC="${SRC:-${EXAMPLE_DIR}/cpp-sort}"
CXX14_INCLUDE="${CXX14_INCLUDE:-${WT_ROOT}/include}"
BUILD_DIR="${BUILD_DIR:-${SRC}/build}"
BUILD_TYPE="${BUILD_TYPE:-}"
JOBS="${JOBS:-8}"
CXX="${CXX:-g++}"
LOGS="${LOGS:-${PORT_ROOT}/logs}"

mkdir -p "${LOGS}"
CONFIG_LOG="${LOGS}/cpp-sort-configure.log"
BUILD_LOG="${LOGS}/cpp-sort-build.log"
CTEST_LOG="${LOGS}/cpp-sort-ctest.log"

echo "== cpp-sort port build =="
echo "   src     = ${SRC}"
echo "   include = ${CXX14_INCLUDE}  (as -isystem)"
echo "   build   = ${BUILD_DIR}  (${BUILD_TYPE:-<default>})"
echo "   compiler= ${CXX} ($(${CXX} --version | head -1))"
echo "   logs    = ${LOGS}"

# --- 链接器垫片：项目 tests/CMakeLists.txt 硬编码 -fuse-ld=gold/lld ----------
LD_SHIM_DIR="${LD_SHIM_DIR:-${LOGS}/ld-shims}"
mkdir -p "${LD_SHIM_DIR}"
LD_BFD="${LD_BFD:-$(command -v ld || command -v ld.bfd || true)}"
if [ -z "${LD_BFD}" ]; then
    echo "ERROR: 找不到系统 ld（bfd），无法创建 gold/lld 垫片" >&2
    exit 1
fi
for name in ld.gold ld.lld; do
    if ! command -v "${name}" >/dev/null 2>&1; then
        ln -sf "${LD_BFD}" "${LD_SHIM_DIR}/${name}"
    fi
done
export PATH="${LD_SHIM_DIR}:${PATH}"
echo "   ld-shim = ${LD_SHIM_DIR} (ld.gold/ld.lld -> ${LD_BFD})"

# --- 可选：复用本地已 clone 的依赖（网络不稳时） -----------------------------
EXTRA_CMAKE_ARGS=""
if [ -n "${CATCH2_SRC:-}" ] && [ -d "${CATCH2_SRC}" ]; then
    EXTRA_CMAKE_ARGS="${EXTRA_CMAKE_ARGS} -DFETCHCONTENT_SOURCE_DIR_CATCH2=${CATCH2_SRC}"
fi
if [ -n "${RAPIDCHECK_SRC:-}" ] && [ -d "${RAPIDCHECK_SRC}" ]; then
    EXTRA_CMAKE_ARGS="${EXTRA_CMAKE_ARGS} -DFETCHCONTENT_SOURCE_DIR_RAPIDCHECK=${RAPIDCHECK_SRC}"
fi

# --- 配置 -------------------------------------------------------------------
cmake -S "${SRC}" -B "${BUILD_DIR}" \
    -DCMAKE_CXX_COMPILER="${CXX}" \
    -DCMAKE_CXX_STANDARD=14 \
    -DCMAKE_CXX_STANDARD_REQUIRED=ON \
    -DCPPSORT_BUILD_TESTING=ON \
    -DCMAKE_CXX_FLAGS="-isystem ${CXX14_INCLUDE}" \
    ${EXTRA_CMAKE_ARGS} \
    2>&1 | tee "${CONFIG_LOG}"
if [ "${PIPESTATUS[0]}" -ne 0 ]; then
    echo "ERROR: cmake configure failed, see ${CONFIG_LOG}" >&2
    exit 1
fi

# --- 构建 -------------------------------------------------------------------
cmake --build "${BUILD_DIR}" -j"${JOBS}" 2>&1 | tee "${BUILD_LOG}"
BUILD_RC="${PIPESTATUS[0]}"
WARNINGS=$(grep -c 'warning:' "${BUILD_LOG}" || true)
ERRORS=$(grep -c 'error:' "${BUILD_LOG}" || true)
echo "   build rc=${BUILD_RC} warnings=${WARNINGS} errors=${ERRORS}"
if [ "${BUILD_RC}" -ne 0 ]; then
    echo "ERROR: build failed, see ${BUILD_LOG}" >&2
    exit "${BUILD_RC}"
fi

# --- 测试 -------------------------------------------------------------------
ctest --test-dir "${BUILD_DIR}" -j"${JOBS}" --output-on-failure 2>&1 | tee "${CTEST_LOG}"
CTEST_RC="${PIPESTATUS[0]}"
echo "   ctest rc=${CTEST_RC}"
tail -n 4 "${CTEST_LOG}"
exit "${CTEST_RC}"
