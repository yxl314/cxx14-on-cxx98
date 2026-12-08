#!/usr/bin/env bash
# ===========================================================================
# build-concurrentqueue.sh —— 移植副本 moodycamel::ConcurrentQueue 构建 + unittests
#
# 按 example/port/README §3 的基线方式（项目自带 build/ makefile，minitest）封装：
#   make -C build bin/unittests
#   build/bin/unittests
# 并注入本库 include（-I<include>）与可选 -std / -m32。
#
# 关键约束：项目 makefile 里编译器写死为 `g++` 且用 `-std=c++11 -pedantic-errors
# -Wpedantic -Wconversion`。为了不改移植副本、又能切换编译器/注入 include，本脚本
# 把**源码树整棵拷贝**到工作目录，并在 PATH 前放一个 `g++` 包装器（转发真实编译器
# + 追加 -I<include> [-m32] [-std=...]）。这样：
#   * 移植副本只读（拷贝后构建）；
#   * 项目原始告警口径（-Wall -pedantic-errors -Wconversion）保持；
#   * 矩阵可按编译器/位数组合切换。
#
# 用法：
#   build-concurrentqueue.sh [选项]
#   --src DIR        源码（默认 worktree example/concurrentqueue，即移植副本）
#   --work DIR       工作目录（默认 $PORT_BUILD_ROOT/concurrentqueue-<cc>-<cfg>-<bits>）
#   --cxx NAME       gcc15|gcc11|clang22 或可执行名/路径（默认 gcc15）
#   --cfg NAME       Debug|Release（默认 Debug）
#   --bits 64|32     （默认 64）
#   --std STD        追加的标准（默认空：用项目 makefile 的 -std=c++11；
#                    传 c++14 可验证 C++14 消费模式）
#   --include DIR    本库 include（默认 $CXX14_INCLUDE）
#   --jobs N         make 并行度（默认 $PORT_JOBS）
#   --log FILE       日志（默认 $PORT_LOGS_DIR/build-concurrentqueue-<stamp>.log）
#   --result-file F  追加 RESULT|... 行
#   --no-test        只构建不运行
#   --test-arg ARG   传给 unittests 的参数（如 --iterations 1，可重复）
#   --strict         有 warning/失败即退出 1
#   --clean          先删工作目录
#
# 退出码：0 PASS；1 构建/测试失败；2 用法/环境错误
# ===========================================================================

SCRIPT_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
# shellcheck source=lib-common.sh
source "${SCRIPT_DIR}/lib-common.sh"

PROJECT="concurrentqueue"
SRC=$(ported_dir "$PROJECT")
WORK=""
CXX_NAME="gcc15"
CFG="Debug"
BITS=64
STD=""
INCLUDE=$CXX14_INCLUDE
LOG_FILE=""
RESULT_FILE=""
DO_TEST=1
STRICT=0
DO_CLEAN=0
declare -a TEST_ARGS=()

declare -A CXX_MAP=(
	[gcc15]=g++
	[gcc]=g++
	[g++]=g++
	[gcc11]=g++-11
	[g++-11]=g++-11
	[clang22]=clang++
	[clang]=clang++
	[clang++]=clang++
	[clang++-22]=clang++-22
)

while (($#)); do
	case "$1" in
	--src) SRC=${2:?--src 需要参数}; shift 2 ;;
	--work) WORK=${2:?}; shift 2 ;;
	--cxx) CXX_NAME=${2:?}; shift 2 ;;
	--cfg) CFG=${2:?}; shift 2 ;;
	--bits) BITS=${2:?}; shift 2 ;;
	--std) STD=${2:?}; shift 2 ;;
	--include) INCLUDE=${2:?}; shift 2 ;;
	--jobs) PORT_JOBS=${2:?}; shift 2 ;;
	--log) LOG_FILE=${2:?}; shift 2 ;;
	--result-file) RESULT_FILE=${2:?}; shift 2 ;;
	--no-test) DO_TEST=0; shift ;;
	--test-arg) TEST_ARGS+=("${2:?}"); shift 2 ;;
	--strict) STRICT=1; shift ;;
	--clean) DO_CLEAN=1; shift ;;
	-h | --help) sed -n '2,45p' "${BASH_SOURCE[0]}" | sed 's/^# \{0,1\}//'; exit 0 ;;
	*) die "未知选项: $1" ;;
	esac
done

case "$CFG" in
Debug | Release) ;;
*) die "非法 --cfg '$CFG'（Debug|Release）" ;;
esac
case "$BITS" in
64 | 32) ;;
*) die "非法 --bits '$BITS'（64|32）" ;;
esac

CXX_PATH=${CXX_MAP[$CXX_NAME]:-$CXX_NAME}
command -v "$CXX_PATH" >/dev/null 2>&1 || die "编译器不可用: $CXX_PATH"
require_dir "$SRC"
require_file "$SRC/build/makefile"
require_dir "$INCLUDE"
command -v make >/dev/null 2>&1 || die "make 不可用"

[[ -n $WORK ]] || WORK="${PORT_BUILD_ROOT}/concurrentqueue-${CXX_NAME}-${CFG}-${BITS}"
mkdir -p "$PORT_LOGS_DIR"
STAMP=$(date '+%Y%m%d-%H%M%S')
[[ -n $LOG_FILE ]] || LOG_FILE="${PORT_LOGS_DIR}/build-concurrentqueue-${CXX_NAME}-${CFG}-${BITS}-${STAMP}.log"
mkdir -p "$(dirname "$LOG_FILE")"
exec > >(tee -a "$LOG_FILE") 2>&1

BITS_FLAG=""
if ((BITS == 32)); then BITS_FLAG="-m32"; fi
STD_FLAG=""
if [[ -n $STD ]]; then STD_FLAG="-std=${STD}"; fi

log "== build-concurrentqueue"
log "   src      = ${SRC}"
log "   work     = ${WORK}"
log "   compiler = ${CXX_NAME} (${CXX_PATH})  $("$CXX_PATH" --version | head -1)"
log "   cfg      = ${CFG}  bits=${BITS}  std=${STD:-项目默认(c++11)}  jobs=${PORT_JOBS}"
log "   include  = ${INCLUDE}"
log "   git      = $(git -C "$WT_ROOT" rev-parse --short HEAD 2>/dev/null || echo '?')"

start_ts=$(date +%s)
STATUS="PASS"
WARNINGS=0
DEP_WARNINGS=0
PASSED=0
FAILED=0

if ((DO_CLEAN == 1)) && [[ -d $WORK ]]; then
	log "   清理工作目录: $WORK"
	rm -rf "$WORK"
fi
mkdir -p "$WORK"
SRC_COPY="${WORK}/src"

# ------- 拷贝源码（移植副本只读） -------
log "   拷贝源码树（只读副本）…"
rsync -a --delete --exclude='.git/' --exclude='build/bin/' --exclude='build/*.o' \
	"$SRC"/ "$SRC_COPY"/
rm -rf "${SRC_COPY}/build/bin"

# ------- 编译器包装器：转发真实 g++ 并追加 include / 位数 / 标准 -------
TOOLCHAIN="${WORK}/.toolchain"
mkdir -p "$TOOLCHAIN"
REAL_CXX=$(command -v "$CXX_PATH")
cat >"${TOOLCHAIN}/g++" <<EOF
#!/bin/sh
# 由 build-concurrentqueue.sh 生成：转发真实编译器并追加矩阵参数。
#  * cxx14 用 -isystem：项目以 -pedantic-errors -Wconversion 编译，作为外部依赖
#    的头不应把其告警升格为错误（port-cq 的脚本同口径）。
#  * -fexceptions：项目 makefile 给 c_api/ 的 TU 传了 -fno-exceptions，但移植后
#    的 concurrentqueue.h 经 internal/cxx14_compat.hpp 引入 <cxx14/cxx14.hpp>
#    （含 concurrency/future，依赖异常 ABI）；-fexceptions 在行尾覆盖前值。
compile_only=0
for _a in "\$@"; do
	if [ "\$_a" = "-c" ]; then compile_only=1; fi
done
# 32 位 i386 上 8 字节原子依赖 libatomic（clang 不会自动链接）
LINK_EXTRA=""
if [ "${BITS}" = "32" ]; then LINK_EXTRA="-latomic"; fi
if [ "\$compile_only" = "1" ]; then
	exec "${REAL_CXX}" "\$@" -isystem "${INCLUDE}" -fexceptions ${BITS_FLAG} ${STD_FLAG}
fi
exec "${REAL_CXX}" "\$@" -isystem "${INCLUDE}" -fexceptions ${BITS_FLAG} ${STD_FLAG} \$LINK_EXTRA
EOF
chmod +x "${TOOLCHAIN}/g++"
log "   编译器包装器: ${TOOLCHAIN}/g++ → ${REAL_CXX} -I${INCLUDE} ${BITS_FLAG} ${STD_FLAG}"

# Release 用 RELEASE_OPTS 覆盖 makefile 的 OPTS（Debug 走项目默认 DEBUG_OPTS）
declare -a MAKE_VARS=()
if [[ $CFG == Release ]]; then
	MAKE_VARS+=('OPTS=-pthread -O2 -g -DNDEBUG')
fi

# ------- 构建 unittests -------
BUILD_LOG="${WORK}/build.log"
log "   make -C build bin/unittests …"
build_rc=0
PATH="${TOOLCHAIN}:${PATH}" make -C "${SRC_COPY}/build" -j"$PORT_JOBS" "${MAKE_VARS[@]}" bin/unittests \
	>"$BUILD_LOG" 2>&1 || build_rc=$?
WARNINGS=$(count_warnings "$BUILD_LOG")
DEP_WARNINGS=0
ERRORS=$(count_errors "$BUILD_LOG")
log "   编译结果: rc=${build_rc} warnings=${WARNINGS} errors=${ERRORS}"
if ((WARNINGS > 0)); then
	log "   —— 前 40 条告警 ——"
	grep -E ': warning:' "$BUILD_LOG" | head -40 | sed 's/^/        /'
	log "   告警类别: $(grep -E ': warning:' "$BUILD_LOG" | grep -oE '\[-W[a-zA-Z0-9=_-]+\]' | sort | uniq -c | tr '\n' ';')" || true
fi
if ((build_rc != 0)); then
	STATUS="BUILD_FAIL"
	log "   [FAIL] 构建失败，错误摘要："
	grep -E ': error:|Error [0-9]|error:' "$BUILD_LOG" | head -30 | sed 's/^/        /'
	elapsed=$(($(date +%s) - start_ts))
	log "RESULT|${PROJECT}|${CXX_NAME}|${CFG}|${BITS}|${STATUS}|${WARNINGS}|${DEP_WARNINGS}|0|0|${elapsed}"
	if [[ -n $RESULT_FILE ]]; then
		echo "RESULT|${PROJECT}|${CXX_NAME}|${CFG}|${BITS}|${STATUS}|${WARNINGS}|${DEP_WARNINGS}|0|0|${elapsed}" >>"$RESULT_FILE"
	fi
	exit 1
fi

# ------- 运行 unittests -------
if ((DO_TEST == 1)); then
	TEST_LOG="${WORK}/unittests.log"
	bin="${SRC_COPY}/build/bin/unittests"
	require_file "$bin"
	log "   运行 unittests…"
	test_rc=0
	# stdin 指向 /dev/null：unittests 退出前会 getchar() 等回车
	timeout 1800 "$bin" ${TEST_ARGS[@]+"${TEST_ARGS[@]}"} </dev/null >"$TEST_LOG" 2>&1 || test_rc=$?
	PASSED=$(grep -c '^    passed$' "$TEST_LOG" || true)
	FAILED=$(grep -c '^    FAILED!$' "$TEST_LOG" || true)
	if grep -q 'All .*tests passed\.' "$TEST_LOG"; then
		log "   测试结果: $(grep 'All .*tests passed\.' "$TEST_LOG" | tail -1)  用例 passed=${PASSED} failed=${FAILED}"
	else
		log "   测试结果: 未见 'All tests passed' 行（rc=${test_rc}）"
	fi
	if ((test_rc != 0)); then
		STATUS="TEST_FAIL"
		log "   [FAIL] 失败用例（前 20 条）："
		grep -E -B1 '^    FAILED!$' "$TEST_LOG" | head -40 | sed 's/^/        /'
		log "   (完整日志 ${TEST_LOG})"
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
log "   日志: ${LOG_FILE}（$(fmt_elapsed "$elapsed")，工作目录 ${WORK}）"

[[ $STATUS == PASS ]] || exit 1
exit 0
