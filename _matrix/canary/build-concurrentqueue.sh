#!/usr/bin/env bash
# ===========================================================================
# _matrix/canary/build-concurrentqueue.sh —— ConcurrentQueue v1.0.5 移植树单组合
#                                          构建 + unittests（canary）
#
# 输入是 apply-port.sh 产出的移植树（内部 <atomic>/<thread>/<mutex>/... 已换成
# cxx14 + internal/cxx14_compat.hpp）。项目自带 build/makefile（编译器写死
# `g++`），本脚本把源码树拷到工作目录，并在 PATH 前放一个 g++ 包装器转发真实
# 编译器 + 追加 -isystem <本库 include> [-std=...] [-fsanitize=thread]。
#
# 统计口径（canary 统一摘要用）：
#   lib_warns —— 本库 include 路径下的 `: warning:` 行数（必须 0，A4 修复点）
#   src_warns —— 移植树源码/上游测试代码的告警（单列；上游 v1.0.5 测试自带
#                -Wself-move 2 条，不是本库责任，不计入 canary FAIL）
#   passed/failed —— unittests 输出的用例数（期望 45/0）
#
# 用法：
#   build-concurrentqueue.sh --src DIR --work DIR [选项]
#   --include DIR    本库 include（默认 <repo>/include）
#   --cxx NAME       编译器（默认 g++；矩阵里用 g++-11 / clang++-22）
#   --std STD        c++11（默认）| c++14 | 空（用项目 makefile 的 c++11）
#   --cfg NAME       Release（默认，-O2 -DNDEBUG）| Debug（项目默认 -g -O0）
#   --jobs N         并行度（默认 $CANARY_JOBS）
#   --expected N     期望用例数（默认 45；漂移即 FAIL）
#   --tsan           追加 -fsanitize=thread（clang 推荐；gcc 也可）
#   --test-args ARG  传给 unittests 的参数（可重复；默认 --iterations 1）
#   --no-test        只构建不运行
#   --log FILE       日志（默认 <work>/canary-build.log）
#   --result-file F  追加 RESULT|... 行
#
# 退出码：0 PASS；1 构建/测试/告警不达标；2 用法或环境错误
# ===========================================================================

SCRIPT_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
# shellcheck source=lib-common.sh
source "${SCRIPT_DIR}/lib-common.sh"

SRC=""
WORK=""
INCLUDE=$CANARY_INCLUDE
CXX_NAME="g++"
STD="c++11"
CFG="Release"
EXPECTED=$CANARY_CQ_EXPECTED_TESTS
DO_TEST=1
TSAN=0
LOG_FILE=""
RESULT_FILE=""
declare -a TEST_ARGS=()

while (($#)); do
	case "$1" in
	--src) SRC=${2:?--src 需要参数}; shift 2 ;;
	--work) WORK=${2:?--work 需要参数}; shift 2 ;;
	--include) INCLUDE=${2:?}; shift 2 ;;
	--cxx) CXX_NAME=${2:?}; shift 2 ;;
	--std) STD=${2:?}; shift 2 ;;
	--cfg) CFG=${2:?}; shift 2 ;;
	--jobs) CANARY_JOBS=${2:?}; shift 2 ;;
	--expected) EXPECTED=${2:?}; shift 2 ;;
	--tsan) TSAN=1; shift ;;
	--test-args) TEST_ARGS+=("${2:?}"); shift 2 ;;
	--no-test) DO_TEST=0; shift ;;
	--log) LOG_FILE=${2:?}; shift 2 ;;
	--result-file) RESULT_FILE=${2:?}; shift 2 ;;
	-h | --help) sed -n '2,40p' "${BASH_SOURCE[0]}" | sed 's/^# \{0,1\}//'; exit 0 ;;
	*) echo "未知选项: $1" >&2; exit 2 ;;
	esac
done

[[ -n $SRC ]] || { echo "缺少 --src" >&2; exit 2; }
[[ -n $WORK ]] || { echo "缺少 --work" >&2; exit 2; }
case "$CFG" in Debug | Release) ;; *) echo "非法 --cfg $CFG" >&2; exit 2 ;; esac
CXX_PATH=$(canary_resolve_cxx "$CXX_NAME") || canary_die "编译器不可用: ${CXX_NAME}"
canary_require_cmd make
canary_require_dir "$SRC"
canary_require_file "$SRC/build/makefile"
canary_require_dir "$INCLUDE"

if ((${#TEST_ARGS[@]} == 0)); then
	TEST_ARGS=(--iterations 1)
fi

[[ -n $LOG_FILE ]] || LOG_FILE="${WORK}/canary-build.log"
mkdir -p "$WORK" "$(dirname "$LOG_FILE")"
exec > >(tee "$LOG_FILE") 2>&1

start_ts=$(date +%s)
STATUS="PASS"
LIB_WARN=0
SRC_WARN=0
TSAN_REPORTS=0
PASSED=0
FAILED=0

canary_log "== build-concurrentqueue（canary）"
canary_info "src      = ${SRC}"
canary_info "work     = ${WORK}"
canary_info "compiler = ${CXX_NAME} (${CXX_PATH}) $("$CXX_PATH" --version | head -1)"
canary_info "std      = ${STD:-项目默认(c++11)}  cfg=${CFG}  tsan=${TSAN}  jobs=${CANARY_JOBS}"
canary_info "include  = ${INCLUDE}"

# ---------------------------------------------------------------------------
# 拷贝源码（移植树只读）+ g++ 包装器
# ---------------------------------------------------------------------------
SRC_COPY="${WORK}/src"
rsync -a --delete --exclude='.git/' --exclude='build/bin/' --exclude='build/*.o' \
	"$SRC"/ "$SRC_COPY"/
rm -rf "${SRC_COPY}/build/bin" "${SRC_COPY}/build/obj"

TOOLCHAIN="${WORK}/.toolchain"
mkdir -p "$TOOLCHAIN"
REAL_CXX=$(command -v "$CXX_PATH")
BITS_FLAG=""
STD_FLAG=""
[[ -n $STD ]] && STD_FLAG="-std=${STD}"
TSAN_COMPILE=""
TSAN_LINK=""
if ((TSAN == 1)); then
	TSAN_COMPILE="-fsanitize=thread -fno-omit-frame-pointer -g -O1"
	TSAN_LINK="-fsanitize=thread"
fi
cat >"${TOOLCHAIN}/g++" <<EOF
#!/bin/sh
# 由 _matrix/canary/build-concurrentqueue.sh 生成：转发真实编译器并注入 canary 参数。
#  * -isystem：cxx14 是本库依赖，其头告警不应升格为项目 -pedantic-errors 错误；
#    （canary 仍单独统计 lib_warns，见日志分类）
#  * -fexceptions：项目 makefile 给 c_api/ 传 -fno-exceptions，但移植后头文件
#    经 cxx14_compat.hpp 引入 concurrency/future（依赖异常 ABI）；行尾覆盖前值。
compile_only=0
for _a in "\$@"; do
	if [ "\$_a" = "-c" ]; then compile_only=1; fi
done
if [ "\$compile_only" = "1" ]; then
	exec "${REAL_CXX}" "\$@" -isystem "${INCLUDE}" -fexceptions ${BITS_FLAG} ${STD_FLAG} ${TSAN_COMPILE}
fi
exec "${REAL_CXX}" "\$@" -isystem "${INCLUDE}" -fexceptions ${BITS_FLAG} ${STD_FLAG} ${TSAN_COMPILE} ${TSAN_LINK}
EOF
chmod +x "${TOOLCHAIN}/g++"
canary_info "编译器包装器: ${TOOLCHAIN}/g++ → ${REAL_CXX}"

declare -a MAKE_VARS=()
case "$CFG" in
Release) MAKE_VARS+=('OPTS=-pthread -O2 -g -DNDEBUG') ;;
Debug) MAKE_VARS+=('OPTS=-pthread -g -O0') ;;
esac
if ((TSAN == 1)); then
	MAKE_VARS+=('OPTS=-pthread -g -O1 -fno-omit-frame-pointer -fsanitize=thread')
fi

# ---------------------------------------------------------------------------
# 构建 unittests
# ---------------------------------------------------------------------------
BUILD_LOG="${WORK}/build.log"
canary_info "make -C build bin/unittests …"
build_rc=0
PATH="${TOOLCHAIN}:${PATH}" make -C "${SRC_COPY}/build" -j"$CANARY_JOBS" "${MAKE_VARS[@]}" \
	bin/unittests >"$BUILD_LOG" 2>&1 || build_rc=$?
LIB_WARN=$(canary_count_warnings "$BUILD_LOG" "$INCLUDE")
# 其余告警全部来自上游/移植源码与测试（本项目 makefile 无双依赖构建），单列
SRC_WARN=$(canary_count_warnings_not "$BUILD_LOG" "$INCLUDE")
canary_info "编译结果: rc=${build_rc} lib_warns=${LIB_WARN} src_warns=${SRC_WARN} errors=$(canary_count_errors "$BUILD_LOG")"
if ((LIB_WARN > 0)); then
	canary_log "   —— 本库头告警（必须为 0）——"
	grep -E ': warning:' "$BUILD_LOG" | grep -F "$INCLUDE" | head -20 | sed 's/^/        /' || true
fi
if ((build_rc != 0)); then
	STATUS="BUILD_FAIL"
	grep -E ': error:|Error [0-9]|error:' "$BUILD_LOG" | head -30 | sed 's/^/        /' || true
	elapsed=$(($(date +%s) - start_ts))
	canary_emit_result "concurrentqueue" "$CXX_NAME" "${STD:-c++11}" "$CFG" "$STATUS" \
		"$LIB_WARN" "$SRC_WARN" 0 0 "$elapsed" | tee -a "${RESULT_FILE:-/dev/null}"
	exit 1
fi

# ---------------------------------------------------------------------------
# 运行 unittests（stdin 指向 /dev/null：程序退出前会 getchar() 等回车）
# ---------------------------------------------------------------------------
TSAN_STATUS=""
if ((DO_TEST == 1)); then
	TEST_LOG="${WORK}/unittests.log"
	bin="${SRC_COPY}/build/bin/unittests"
	canary_require_file "$bin"
	canary_info "运行 unittests（${TEST_ARGS[*]}）…"
	test_rc=0
	timeout 1800 "$bin" "${TEST_ARGS[@]}" </dev/null >"$TEST_LOG" 2>&1 || test_rc=$?
	PASSED=$(grep -c '^    passed$' "$TEST_LOG" || true)
	FAILED=$(grep -c '^    FAILED!$' "$TEST_LOG" || true)
	canary_info "测试结果: $(grep 'All .*tests passed\.' "$TEST_LOG" | tail -1 || echo '未见 All tests passed')（passed=${PASSED} failed=${FAILED}）"
	TSAN_REPORTS=$(grep -c "WARNING: ThreadSanitizer" "$TEST_LOG" 2>/dev/null || true)
	if ((TSAN == 1)); then
		# TSan：报告 0 条；rc 正常 0（TSan 检出问题时通常返回 66）
		if ((TSAN_REPORTS == 0 && test_rc == 0)); then
			TSAN_STATUS="tsan_ok"
		else
			TSAN_STATUS="tsan_fail"
		fi
		canary_info "TSan: rc=${test_rc} reports=${TSAN_REPORTS}"
	fi
	if ((test_rc != 0)) && ! { ((TSAN == 1)) && ((test_rc == 66)); }; then
		STATUS="TEST_FAIL"
		grep -E -B1 '^    FAILED!$' "$TEST_LOG" | head -40 | sed 's/^/        /' || true
	elif ((FAILED != 0)); then
		STATUS="TEST_FAIL"
	elif ((PASSED != EXPECTED)); then
		STATUS="COUNT_MISMATCH"
		canary_log "   [FAIL] 用例数漂移：期望 ${EXPECTED}，实际 ${PASSED}"
	elif [[ $TSAN_STATUS == "tsan_fail" ]]; then
		STATUS="TSAN_FAIL"
	elif ((TSAN == 1)) && ! grep -q 'All .*tests passed\.' "$TEST_LOG"; then
		STATUS="TEST_FAIL"
	fi
fi

if [[ $STATUS == PASS ]] && ((LIB_WARN > 0)); then
	STATUS="WARN_FAIL"
fi

elapsed=$(($(date +%s) - start_ts))
canary_emit_result "concurrentqueue" "$CXX_NAME" "${STD:-c++11}" "$CFG" "$STATUS" \
	"$LIB_WARN" "$SRC_WARN" "$PASSED" "$FAILED" "$elapsed" | tee -a "${RESULT_FILE:-/dev/null}"
if [[ $STATUS == PASS ]]; then
	canary_info "日志: ${LOG_FILE}"
	exit 0
fi
canary_log "   [FAIL] status=${STATUS}（完整日志 ${LOG_FILE} / ${WORK}）"
exit 1
