#!/usr/bin/env bash
# ===========================================================================
# lib-common.sh —— example/port 可复现脚本的公共函数（被其它脚本 source）
#
# 目标：把「主仓基线 / worktree / 本库 include / 日志目录」的定位固化，避免各
# 脚本各自硬编码路径。全部路径都来自 git 与相对位置推导，可整目录搬走。
#
# 布局（`_wt/example-port` = 分支 example/port 的 worktree）：
#   MAIN_ROOT/example/<proj>             只读基线（tag/commit 固定，gitignore）
#   WT_ROOT/example/<proj>               移植副本（被移植任务修改）
#   WT_ROOT/example/port/{scripts,logs,reports,patches}
#   MAIN_ROOT/include                   本库 cxx14 公开头（-I 目标）
#
# 可覆盖的环境变量：
#   CXX14_INCLUDE   本库 include 目录（默认 $MAIN_ROOT/include）
#   PORT_BUILD_ROOT 构建目录根（默认 /tmp/cxx14-port-build）
#   PORT_JOBS       并行度（默认 nproc）
# ===========================================================================

# 只允许被 source，不单独执行
if [[ "${BASH_SOURCE[0]}" == "${0}" ]]; then
	echo "lib-common.sh 是库文件，请由其它脚本 source 使用" >&2
	exit 2
fi

set -euo pipefail

# --- 路径推导 --------------------------------------------------------------
PORT_SCRIPTS_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
PORT_DIR=$(cd "$PORT_SCRIPTS_DIR/.." && pwd)
WT_ROOT=$(git -C "$PORT_SCRIPTS_DIR" rev-parse --show-toplevel 2>/dev/null || true)
if [[ -z "${WT_ROOT}" ]]; then
	echo "lib-common: 无法从 ${PORT_SCRIPTS_DIR} 推导 worktree 根（不在 git 仓库内？）" >&2
	exit 2
fi
GIT_COMMON_DIR=$(git -C "$PORT_SCRIPTS_DIR" rev-parse --path-format=absolute --git-common-dir 2>/dev/null || true)
if [[ -z "${GIT_COMMON_DIR}" ]]; then
	echo "lib-common: 无法推导 git common dir" >&2
	exit 2
fi
MAIN_ROOT=$(cd "$(dirname "${GIT_COMMON_DIR}")" && pwd)

PORT_LOGS_DIR="${PORT_DIR}/logs"
PORT_PATCHES_DIR="${PORT_DIR}/patches"
PORT_REPORTS_DIR="${PORT_DIR}/reports"

CXX14_INCLUDE="${CXX14_INCLUDE:-${MAIN_ROOT}/include}"
PORT_BUILD_ROOT="${PORT_BUILD_ROOT:-/tmp/cxx14-port-build}"
PORT_JOBS="${PORT_JOBS:-$(nproc 2>/dev/null || echo 4)}"
mkdir -p "$PORT_BUILD_ROOT" "$PORT_LOGS_DIR" 2>/dev/null || true

# 项目 → 基线目录（主工作树，只读）
baseline_dir() {
	local proj=$1
	echo "${MAIN_ROOT}/example/${proj}"
}

# 项目 → 移植副本目录（worktree）
ported_dir() {
	local proj=$1
	echo "${WT_ROOT}/example/${proj}"
}

# --- 基础工具 --------------------------------------------------------------
log() { printf '%s %s\n' "$(date '+%Y-%m-%d %H:%M:%S')" "$*"; }

die() {
	log "ERROR: $*" >&2
	exit 1
}

require_dir() {
	[[ -d $1 ]] || die "目录不存在: $1"
}

require_file() {
	[[ -f $1 ]] || die "文件不存在: $1"
}

# 312 → "5m12s"
fmt_elapsed() {
	local s=$1
	if ((s >= 3600)); then printf '%dh%02dm%02ds' $((s / 3600)) $(((s % 3600) / 60)) $((s % 60));
	elif ((s >= 60)); then printf '%dm%02ds' $((s / 60)) $((s % 60));
	else printf '%ds' "$s"; fi
}

# 统计日志里 `warning:` 行数；$2 可选：只统计包含该路径片段的告警行
count_warnings() {
	local file=$1 filter=${2:-}
	[[ -f $file ]] || { echo 0; return; }
	if [[ -n $filter ]]; then
		grep -E ': warning:' "$file" | grep -F "$filter" | wc -l | tr -d ' '
	else
		grep -cE ': warning:' "$file" || true
	fi
}

# 统计 `error:` 行数
count_errors() {
	local file=$1
	[[ -f $file ]] || { echo 0; return; }
	grep -cE ': error:' "$file" || true
}

# 规范化日志中的绝对路径：把 /tmp/... 的本次构建目录替换成 <WORK>，便于对比
sanitize_log() {
	local file=$1 root=${2:-${PORT_BUILD_ROOT}}
	[[ -f $file ]] || return 0
	sed -i "s|${root}|<WORK>|g" "$file" 2>/dev/null || true
}

# 机器可读结果行：RESULT|project|compiler|cfg|bits|status|warnings|dep_warnings|tests_passed|tests_failed|elapsed_s
emit_result() {
	# 参数：project compiler cfg bits status warnings depwarn passed failed elapsed
	printf 'RESULT|%s|%s|%s|%s|%s|%s|%s|%s|%s|%s\n' "$@"
}

# 能力探测：给定编译器路径、-std、-m32 标志，能否编译并链接一个空 TU
# 成功返回 0；失败返回 1，失败原因写入 $2 指定的文件（可选）
capability_probe() {
	local cc=$1 std=$2 bitsflag=${3:-} reason_file=${4:-}
	local tmpd
	tmpd=$(mktemp -d)
	local src="${tmpd}/probe.cpp"
	cat >"$src" <<'EOF'
#include <cstdio>
#include <thread>
#include <atomic>
int main()
{
	std::atomic<int> v(0);
	std::thread t([&v]() { v.fetch_add(1); });
	t.join();
	return v.load() == 1 ? 0 : 1;
}
EOF
	local out="${tmpd}/probe.log"
	if "$cc" -std="$std" ${bitsflag} -pthread -Wall -Wextra "$src" -o "${tmpd}/probe" >"$out" 2>&1; then
		rm -rf "$tmpd"
		return 0
	fi
	if [[ -n $reason_file ]]; then
		{
			echo "compiler: $cc -std=$std ${bitsflag}"
			echo "reason: $(grep -m1 -E 'fatal error:|error:|cannot find|not found' "$out" | sed 's/^[^ ]*: //' | cut -c1-140)"
		} >"$reason_file"
	fi
	rm -rf "$tmpd"
	return 1
}

# 项目名合法性检查
validate_project() {
	case "$1" in
	cpp-sort | concurrentqueue) ;;
	*) die "未知项目 '$1'（支持 cpp-sort / concurrentqueue）" ;;
	esac
}

# Unicode/空格友好的路径存在性提示（仅用于错误信息）
describe_missing() {
	[[ -e $1 ]] || echo "（缺失：$1）"
}
