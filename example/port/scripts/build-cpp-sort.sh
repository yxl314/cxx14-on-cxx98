#!/usr/bin/env bash
# ===========================================================================
# build-cpp-sort.sh —— 移植副本 cpp-sort（C++14，Catch2 测试套件）构建 + ctest
#
# 按 example/port/README §3 的基线命令封装，并注入本库 include：
#   cmake -S <src> -B <build> -DCMAKE_CXX_STANDARD=14 -DCPPSORT_BUILD_TESTING=ON
#   cmake --build <build> -jN
#   ctest --test-dir <build> -jN --output-on-failure
#
# 统计口径：
#   warnings      —— 源文件路径落在 <src>/ 内的 `: warning:` 行数（被移植代码/本库头）
#   dep_warnings  —— Catch2 / RapidCheck（构建目录内）的告警，单独统计不计入
#   tests_passed/failed —— ctest 汇总
#
# 用法：
#   build-cpp-sort.sh [选项]
#   --src DIR        源码目录（默认 worktree example/cpp-sort，即移植副本）
#   --build DIR      构建目录（默认 $PORT_BUILD_ROOT/cpp-sort-<cc>-<cfg>-<bits>）
#   --cxx NAME       gcc15|gcc11|clang22 或直接给可执行名/路径（默认 gcc15）
#   --cfg NAME       Debug|Release（默认 Debug）
#   --bits 64|32     （默认 64）
#   --std STD        默认 c++14（仅校验/记录，项目 CMake 强制 cxx_std_14）
#   --jobs N         并行度（默认 $PORT_JOBS）
#   --include DIR    本库 include（默认 $CXX14_INCLUDE）
#   --deps-src DIR   复用已下载的 Catch2-src / RapidCheck-src（可选，加速多组合矩阵）
#   --log FILE       日志（默认 $PORT_LOGS_DIR/build-cpp-sort-<stamp>.log）
#   --result-file F  追加 RESULT|... 行（矩阵汇总用）
#   --no-test        只构建不跑 ctest
#   --strict         有 warning/失败即退出 1（默认有失败才 1）
#   --clean          先删构建目录
#   --git-mirror DIR  离线用本地 git 镜像替换 GitHub 依赖（Catch2/RapidCheck），
#                    通过 GIT_CONFIG_* 的 url.<base>.insteadOf 注入（无网络环境用）
#   --no-ld-shim     禁止自动 ld 垫片（默认：环境缺 gold/lld 时用 ld.bfd 垫片，
#                    因为 cpp-sort 测试硬编码 -fuse-ld=gold/lld）
#
# 退出码：0 PASS；1 构建/测试失败（或 --strict 下告警）；2 用法/环境错误
# 约束：源码目录只读（CMake 外部构建），不修改移植副本。
# ===========================================================================

SCRIPT_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
# shellcheck source=lib-common.sh
source "${SCRIPT_DIR}/lib-common.sh"

PROJECT="cpp-sort"
SRC=$(ported_dir "$PROJECT")
BUILD=""
CXX_NAME="gcc15"
CFG="Debug"
BITS=64
STD="c++14"
INCLUDE=$CXX14_INCLUDE
DEPS_SRC=""
LOG_FILE=""
RESULT_FILE=""
DO_TEST=1
STRICT=0
DO_CLEAN=0
NO_LD_SHIM=0
GIT_MIRROR=""

declare -A CXX_MAP=(
	[gcc15]=g++
	[gcc]=g++
	[g++]=g++
	[gcc11]=g++-11
	[g++-11]=g++-11
	[gcc14]=g++-14
	[clang22]=clang++
	[clang]=clang++
	[clang++]=clang++
	[clang++-22]=clang++-22
)

while (($#)); do
	case "$1" in
	--src) SRC=${2:?--src 需要参数}; shift 2 ;;
	--build) BUILD=${2:?}; shift 2 ;;
	--cxx) CXX_NAME=${2:?}; shift 2 ;;
	--cfg) CFG=${2:?}; shift 2 ;;
	--bits) BITS=${2:?}; shift 2 ;;
	--std) STD=${2:?}; shift 2 ;;
	--jobs) PORT_JOBS=${2:?}; shift 2 ;;
	--include) INCLUDE=${2:?}; shift 2 ;;
	--deps-src) DEPS_SRC=${2:?}; shift 2 ;;
	--log) LOG_FILE=${2:?}; shift 2 ;;
	--result-file) RESULT_FILE=${2:?}; shift 2 ;;
	--no-test) DO_TEST=0; shift ;;
	--strict) STRICT=1; shift ;;
	--clean) DO_CLEAN=1; shift ;;
	--no-ld-shim) NO_LD_SHIM=1; shift ;;
	--git-mirror) GIT_MIRROR=${2:?}; shift 2 ;;
	-h | --help) sed -n '2,40p' "${BASH_SOURCE[0]}" | sed 's/^# \{0,1\}//'; exit 0 ;;
	*) die "未知选项: $1" ;;
	esac
done

case "$CFG" in
Debug | Release | RelWithDebInfo | MinSizeRel) ;;
*) die "非法 --cfg '$CFG'（Debug|Release|RelWithDebInfo|MinSizeRel）" ;;
esac
case "$BITS" in
64 | 32) ;;
*) die "非法 --bits '$BITS'（64|32）" ;;
esac

CXX_PATH=${CXX_MAP[$CXX_NAME]:-$CXX_NAME}
command -v "$CXX_PATH" >/dev/null 2>&1 || die "编译器不可用: $CXX_PATH"
require_dir "$SRC"
require_file "$SRC/CMakeLists.txt"
require_dir "$INCLUDE"
command -v cmake >/dev/null 2>&1 || die "cmake 不可用"
command -v ctest >/dev/null 2>&1 || die "ctest 不可用"

[[ -n $BUILD ]] || BUILD="${PORT_BUILD_ROOT}/cpp-sort-${CXX_NAME}-${CFG}-${BITS}"
mkdir -p "$PORT_LOGS_DIR"
STAMP=$(date '+%Y%m%d-%H%M%S')
[[ -n $LOG_FILE ]] || LOG_FILE="${PORT_LOGS_DIR}/build-cpp-sort-${CXX_NAME}-${CFG}-${BITS}-${STAMP}.log"
mkdir -p "$(dirname "$LOG_FILE")"
exec > >(tee -a "$LOG_FILE") 2>&1

BITS_FLAG=""
if ((BITS == 32)); then BITS_FLAG="-m32"; fi
CXX_FLAGS="-I${INCLUDE} -Wall -Wextra ${BITS_FLAG}"
CXX_FLAGS=$(echo "$CXX_FLAGS" | sed 's/  */ /g; s/ $//')

log "== build-cpp-sort"
log "   src      = ${SRC}"
log "   build    = ${BUILD}"
log "   compiler = ${CXX_NAME} ($CXX_PATH)  $("$CXX_PATH" --version | head -1)"
log "   cfg      = ${CFG}  bits=${BITS}  std=${STD}  jobs=${PORT_JOBS}"
log "   include  = ${INCLUDE}"
log "   cmake    = $(cmake --version | head -1)"
log "   git      = $(git -C "$WT_ROOT" rev-parse --short HEAD 2>/dev/null || echo '?')"

start_ts=$(date +%s)
STATUS="PASS"
WARNINGS=0
DEP_WARNINGS=0
PASSED=0
FAILED=0

if ((DO_CLEAN == 1)) && [[ -d $BUILD ]]; then
	log "   清理构建目录: $BUILD"
	rm -rf "$BUILD"
fi
mkdir -p "$BUILD"

# 复用已下载依赖源码（可选）：符号链接到共享缓存，避免每个组合重新 git clone
if [[ -n $DEPS_SRC ]]; then
	for dep in Catch2 RapidCheck; do
		if [[ -d "${DEPS_SRC}/${dep}-src" ]]; then
			ln -sfn "${DEPS_SRC}/${dep}-src" "${BUILD}/${dep}-src"
			log "   复用依赖源码: ${BUILD}/${dep}-src -> ${DEPS_SRC}/${dep}-src"
		fi
	done
fi

# ------- 离线依赖：本地 git 镜像（可选） -------
# CMake 的 download_project() 会 git clone 固定的 GitHub 依赖；无网络时用
# GIT_CONFIG_* 的 url.<base>.insteadOf 把远端 URL 重写到本地裸仓库。
if [[ -n $GIT_MIRROR ]]; then
	[[ -d ${GIT_MIRROR}/Catch2.git ]] || die "git 镜像缺 Catch2.git: ${GIT_MIRROR}"
	[[ -d ${GIT_MIRROR}/RapidCheck.git ]] || die "git 镜像缺 RapidCheck.git: ${GIT_MIRROR}"
	# RapidCheck（2017 版）还带两个子模块：ext/catch、ext/googletest
	declare -a _keys=() _vals=()
	_mirror_add() {
		if [[ -d "${GIT_MIRROR}/$1.git" ]]; then
			_keys+=("url.file://${GIT_MIRROR}/$1.git.insteadOf")
			_vals+=("$2")
		fi
	}
	_mirror_add Catch2 "https://github.com/catchorg/Catch2"
	_mirror_add RapidCheck "https://github.com/emil-e/rapidcheck"
	_mirror_add catch "https://github.com/philsquared/Catch.git"
	_mirror_add googletest "https://github.com/google/googletest"
	export GIT_CONFIG_COUNT=${#_keys[@]}
	unset GIT_CONFIG_KEY_0 GIT_CONFIG_VALUE_0 GIT_CONFIG_KEY_1 GIT_CONFIG_VALUE_1
	for _i in "${!_keys[@]}"; do
		export "GIT_CONFIG_KEY_${_i}=${_keys[$_i]}"
		export "GIT_CONFIG_VALUE_${_i}=${_vals[$_i]}"
	done
	# git 默认禁止子模块走 file:// 传输（CVE 缓解）
	export GIT_ALLOW_PROTOCOL="${GIT_ALLOW_PROTOCOL:-file:https:ssh:git}"
	log "   [env] 依赖走本地 git 镜像: ${GIT_MIRROR}（${#_keys[@]} 条 url.insteadOf, file:// 已放行）"
fi

# ------- ld 垫片（环境限制处理） -------
# cpp-sort 的 tests/CMakeLists.txt 硬编码 LINK_FLAGS：GCC 用 -fuse-ld=gold，
# Clang 用 -fuse-ld=lld。若宿主没装 gold/lld，collect2 会报 "cannot find 'ld'"。
# 这里在 PATH 前放同名垫片转发到系统 ld.bfd（链接语义等价，仅链接器实现不同）。
LINKER_KIND=""
case "$CXX_PATH" in
*clang*) LINKER_KIND="lld" ;;
*) LINKER_KIND="gold" ;;
esac
if ((NO_LD_SHIM == 0)) && ! command -v "ld.${LINKER_KIND}" >/dev/null 2>&1; then
	REAL_LD=$(command -v ld || true)
	[[ -n $REAL_LD ]] || die "找不到系统 ld，无法生成 ld.${LINKER_KIND} 垫片"
	SHIM_DIR="${PORT_BUILD_ROOT}/ld-shims"
	mkdir -p "$SHIM_DIR"
	{
		echo '#!/bin/sh'
		echo "# 环境无 GNU ${LINKER_KIND}；垫片转发到系统 ld（$REAL_LD），链接语义等价"
		echo "exec ${REAL_LD} \"\$@\""
	} >"${SHIM_DIR}/ld.${LINKER_KIND}"
	chmod +x "${SHIM_DIR}/ld.${LINKER_KIND}"
	export PATH="${SHIM_DIR}:${PATH}"
	log "   [env] 缺 ld.${LINKER_KIND} → 垫片 ${SHIM_DIR}/ld.${LINKER_KIND} → ${REAL_LD}（项目硬编码 -fuse-ld=${LINKER_KIND}）"
fi

# ------- configure -------
CONF_LOG="${BUILD}/configure.log"
CXX_COMPILER_PATH=$(command -v "$CXX_PATH")
log "   配置中…"
if ! cmake -S "$SRC" -B "$BUILD" \
	-DCMAKE_CXX_STANDARD=14 \
	-DCMAKE_CXX_STANDARD_REQUIRED=ON \
	-DCPPSORT_BUILD_TESTING=ON \
	-DCPPSORT_BUILD_EXAMPLES=OFF \
	-DCMAKE_BUILD_TYPE="$CFG" \
	-DCMAKE_CXX_COMPILER="$CXX_COMPILER_PATH" \
	-DCMAKE_CXX_FLAGS="$CXX_FLAGS" \
	>"$CONF_LOG" 2>&1; then
	log "   [FAIL] configure（见 $(basename "$CONF_LOG")）"
	grep -E 'CMake Error|error:' "$CONF_LOG" | head -20 | sed 's/^/        /'
	STATUS="CONFIGURE_FAIL"
	elapsed=$(($(date +%s) - start_ts))
	log "RESULT|${PROJECT}|${CXX_NAME}|${CFG}|${BITS}|${STATUS}|0|0|0|0|${elapsed}"
	if [[ -n $RESULT_FILE ]]; then
		echo "RESULT|${PROJECT}|${CXX_NAME}|${CFG}|${BITS}|${STATUS}|0|0|0|0|${elapsed}" >>"$RESULT_FILE"
	fi
	exit 1
fi
grep -E 'Catch2 (found|not found)|rapidcheck|RapidCheck' "$CONF_LOG" | head -6 | sed 's/^/        /' || true

# ------- build -------
BUILD_LOG="${BUILD}/build.log"
log "   编译中（$(basename "$BUILD_LOG")）…"
build_rc=0
if ! cmake --build "$BUILD" -j"$PORT_JOBS" -- -k >"$BUILD_LOG" 2>&1; then
	build_rc=1
fi
WARNINGS=$(count_warnings "$BUILD_LOG" "$SRC/")
DEP_WARNINGS=$(count_warnings "$BUILD_LOG")
DEP_WARNINGS=$((DEP_WARNINGS - WARNINGS))
if ((DEP_WARNINGS < 0)); then DEP_WARNINGS=0; fi
ERRORS=$(count_errors "$BUILD_LOG")
log "   编译结果: rc=${build_rc} warnings=${WARNINGS} dep_warnings=${DEP_WARNINGS} errors=${ERRORS}"
if ((WARNINGS > 0)); then
	log "   —— 前 40 条告警（源文件路径含 $(basename "$SRC")）——"
	grep -E ': warning:' "$BUILD_LOG" | grep -F "$SRC/" | head -40 | sed 's/^/        /'
	log "   告警类别: $(grep -E ': warning:' "$BUILD_LOG" | grep -F "$SRC/" | grep -oE '\[-W[a-zA-Z0-9=_-]+\]' | sort | uniq -c | tr '\n' ';')" || true
fi
if ((build_rc != 0)); then
	STATUS="BUILD_FAIL"
	grep -E ': error:|Error [0-9]' "$BUILD_LOG" | head -30 | sed 's/^/        /'
	elapsed=$(($(date +%s) - start_ts))
	log "RESULT|${PROJECT}|${CXX_NAME}|${CFG}|${BITS}|${STATUS}|${WARNINGS}|${DEP_WARNINGS}|0|0|${elapsed}"
	if [[ -n $RESULT_FILE ]]; then
		echo "RESULT|${PROJECT}|${CXX_NAME}|${CFG}|${BITS}|${STATUS}|${WARNINGS}|${DEP_WARNINGS}|0|0|${elapsed}" >>"$RESULT_FILE"
	fi
	exit 1
fi

# ------- test -------
if ((DO_TEST == 1)); then
	TEST_LOG="${BUILD}/ctest.log"
	log "   运行 ctest…"
	test_rc=0
	if ! ctest --test-dir "$BUILD" -j"$PORT_JOBS" --output-on-failure >"$TEST_LOG" 2>&1; then
		test_rc=1
	fi
	summary=$(grep -E '[0-9]+% tests passed' "$TEST_LOG" | tail -1 | tr -d '\r') || true
	log "   ctest: rc=${test_rc} ${summary:-无汇总行}"
	if [[ -n $summary ]]; then
		FAILED=$(echo "$summary" | grep -oE '[0-9]+ tests failed' | grep -oE '^[0-9]+' || echo 0)
		total=$(echo "$summary" | grep -oE 'out of [0-9]+' | grep -oE '[0-9]+' || echo 0)
		PASSED=$((total - FAILED))
	fi
	if ((test_rc != 0)); then
		STATUS="TEST_FAIL"
		grep -E 'FAILED|Failed|failed' "$TEST_LOG" | head -30 | sed 's/^/        /'
	fi
fi

elapsed=$(($(date +%s) - start_ts))
if [[ $STATUS == PASS && $STRICT == 1 && $WARNINGS -gt 0 ]]; then
	STATUS="WARN_FAIL"
fi
log "RESULT|${PROJECT}|${CXX_NAME}|${CFG}|${BITS}|${STATUS}|${WARNINGS}|${DEP_WARNINGS}|${PASSED}|${FAILED}|${elapsed}"
if [[ -n $RESULT_FILE ]]; then
	echo "RESULT|${PROJECT}|${CXX_NAME}|${CFG}|${BITS}|${STATUS}|${WARNINGS}|${DEP_WARNINGS}|${PASSED}|${FAILED}|${elapsed}" >>"$RESULT_FILE"
fi
log "   日志: ${LOG_FILE}（构建 $(fmt_elapsed "$elapsed")，产物 ${BUILD}）"

[[ $STATUS == PASS ]] || exit 1
exit 0
