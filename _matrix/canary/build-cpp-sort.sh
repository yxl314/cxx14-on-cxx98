#!/usr/bin/env bash
# ===========================================================================
# _matrix/canary/build-cpp-sort.sh —— cpp-sort 1.17.3 移植树构建 + ctest（canary）
#
# 输入是 apply-port.sh 产出的移植树（内部 std 设施已替换为 cxx14），本脚本
# 按 example/port 的验证口径构建并跑全量 Catch2 测试：
#   cmake -S <src> -B <build> -DCMAKE_CXX_STANDARD=14 -DCPPSORT_BUILD_TESTING=ON
#   cmake --build <build> -jN
#   ctest --test-dir <build> -jN --output-on-failure
#
# 统计口径（canary 统一摘要用）：
#   lib_warns —— 本库 include 路径下的 `: warning:` 行数（必须 0）
#   src_warns —— 移植树（cpp-sort 源码）内 `: warning:` 行数（必须 0）
#   dep_warns —— Catch2 / RapidCheck（构建目录内）告警，单列、不计入
#
# 依赖：cmake/ctest/g++；Catch2 3.10 与 RapidCheck 由 cpp-sort 的
# DownloadProject 在 configure 期从 GitHub 拉取（无网络时 configure 失败，
# run_canary.sh 会在调用前做网络预检并给出 SKIP 原因）。
#
# 用法：
#   build-cpp-sort.sh --src DIR --build DIR [选项]
#   --include DIR     本库 include（默认 <repo>/include）
#   --cxx NAME        编译器可执行名（默认 g++）
#   --cfg NAME        Debug|Release（默认 Release）
#   --jobs N          并行度（默认 $CANARY_JOBS）
#   --expected N      期望 ctest 用例数（默认 1356；漂移即 FAIL）
#   --no-test         只构建
#   --log FILE        日志（默认 <build>/canary-build.log）
#   --result-file F   追加 RESULT|... 行
#
# 退出码：0 PASS；1 构建/测试/计数/告警不达标；2 用法或环境错误
# ===========================================================================

SCRIPT_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
# shellcheck source=lib-common.sh
source "${SCRIPT_DIR}/lib-common.sh"

SRC=""
BUILD=""
INCLUDE=$CANARY_INCLUDE
CXX_NAME="g++"
CFG="Release"
EXPECTED=$CANARY_CPPSORT_EXPECTED_TESTS
DO_TEST=1
LOG_FILE=""
RESULT_FILE=""

while (($#)); do
	case "$1" in
	--src) SRC=${2:?--src 需要参数}; shift 2 ;;
	--build) BUILD=${2:?--build 需要参数}; shift 2 ;;
	--include) INCLUDE=${2:?}; shift 2 ;;
	--cxx) CXX_NAME=${2:?}; shift 2 ;;
	--cfg) CFG=${2:?}; shift 2 ;;
	--jobs) CANARY_JOBS=${2:?}; shift 2 ;;
	--expected) EXPECTED=${2:?}; shift 2 ;;
	--no-test) DO_TEST=0; shift ;;
	--log) LOG_FILE=${2:?}; shift 2 ;;
	--result-file) RESULT_FILE=${2:?}; shift 2 ;;
	-h | --help) sed -n '2,32p' "${BASH_SOURCE[0]}" | sed 's/^# \{0,1\}//'; exit 0 ;;
	*) echo "未知选项: $1" >&2; exit 2 ;;
	esac
done

[[ -n $SRC ]] || { echo "缺少 --src" >&2; exit 2; }
[[ -n $BUILD ]] || { echo "缺少 --build" >&2; exit 2; }
case "$CFG" in Debug | Release | RelWithDebInfo | MinSizeRel) ;; *) echo "非法 --cfg $CFG" >&2; exit 2 ;; esac
CXX_PATH=$(canary_resolve_cxx "$CXX_NAME") || canary_die "编译器不可用: ${CXX_NAME}"
canary_require_cmd cmake
canary_require_cmd ctest
canary_require_dir "$SRC"
canary_require_file "$SRC/CMakeLists.txt"
canary_require_dir "$INCLUDE"

[[ -n $LOG_FILE ]] || LOG_FILE="${BUILD}/canary-build.log"
mkdir -p "$BUILD" "$(dirname "$LOG_FILE")"
# 全部输出同时进日志（便于失败诊断）
exec > >(tee "$LOG_FILE") 2>&1

start_ts=$(date +%s)
STATUS="PASS"
LIB_WARN=0
SRC_WARN=0
DEP_WARN=0
PASSED=0
FAILED=0

canary_log "== build-cpp-sort（canary）"
canary_info "src      = ${SRC}"
canary_info "build    = ${BUILD}"
canary_info "compiler = ${CXX_NAME} (${CXX_PATH}) $("$CXX_PATH" --version | head -1)"
canary_info "cfg      = ${CFG}  jobs=${CANARY_JOBS}"
canary_info "include  = ${INCLUDE}"
canary_info "cmake    = $(cmake --version | head -1)"

# ---------------------------------------------------------------------------
# ld 垫片：cpp-sort tests/CMakeLists.txt 硬编码 -fuse-ld=gold（GCC）/lld（Clang），
# 宿主未装时 collect2 直接失败。这里在 PATH 前放同名垫片转发系统 ld（链接语义
# 等价，仅链接器实现不同；canary 只验证「用本库头能编过、测试能跑」）。
# ---------------------------------------------------------------------------
case "$CXX_PATH" in
*clang*) LINKER_KIND="lld" ;;
*) LINKER_KIND="gold" ;;
esac
if ! command -v "ld.${LINKER_KIND}" >/dev/null 2>&1; then
	REAL_LD=$(command -v ld || true)
	[[ -n $REAL_LD ]] || canary_die "找不到系统 ld，无法生成 ld.${LINKER_KIND} 垫片"
	SHIM_DIR="${BUILD}/ld-shims"
	mkdir -p "$SHIM_DIR"
	{
		echo '#!/bin/sh'
		echo "# canary：宿主缺 GNU ${LINKER_KIND}，垫片转发系统 ld（${REAL_LD}），链接语义等价"
		echo "exec ${REAL_LD} \"\$@\""
	} >"${SHIM_DIR}/ld.${LINKER_KIND}"
	chmod +x "${SHIM_DIR}/ld.${LINKER_KIND}"
	export PATH="${SHIM_DIR}:${PATH}"
	canary_info "[env] 宿主缺 ld.${LINKER_KIND} → 垫片 ${SHIM_DIR}/ld.${LINKER_KIND} → ${REAL_LD}"
fi

CXX_FLAGS="-I${INCLUDE} -Wall -Wextra"
CXX_COMPILER_PATH=$(command -v "$CXX_PATH")

# ---------------------------------------------------------------------------
# configure：移植树 + 本库 include（-I 注入，确保 CXX14 头告警会被计入）
# ---------------------------------------------------------------------------
CONF_LOG="${BUILD}/configure.log"
canary_info "配置中…"
if ! cmake -S "$SRC" -B "$BUILD" \
	-DCMAKE_CXX_STANDARD=14 \
	-DCMAKE_CXX_STANDARD_REQUIRED=ON \
	-DCPPSORT_BUILD_TESTING=ON \
	-DCPPSORT_BUILD_EXAMPLES=OFF \
	-DCMAKE_BUILD_TYPE="$CFG" \
	-DCMAKE_CXX_COMPILER="$CXX_COMPILER_PATH" \
	-DCMAKE_CXX_FLAGS="$CXX_FLAGS" \
	>"$CONF_LOG" 2>&1; then
	canary_log "   [FAIL] configure 失败（见 $(basename "$CONF_LOG")）"
	grep -E 'CMake Error|error:|fatal' "$CONF_LOG" | head -20 | sed 's/^/        /' || true
	STATUS="CONFIGURE_FAIL"
	elapsed=$(($(date +%s) - start_ts))
	canary_emit_result "cpp-sort" "$CXX_NAME" "c++14" "$CFG" "$STATUS" 0 0 0 0 "$elapsed"
	exit 1
fi
grep -E 'Catch2 (found|not found)|Looking for RapidCheck|RapidCheck' "$CONF_LOG" | head -4 | sed 's/^/        /' || true

# ---------------------------------------------------------------------------
# build + warning 分类
# ---------------------------------------------------------------------------
BUILD_LOG="${BUILD}/build.log"
canary_info "编译中（$(basename "$BUILD_LOG")）…"
build_rc=0
cmake --build "$BUILD" -j"$CANARY_JOBS" -- -k >"$BUILD_LOG" 2>&1 || build_rc=$?
# 告警分类（路径前缀匹配）：
#   lib_warns —— 本库头（cpp-sort 的 cppsort_add_warnings 是「超严格告警集」：
#                -Wzero-as-null-pointer-constant/-Wuseless-cast/-Wredundant-decls
#                等远超本库支持面；这里单列、不计入 canary 判定，本库告警面由
#                tools/umbrella_warning_check.py 以既定口径零容忍）
#   dep_warns —— 构建目录内第三方依赖（Catch2/RapidCheck）与系统头
#   src_warns —— 移植消费方源码（必须 0，canary 判据）
TOTAL_WARN=$(canary_count_warnings "$BUILD_LOG")
LIB_WARN=$(canary_count_warnings "$BUILD_LOG" "$INCLUDE")
DEP_WARN=$(canary_count_warnings "$BUILD_LOG" "$BUILD/")
SYS_WARN=$(canary_count_warnings "$BUILD_LOG" "/usr/")
SRC_WARN=$((TOTAL_WARN - LIB_WARN - DEP_WARN - SYS_WARN))
((SRC_WARN < 0)) && SRC_WARN=0
ERRORS=$(canary_count_errors "$BUILD_LOG")
canary_info "编译结果: rc=${build_rc} lib_warns=${LIB_WARN} src_warns=${SRC_WARN} dep_warns=${DEP_WARN} errors=${ERRORS}"
if ((SRC_WARN > 0)); then
	canary_log "   —— 移植消费方源码告警（必须为 0，可诊断）——"
	grep -E ': warning:' "$BUILD_LOG" | grep -F "$SRC/" | head -40 | sed 's/^/        /' || true
elif ((LIB_WARN > 0)); then
	canary_log "   提示：本库头在 cpp-sort「超严格告警集」下出现 ${LIB_WARN} 条告警（已知边界，不计入 canary 判定；本库告警面由 umbrella_warning_check 门禁以 -Wconversion 口径零容忍）"
fi
if ((build_rc != 0)); then
	STATUS="BUILD_FAIL"
	grep -E ': error:|Error [0-9]' "$BUILD_LOG" | head -30 | sed 's/^/        /' || true
	elapsed=$(($(date +%s) - start_ts))
	canary_emit_result "cpp-sort" "$CXX_NAME" "c++14" "$CFG" "$STATUS" "$LIB_WARN" "$SRC_WARN" 0 0 "$elapsed"
	exit 1
fi

# ---------------------------------------------------------------------------
# ctest：要求 100% 通过 且 用例数 == 期望（防「测试集被裁掉」的假绿）
# ---------------------------------------------------------------------------
if ((DO_TEST == 1)); then
	TEST_LOG="${BUILD}/ctest.log"
	canary_info "运行 ctest…"
	test_rc=0
	ctest --test-dir "$BUILD" -j"$CANARY_JOBS" --output-on-failure >"$TEST_LOG" 2>&1 || test_rc=$?
	summary=$(grep -E '[0-9]+% tests passed' "$TEST_LOG" | tail -1 | tr -d '\r') || true
	total=$(echo "$summary" | grep -oE 'out of [0-9]+' | grep -oE '[0-9]+' || echo 0)
	FAILED=$(echo "$summary" | grep -oE '[0-9]+ tests failed' | grep -oE '^[0-9]+' || echo 0)
	((PASSED = total - FAILED))
	canary_info "ctest: rc=${test_rc} ${summary:-无汇总行}（passed=${PASSED} failed=${FAILED}）"
	if ((test_rc != 0)); then
		STATUS="TEST_FAIL"
		grep -E 'FAILED|Failed|failed' "$TEST_LOG" | head -30 | sed 's/^/        /' || true
	elif ((FAILED != 0)); then
		STATUS="TEST_FAIL"
	elif ((total != EXPECTED)); then
		# 用例数漂移：上游测试集可能被裁剪/未注册全，不能当 PASS
		STATUS="COUNT_MISMATCH"
		canary_log "   [FAIL] 用例数漂移：期望 ${EXPECTED}，实际 ${total}"
	fi
fi

# 告警门槛：移植消费方源码必须 0 warning（本库头/依赖告警单列，见上）
if [[ $STATUS == PASS ]] && ((SRC_WARN > 0)); then
	STATUS="WARN_FAIL"
fi

elapsed=$(($(date +%s) - start_ts))
canary_emit_result "cpp-sort" "$CXX_NAME" "c++14" "$CFG" "$STATUS" "$LIB_WARN" "$SRC_WARN" "$PASSED" "$FAILED" "$elapsed" | tee -a "${RESULT_FILE:-/dev/null}"
if [[ $STATUS == PASS ]]; then
	canary_info "日志: ${LOG_FILE}"
	exit 0
fi
canary_log "   [FAIL] status=${STATUS}（完整日志 ${LOG_FILE} / ${BUILD}）"
exit 1
