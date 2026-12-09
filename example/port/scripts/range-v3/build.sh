#!/usr/bin/env bash
# ===========================================================================
# build.sh —— range-v3 0.12.0（移植副本）构建 + ctest
#
# 用法：
#   bash example/port/scripts/range-v3/build.sh            # configure+build+test（默认）
#   bash example/port/scripts/range-v3/build.sh -c         # 仅 configure
#   bash example/port/scripts/range-v3/build.sh -b         # 仅 build
#   bash example/port/scripts/range-v3/build.sh -t         # 仅 ctest
#   bash example/port/scripts/range-v3/build.sh -a         # 全流程（等价默认）
#   bash example/port/scripts/range-v3/build.sh --clean    # 删掉构建目录后全流程
#   bash example/port/scripts/range-v3/build.sh -j 6       # 并行度
#
# 可选环境变量：
#   CXX14_INCLUDE   本库 include（默认主仓 include/）
#   RV3_SRC         移植副本（默认 worktree example/range-v3）
#   RV3_BUILD       构建目录（默认 /tmp/rv3-port-build）
#   RV3_CXX         编译器（默认 g++）
#   RV3_JOBS        并行度（默认 6，模板实例化重，避免 OOM）
# ===========================================================================
set -euo pipefail

SCRIPT_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
# shellcheck source=../lib-common.sh
source "${SCRIPT_DIR}/../lib-common.sh"

CXX14_INCLUDE="${CXX14_INCLUDE:-${MAIN_ROOT}/include}"
RV3_SRC="${RV3_SRC:-${WT_ROOT}/example/range-v3}"
RV3_BUILD="${RV3_BUILD:-/tmp/rv3-range-v3-build}"
RV3_CXX="${RV3_CXX:-g++}"
RV3_JOBS="${RV3_JOBS:-6}"
LOG_DIR="${PORT_DIR}/logs/range-v3"
mkdir -p "$LOG_DIR"

DO_CFG=1 DO_BUILD=1 DO_TEST=1 CLEAN=0
while (($#)); do
	case "$1" in
	-c) DO_CFG=1 DO_BUILD=0 DO_TEST=0 ;;
	-b) DO_CFG=0 DO_BUILD=1 DO_TEST=0 ;;
	-t) DO_CFG=0 DO_BUILD=0 DO_TEST=1 ;;
	-a) DO_CFG=1 DO_BUILD=1 DO_TEST=1 ;;
	--clean) CLEAN=1 ;;
	-j) RV3_JOBS=${2:?}; shift ;;
	-h | --help) sed -n '2,25p' "${BASH_SOURCE[0]}" | sed 's/^# \{0,1\}//'; exit 0 ;;
	*) die "未知选项: $1" ;;
	esac
	shift
done

require_dir "$RV3_SRC"
require_dir "$CXX14_INCLUDE"

log "== range-v3 port build"
log "   src     = $RV3_SRC"
log "   include = $CXX14_INCLUDE"
log "   build   = $RV3_BUILD"
log "   cxx     = $RV3_CXX ($($RV3_CXX --version | head -1))"
log "   jobs    = $RV3_JOBS"

if ((CLEAN)); then
	rm -rf "$RV3_BUILD"
	log "   --clean: $RV3_BUILD 已删除"
fi

STAMP=$(date '+%Y%m%d-%H%M%S')
CFG_LOG="$LOG_DIR/configure.log"
BUILD_LOG="$LOG_DIR/build.log"
CTEST_LOG="$LOG_DIR/ctest.log"
: >"$CFG_LOG"; : >"$BUILD_LOG"; : >"$CTEST_LOG"

if ((DO_CFG)); then
	log "[1/3] configure ..."
	CXX=$RV3_CXX cmake -S "$RV3_SRC" -B "$RV3_BUILD" \
		-DRANGE_V3_TESTS=ON -DRANGES_CXX_STD=14 \
		-DRANGES_ENABLE_WERROR=OFF -DRANGES_NATIVE=OFF \
		-DCMAKE_BUILD_TYPE=Release \
		-DCMAKE_CXX_FLAGS="-isystem ${CXX14_INCLUDE}" \
		>"$CFG_LOG" 2>&1 || {
		log "configure FAILED（见 $CFG_LOG）"
		tail -25 "$CFG_LOG"
		exit 1
	}
	log "      configure OK"
fi

if ((DO_BUILD)); then
	log "[2/3] build -j${RV3_JOBS} ..."
	if ! cmake --build "$RV3_BUILD" -j"$RV3_JOBS" >"$BUILD_LOG" 2>&1; then
		log "build FAILED（见 $BUILD_LOG）"
		grep -E 'error:' "$BUILD_LOG" | head -30
		exit 1
	fi
	WARN=$(grep -c 'warning:' "$BUILD_LOG" || true)
	ERR=$(grep -c 'error:' "$BUILD_LOG" || true)
	OBJS=$(find "$RV3_BUILD" -name '*.o' | wc -l)
	log "      build OK: objects=$OBJS warnings=$WARN errors=$ERR"
fi

if ((DO_TEST)); then
	log "[3/3] ctest -j8 ..."
	ctest --test-dir "$RV3_BUILD" -j8 --output-on-failure >"$CTEST_LOG" 2>&1 || true
	tail -4 "$CTEST_LOG" | sed 's/^/      /'
fi

log "== done（日志: $LOG_DIR/{configure,build,ctest}.log）"
