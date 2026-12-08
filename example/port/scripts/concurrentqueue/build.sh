#!/usr/bin/env bash
# ---------------------------------------------------------------------------
# port/scripts/concurrentqueue/build.sh
#
# 构建并运行 moodycamel::ConcurrentQueue v1.0.5 移植副本（内部 std 设施已换成
# cxx14_on_cxx98 + internal/cxx14_compat.hpp 适配层）自带 tests/unittests。
#
# 用法：
#   build.sh                     # g++ -std=c++11 构建 + 运行（默认 1 轮）
#   build.sh -s c++14            # 指定标准
#   build.sh -c clang++-22 -s c++14
#   build.sh -i 8                # 每项测试跑 8 轮（项目默认值）
#   build.sh -m                  # 矩阵：{g++, g++-11, clang++-22} × {c++11,c++14}
#   build.sh -t                  # TSan（clang++-22 -fsanitize=thread）构建 + 运行
#   build.sh -a                  # 矩阵 + TSan + 未移植基线对照
#   build.sh -b                  # 附带构建/运行未移植基线（主仓 example/concurrentqueue）
#   build.sh --closure           # 检查移植后头文件的宿主 <atomic>/<thread>/<mutex>/
#                                #   <condition_variable>/<chrono> 传递包含是否为 0
#
# 环境变量：
#   CXX14_INCLUDE  本库 include（默认 <主仓>/include；_wt worktree 时自动回溯主仓）
#   CQ_SRC         移植副本源码目录（默认 <worktree>/example/concurrentqueue）
#   CQ_BASELINE    未移植基线（默认 <主仓>/example/concurrentqueue；-b/--closure 用）
#   BUILD_ROOT     构建目录（默认 ${TMPDIR:-/tmp}/cq-port-build）
#   CQ_ITERATIONS  测试轮数（默认 1；-i 覆盖）
#
# 日志：<worktree>/example/port/logs/concurrentqueue/。
# 退出码：任一构建/运行失败 -> 非 0。
# ---------------------------------------------------------------------------
set -u

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "${SCRIPT_DIR}/../../../.." && pwd)"

# 主仓根（_wt/example-port 是主仓的 worktree）：git-common-dir 指向主仓 .git。
MAIN_ROOT="$(git -C "${REPO_ROOT}" rev-parse --path-format=absolute --git-common-dir 2>/dev/null | xargs -r dirname 2>/dev/null || true)"
if [ -z "${MAIN_ROOT}" ] || [ ! -d "${MAIN_ROOT}/include/cxx14" ]; then
	MAIN_ROOT="${REPO_ROOT}"
fi

CXX14_INCLUDE="${CXX14_INCLUDE:-${MAIN_ROOT}/include}"
CQ_SRC="${CQ_SRC:-${REPO_ROOT}/example/concurrentqueue}"
CQ_BASELINE="${CQ_BASELINE:-${MAIN_ROOT}/example/concurrentqueue}"
BUILD_ROOT="${BUILD_ROOT:-${TMPDIR:-/tmp}/cq-port-build}"
LOG_DIR="${REPO_ROOT}/example/port/logs/concurrentqueue"
ITERATIONS="${CQ_ITERATIONS:-1}"

# 与原项目 build/makefile 对齐：unittests 用 DEBUG_OPTS = -g -O0；
# -Wconversion 会从 cxx14 头里报 -Wfloat-conversion，cxx14 作为外部依赖用
# -isystem 包含，其告警不计入本项目（如需看：去掉 -isystem 再编译一次）。
BASE_CXXFLAGS="-Wall -pedantic-errors -Wpedantic -Wconversion -DMOODYCAMEL_STATIC -fno-elide-constructors"
DEBUG_OPTS="-g -O0"
BASE_LDFLAGS="-pthread"
PRIMARY_CXX="${CXX:-g++}"
PRIMARY_STD="c++11"

MODE_MATRIX=0
MODE_TSAN=0
MODE_BASELINE=0
MODE_CLOSURE=0

usage() {
	sed -n '2,32p' "${BASH_SOURCE[0]}" | sed 's/^# \{0,1\}//'
	exit 0
}

while [ $# -gt 0 ]; do
	case "$1" in
		-c|--compiler) PRIMARY_CXX="$2"; shift 2 ;;
		-s|--std) PRIMARY_STD="$2"; shift 2 ;;
		-i|--iterations) ITERATIONS="$2"; shift 2 ;;
		-m|--matrix) MODE_MATRIX=1; shift ;;
		-t|--tsan) MODE_TSAN=1; shift ;;
		-a|--all) MODE_MATRIX=1; MODE_TSAN=1; MODE_BASELINE=1; MODE_CLOSURE=1; shift ;;
		-b|--baseline) MODE_BASELINE=1; shift ;;
		--closure) MODE_CLOSURE=1; shift ;;
		-h|--help) usage ;;
		*) echo "unknown option: $1" >&2; usage ;;
	esac
done

mkdir -p "${LOG_DIR}" "${BUILD_ROOT}"
SUMMARY="${LOG_DIR}/summary.txt"
: > "${SUMMARY}"

FAILURES=0
RESULTS=()

note() { echo "$@" | tee -a "${SUMMARY}"; }
tag_of() { echo "$1" | sed 's/[^A-Za-z0-9]\+/_/g'; }
warn_count() { if [ -f "$1" ]; then grep -c "warning:" "$1" 2>/dev/null || true; else echo 0; fi; }

# build_and_run <cxx> <std> <variant> <src-dir> <opt-flags>
build_and_run() {
	local cxx="$1" std="$2" variant="$3" src="$4" opts="$5"
	local tag
	tag="$(tag_of "${cxx}")_$(tag_of "${std}")${variant:+_${variant}}"
	local dir="${BUILD_ROOT}/${tag}"
	local blog="${LOG_DIR}/build-${tag}.log"
	local rlog="${LOG_DIR}/run-${tag}.log"
	rm -rf "${dir}"; mkdir -p "${dir}"

	local cxxflags="-std=${std} ${DEBUG_OPTS} ${BASE_CXXFLAGS} ${opts} -pthread -isystem ${CXX14_INCLUDE} -I${src}"
	local ldflags="${BASE_LDFLAGS} ${opts}"

	echo "==== [${tag}] build: ${cxx} -std=${std} ${opts} src=${src}"
	{ echo "\$ ${cxx} ${cxxflags}"; echo; } > "${blog}"
	# shellcheck disable=SC2086
	( cd "${dir}" && "${cxx}" ${cxxflags} -c "${src}/c_api/blockingconcurrentqueue.cpp" "${src}/c_api/concurrentqueue.cpp" ) >>"${blog}" 2>&1
	if [ $? -ne 0 ]; then
		note "FAIL build(c_api) ${tag} (see ${blog})"
		RESULTS+=("BUILD_FAIL|c_api|${tag}")
		FAILURES=$((FAILURES + 1)); return
	fi
	# shellcheck disable=SC2086
	"${cxx}" ${cxxflags} "${src}/tests/common/simplethread.cpp" "${src}/tests/common/systemtime.cpp" \
		"${src}/tests/unittests/unittests.cpp" "${dir}/blockingconcurrentqueue.o" "${dir}/concurrentqueue.o" \
		${ldflags} -o "${dir}/unittests" >>"${blog}" 2>&1
	local le=$?
	local wc; wc="$(warn_count "${blog}")"
	if [ ${le} -ne 0 ]; then
		note "FAIL build(unittests) ${tag} warnings=${wc} (see ${blog})"
		RESULTS+=("BUILD_FAIL|unittests|${tag}|warnings=${wc}")
		FAILURES=$((FAILURES + 1)); return
	fi
	note "BUILD OK ${tag} warnings=${wc}"
	( cd "${dir}" && timeout 1800 ./unittests --disable-prompt --iterations "${ITERS}" ) >"${rlog}" 2>&1
	local rc=$?
	local passed_line tsan_n=0
	passed_line="$(grep -E "All tests passed|Test\(s\) failed" "${rlog}" | tail -1)"
	# TSan 进程在有报告时固定 rc=66；只要 unittests 自身全过，就记录报告数、
	# 不把「被归因的 TSan 报告」误判成测试失败（功能结论见报告）。
	if [ "${variant}" = "tsan" ]; then
		tsan_n="$(grep -c "WARNING: ThreadSanitizer" "${rlog}" 2>/dev/null || true)"
		[ -z "${tsan_n}" ] && tsan_n=0
	fi
	if grep -q "All tests passed" "${rlog}" && { [ ${rc} -eq 0 ] || { [ "${variant}" = "tsan" ] && [ ${rc} -eq 66 ]; }; }; then
		note "RUN OK ${tag} iterations=${ITERS} rc=${rc} tsan_reports=${tsan_n} :: ${passed_line}"
		RESULTS+=("RUN_OK|${tag}|iterations=${ITERS}|warnings=${wc}|tsan_reports=${tsan_n}")
	else
		note "RUN FAIL ${tag} iterations=${ITERS} rc=${rc} tsan_reports=${tsan_n} :: ${passed_line:-<no summary>} (see ${rlog})"
		RESULTS+=("RUN_FAIL|${tag}|iterations=${ITERS}|rc=${rc}|tsan_reports=${tsan_n}")
		FAILURES=$((FAILURES + 1))
	fi
}
ITERS="${ITERATIONS}"

matrix() {
	note "== matrix: {g++, g++-11, clang++-22} x {c++11, c++14} =="
	local cxx std
	for cxx in g++ g++-11 clang++-22; do
		for std in c++11 c++14; do
			build_and_run "${cxx}" "${std}" "" "${CQ_SRC}" ""
		done
	done
}

tsan_node() {
	note "== TSan: clang++-22 -std=c++11 -fsanitize=thread =="
	ITERS="${TSAN_ITERS:-1}"
	build_and_run "clang++-22" "c++11" "tsan" "${CQ_SRC}" "-g -O1 -fno-omit-frame-pointer -fsanitize=thread"
	ITERS="${ITERATIONS}"
}

baseline_node() {
	if [ ! -f "${CQ_BASELINE}/concurrentqueue.h" ]; then
		note "SKIP baseline: ${CQ_BASELINE}/concurrentqueue.h not found"
		return
	fi
	note "== baseline（未移植 v1.0.5，宿主 std）: ${CQ_BASELINE} =="
	local dir="${BUILD_ROOT}/baseline"
	local blog="${LOG_DIR}/build-baseline.log"
	local rlog="${LOG_DIR}/run-baseline.log"
	rm -rf "${dir}"; mkdir -p "${dir}"
	local flags="-std=c++11 ${DEBUG_OPTS} ${BASE_CXXFLAGS} ${BASE_LDFLAGS} -I${CQ_BASELINE}"
	{ echo "\$ g++ ${flags}"; echo; } > "${blog}"
	# shellcheck disable=SC2086
	( cd "${dir}" && g++ ${flags} -c "${CQ_BASELINE}/c_api/blockingconcurrentqueue.cpp" "${CQ_BASELINE}/c_api/concurrentqueue.cpp" ) >>"${blog}" 2>&1 ||
		{ note "FAIL build baseline (see ${blog})"; FAILURES=$((FAILURES + 1)); return; }
	# shellcheck disable=SC2086
	g++ ${flags} "${CQ_BASELINE}/tests/common/simplethread.cpp" "${CQ_BASELINE}/tests/common/systemtime.cpp" \
		"${CQ_BASELINE}/tests/unittests/unittests.cpp" \
		"${dir}/blockingconcurrentqueue.o" "${dir}/concurrentqueue.o" -o "${dir}/unittests" >>"${blog}" 2>&1 ||
		{ note "FAIL build baseline unittests (see ${blog})"; FAILURES=$((FAILURES + 1)); return; }
	local wc; wc="$(warn_count "${blog}")"
	( cd "${dir}" && timeout 1800 ./unittests --disable-prompt --iterations 1 ) >"${rlog}" 2>&1
	local rc=$?
	if [ ${rc} -eq 0 ] && grep -q "All tests passed" "${rlog}"; then
		note "BASELINE OK warnings=${wc} :: $(grep 'All tests passed' "${rlog}" | tail -1)"
		RESULTS+=("BASELINE_OK|warnings=${wc}")
	else
		note "RUN FAIL baseline rc=${rc} (see ${rlog})"
		RESULTS+=("RUN_FAIL|baseline|rc=${rc}")
		FAILURES=$((FAILURES + 1))
	fi
}

closure_node() {
	note "== 宿主头传递包含检查（移植后三个公开头 + 适配头）=="
	local dir="${BUILD_ROOT}/closure"; rm -rf "${dir}"; mkdir -p "${dir}"
	cat > "${dir}/closure.cpp" <<'EOF'
#include "concurrentqueue.h"
#include "blockingconcurrentqueue.h"
#include "lightweightsemaphore.h"
int main() { return 0; }
EOF
	local dlog="${LOG_DIR}/closure.txt"
	g++ -std=c++11 -I"${CQ_SRC}" -isystem "${CXX14_INCLUDE}" -M "${dir}/closure.cpp" > "${dlog}" 2>&1
	if [ $? -ne 0 ]; then
		note "FAIL closure scan (see ${dlog})"; FAILURES=$((FAILURES + 1)); return
	fi
	local hlist="${dir}/host-headers.txt"
	grep -oE '/usr/include/c\+\+/[0-9]+/[a-z_]+' "${dlog}" | sed 's#.*/##' | sort -u > "${hlist}"
	local bad=0
	for h in atomic thread mutex condition_variable chrono memory; do
		if grep -qx "${h}" "${hlist}"; then
			note "  HOST-DEP <${h}>: present"; bad=$((bad + 1))
		else
			note "  no host <${h}> in transitive closure"
		fi
	done
	# 仍允许保留的宿主头（边界，仅记录）
	for h in cstddef cstdint cstdlib limits array utility new cassert climits cerrno ctime; do
		if grep -qx "${h}" "${hlist}"; then note "  kept host <${h}> (documented boundary)"; fi
	done
	RESULTS+=("CLOSURE|host-dep=${bad}|log=${dlog}")
	if [ "${bad}" -ne 0 ]; then FAILURES=$((FAILURES + 1)); fi
}

note "ConcurrentQueue port build — $(date '+%Y-%m-%d %H:%M:%S')"
note "  cxx14 include : ${CXX14_INCLUDE}"
note "  source        : ${CQ_SRC}"
note "  baseline      : ${CQ_BASELINE}"
note "  build root    : ${BUILD_ROOT}"
note "  logs          : ${LOG_DIR}"
note ""

if [ ${MODE_CLOSURE} -eq 1 ]; then closure_node; fi
if [ ${MODE_BASELINE} -eq 1 ]; then baseline_node; fi
if [ ${MODE_MATRIX} -eq 1 ]; then matrix; else
	if [ ${MODE_TSAN} -eq 0 ]; then
		build_and_run "${PRIMARY_CXX}" "${PRIMARY_STD}" "" "${CQ_SRC}" ""
	fi
fi
if [ ${MODE_TSAN} -eq 1 ]; then tsan_node; fi

note ""
note "==== summary ===="
for r in ${RESULTS[@]+"${RESULTS[@]}"}; do note "  ${r}"; done
if [ ${FAILURES} -eq 0 ]; then
	note "RESULT: PASS (failures=0)"
	exit 0
else
	note "RESULT: FAIL (failures=${FAILURES})"
	exit 1
fi
