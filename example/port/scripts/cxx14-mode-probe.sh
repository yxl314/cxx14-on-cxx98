#!/usr/bin/env bash
# ===========================================================================
# cxx14-mode-probe.sh —— C++14 模式自证：编译并运行 cxx14-mode-probe.cpp
#
# 验证目标：「消费方继续用 -std=c++14 编译」时，本库公开面
# （<cxx14/cxx14.hpp> + 17 个公开模块典型用法）在
#   <cc> -std=c++14 -Wall -Wextra -pedantic
# 下 0 error，并统计 warning（默认目标 0；--strict 时 warning>0 即失败）。
#
# 用法：
#   cxx14-mode-probe.sh [选项]
#   --compilers LIST   逗号分隔 name:path，默认 "gcc15:g++,gcc11:g++-11,clang22:clang++"
#   --bits LIST        空格分隔位数列表，默认 "64 32"
#   --include DIR      本库 include（默认 $CXX14_INCLUDE）
#   --strict           warning>0 视为失败（退出码 1）
#   --no-run           只编译不运行
#   --no-32            跳过 32 位（等价 --bits 64）
#
# 退出码：0 全部可运行组合 PASS；1 有 FAIL（编译/运行/严格模式告警）；2 用法/环境错误
# ===========================================================================

SCRIPT_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
# shellcheck source=lib-common.sh
source "${SCRIPT_DIR}/lib-common.sh"

COMPILERS="gcc15:g++,gcc11:g++-11,clang22:clang++"
BITS_LIST="64 32"
STRICT=0
DO_RUN=1

while (($#)); do
	case "$1" in
	--compilers) COMPILERS=${2:?--compilers 需要参数}; shift 2 ;;
	--bits) BITS_LIST=${2:?--bits 需要参数}; shift 2 ;;
	--include) CXX14_INCLUDE=${2:?--include 需要参数}; shift 2 ;;
	--strict) STRICT=1; shift ;;
	--no-run) DO_RUN=0; shift ;;
	--no-32) BITS_LIST="64"; shift ;;
	-h | --help) sed -n '2,25p' "${BASH_SOURCE[0]}" | sed 's/^# \{0,1\}//'; exit 0 ;;
	*) die "未知选项: $1" ;;
	esac
done

require_file "${SCRIPT_DIR}/cxx14-mode-probe.cpp"
require_dir "$CXX14_INCLUDE"

mkdir -p "$PORT_LOGS_DIR"
STAMP=$(date '+%Y%m%d-%H%M%S')
WORK="${PORT_BUILD_ROOT}/cxx14-probe-${STAMP}"
mkdir -p "$WORK"
LOG_FILE="${PORT_LOGS_DIR}/cxx14-mode-probe-${STAMP}.log"
exec > >(tee -a "$LOG_FILE") 2>&1

log "== cxx14-mode-probe"
log "   include = ${CXX14_INCLUDE}"
log "   probe   = ${SCRIPT_DIR}/cxx14-mode-probe.cpp"
log "   work    = ${WORK}"
log "   $(grep -m1 'CXX14_VERSION_MAJOR\|VERSION_STRING' "${CXX14_INCLUDE}/cxx14/version.hpp" | tr -s ' ')"
log "   git     = $(git -C "$WT_ROOT" rev-parse --short HEAD 2>/dev/null || echo '?') (worktree $(git -C "$WT_ROOT" branch --show-current 2>/dev/null || echo '?'))"
log ""

PASS=0
FAIL=0
BLOCKED=0
declare -a ROWS=()

IFS=',' read -r -a CC_ENTRIES <<<"$COMPILERS"
for entry in "${CC_ENTRIES[@]}"; do
	name=${entry%%:*}
	cc=${entry#*:}
	if ! command -v "$cc" >/dev/null 2>&1; then
		log "[BLOCKED] ${name} (${cc}): 编译器不存在"
		ROWS+=("| ${name} | ${cc} | - | BLOCKED | - | - | - |")
		BLOCKED=$((BLOCKED + 1))
		continue
	fi
	for bits in $BITS_LIST; do
		bitsflag=""
		if ((bits == 32)); then bitsflag="-m32"; fi
		reason_file="${WORK}/cap-${name}-${bits}.log"
		if ! capability_probe "$cc" "c++14" "$bitsflag" "$reason_file"; then
			reason=$(grep -m1 'first_error' -A2 "$reason_file" | tail -n +2 | tr '\n' ' ' | sed 's/  */ /g')
			log "[BLOCKED] ${name}/${bits}bit: 环境不支持（${reason:-探测失败}）"
			ROWS+=("| ${name} | ${cc} | ${bits}bit | BLOCKED | - | - | - |")
			BLOCKED=$((BLOCKED + 1))
			continue
		fi

		bin="${WORK}/probe-${name}-${bits}"
		out="${WORK}/compile-${name}-${bits}.log"
		start=$(date +%s)
		cc_rc=0
		"$cc" -std=c++14 -Wall -Wextra -pedantic -pthread ${bitsflag} \
			-I"$CXX14_INCLUDE" "${SCRIPT_DIR}/cxx14-mode-probe.cpp" \
			-o "$bin" >"$out" 2>&1 || cc_rc=$?
		elapsed=$(($(date +%s) - start))
		warns=$(count_warnings "$out")
		errs=$(count_errors "$out")
		warn_classes=$(grep -oE '\[-W[a-zA-Z0-9=_-]+\]' "$out" | sort | uniq -c | sed 's/^ *//' | tr '\n' ';') || true

		status="PASS"
		run_info="-"
		if ((cc_rc != 0 || errs > 0)); then
			status="COMPILE_FAIL"
		else
			# 记录告警位置（去重，最多 10 条）
			if ((warns > 0)); then
				sed 's/^/        /' "$out" | head -60 || true
				log "        warning 分布: ${warn_classes}"
			fi
			if ((DO_RUN == 1)); then
				run_out="${WORK}/run-${name}-${bits}.log"
				run_rc=0
				"$bin" >"$run_out" 2>&1 || run_rc=$?
				run_info=$(grep -o '[0-9]* checks, [0-9]* failures' "$run_out" | tail -1) || true
				if ((run_rc != 0)); then
					status="RUN_FAIL"
					sed 's/^/        /' "$run_out" | grep -E 'FAIL|failures' | head -20
				fi
			fi
		fi

		# strict：warning>0 视为失败
		if [[ $status == PASS && $STRICT == 1 && $warns -gt 0 ]]; then
			status="WARN_FAIL"
		fi

		if [[ $status == PASS ]]; then PASS=$((PASS + 1)); else FAIL=$((FAIL + 1)); fi
		log "[${status}] ${name}/${bits}bit  warnings=${warns} errors=${errs} ${run_info} ${elapsed}s"
		ROWS+=("| ${name} | ${cc} | ${bits}bit | ${status} | ${warns} | ${errs} | ${run_info} |")
	done
done

log ""
log "| 编译器 | 路径 | 位数 | 结果 | warnings | errors | 运行期自检 |"
log "|---|---|---|---|---|---|---|"
for r in "${ROWS[@]}"; do log "$r"; done
log ""
log "汇总: PASS=${PASS} FAIL=${FAIL} BLOCKED=${BLOCKED}"
log "RESULT: probe status=$([[ $FAIL -eq 0 ]] && echo OK || echo FAIL) pass=${PASS} fail=${FAIL} blocked=${BLOCKED} log=$(basename "$LOG_FILE")"

((FAIL == 0)) || exit 1
exit 0
