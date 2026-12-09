#!/usr/bin/env bash
# ===========================================================================
# _matrix/canary/lib-common.sh —— canary 脚本公共函数（只允许被 source）
#
# 布局（主仓内，不依赖 _wt/example-port 分支）：
#   <repo>/_matrix/run_canary.sh            统一入口（编排 + 统一摘要行）
#   <repo>/_matrix/canary/                  本目录（脚本/补丁/最小复现/README）
#   <repo>/example/cpp-sort/                只读基线（gitignore，pin 1.17.3）
#   <repo>/example/concurrentqueue/         只读基线（gitignore，pin v1.0.5）
#   <repo>/include/                         本库 cxx14 公开头（-I / -isystem 目标）
#
# 可覆盖的环境变量：
#   CANARY_WORK_ROOT   构建/工作根（默认 mktemp -d ${TMPDIR:-/tmp}/cxx14-canary-XXXX）
#   CANARY_JOBS        并行度（默认 min(nproc, 4)；-j/--jobs 覆盖）
#   CXX14_INCLUDE      本库 include（默认 <repo>/include）
#   CANARY_LOG_DIR     日志额外落盘目录（默认工作目录内 logs/）
# ===========================================================================

# 只允许被 source，不单独执行
if [[ "${BASH_SOURCE[0]}" == "${0}" ]]; then
	echo "lib-common.sh 是库文件，请由 run_canary.sh / 其它脚本 source 使用" >&2
	exit 2
fi

set -euo pipefail

CANARY_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
REPO_ROOT=$(cd "${CANARY_DIR}/../.." && pwd)

CANARY_INCLUDE="${CXX14_INCLUDE:-${REPO_ROOT}/include}"
CANARY_PATCHES_DIR="${CANARY_DIR}/patches"
CANARY_BASELINE_CPPSORT="${REPO_ROOT}/example/cpp-sort"
CANARY_BASELINE_CQ="${REPO_ROOT}/example/concurrentqueue"

# 基线 pin（与 example/port/README.md 记录一致；fetch-baselines.sh 使用）
CANARY_CPPSORT_TAG="1.17.3"
CANARY_CPPSORT_COMMIT="54a0587bb87d5345a94b207479ee8e5e026d9966"
CANARY_CPPSORT_URL="https://github.com/Morwenn/cpp-sort.git"
CANARY_CQ_TAG="v1.0.5"
CANARY_CQ_COMMIT="9afb99746f0f5fc94ac8aef737053ae0481ba8d1"
CANARY_CQ_URL="https://github.com/cameron314/concurrentqueue.git"

# 期望计数（漂移即 FAIL，不允许静默通过）
CANARY_CPPSORT_EXPECTED_TESTS=1356
CANARY_CQ_EXPECTED_TESTS=45

if [[ -z "${CANARY_JOBS:-}" ]]; then
	_nproc=$(getconf _NPROCESSORS_ONLN 2>/dev/null || nproc 2>/dev/null || echo 2)
	if ((_nproc > 4)); then _nproc=4; fi
	CANARY_JOBS="${_nproc}"
	unset _nproc
fi

# --- 基础日志 --------------------------------------------------------------
canary_log() { printf '%s %s\n' "$(date '+%Y-%m-%d %H:%M:%S')" "$*"; }
canary_info() { printf '     %s\n' "$*"; }
canary_die() {
	canary_log "ERROR: $*" >&2
	exit 2
}
canary_require_cmd() {
	local c=$1 what=${2:-}
	if ! command -v "$c" >/dev/null 2>&1; then
		canary_die "缺少命令: ${c}${what:+（${what}）}"
	fi
}
canary_require_dir() { [[ -d $1 ]] || canary_die "目录不存在: $1"; }
canary_require_file() { [[ -f $1 ]] || canary_die "文件不存在: $1"; }

# 统计日志里 `: warning:` 行数；$2 可选过滤（路径片段）
canary_count_warnings() {
	local file=$1 filter=${2:-}
	[[ -f $file ]] || {
		echo 0
		return
	}
	if [[ -n $filter ]]; then
		grep -E ': warning:' "$file" 2>/dev/null | grep -F -- "$filter" | wc -l | tr -d ' ' || true
	else
		grep -cE ': warning:' "$file" 2>/dev/null || true
	fi
}

canary_count_errors() {
	local file=$1
	[[ -f $file ]] || {
		echo 0
		return
	}
	grep -cE ': error:' "$file" 2>/dev/null || true
}

# 统计不属于 $2 路径片段的 `: warning:` 行数（把第三方上游测试自身告警单列）
canary_count_warnings_not() {
	local file=$1 path=${2:-}
	[[ -f $file ]] || {
		echo 0
		return
	}
	if [[ -z $path ]]; then
		canary_count_warnings "$file"
		return
	fi
	grep -E ': warning:' "$file" 2>/dev/null | grep -vF -- "$path" | wc -l | tr -d ' ' || true
}

# 规范化日志中的绝对路径（便于跨机器对比）：$1 日志 $2 被替换根
canary_sanitize_log() {
	local file=$1 root=${2:-}
	[[ -f $file ]] || return 0
	if [[ -n $root ]]; then
		sed -i "s|${root}|<WORK>|g" "$file" 2>/dev/null || true
	fi
}

# 机器可读结果行：RESULT|project|compiler|std|cfg|status|lib_warns|src_warns|passed|failed|elapsed
canary_emit_result() {
	printf 'RESULT|%s|%s|%s|%s|%s|%s|%s|%s|%s|%s\n' "$@"
}

# 编译器解析：名字不存在时返回 1；额外处理常见别名
canary_resolve_cxx() {
	local name=$1
	if command -v "$name" >/dev/null 2>&1; then
		command -v "$name"
		return 0
	fi
	case "$name" in
	clang++-22) command -v clang++ 2>/dev/null && return 0 ;;
	g++-11) command -v g++ 2>/dev/null && return 0 ;;
	esac
	return 1
}

# 判断编译器是否为 GNU（用于 A4 版本条件）
canary_is_gcc() {
	local cxx=$1
	"$cxx" --version 2>/dev/null | head -1 | grep -qi "gcc\|g++\|GNU" && ! "$cxx" --version 2>/dev/null | head -1 | grep -qi "clang"
}

canary_gcc_major() {
	local cxx=$1
	"$cxx" -dumpversion 2>/dev/null | cut -d. -f1 | tr -cd '0-9'
}
