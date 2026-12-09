#!/usr/bin/env bash
# ===========================================================================
# _matrix/run_canary.sh —— 真实项目 canary（发布前验收）
#
# 用两个真实、成熟的开源库验证「cxx14_on_cxx98 公开头可被当作 std 设施的直接
# 替代，消费方仍用 C++14/C++11 编译」：
#
#   * cpp-sort 1.17.3（C++14，Catch2 全量测试 1356 项）
#   * moodycamel::ConcurrentQueue v1.0.5（C++11，unittests 45 项 × 6 组合矩阵）
#   * A4 回归锚点：GCC 14/15 -O2 下 atomic load 包装 -Wstringop-overflow 误报
#     （最小复现见 canary/repro/a4_atomic_load_overflow.cpp）
#
# 基线资产（pin 的 tag/commit，gitignore 不入库）：
#   example/cpp-sort/、example/concurrentqueue/
# 缺失时：本地用 _matrix/canary/fetch-baselines.sh 拉取（不新增 vendor 入库）；
#         拉不到则打印 SKIP 原因，绝不假 PASS。
#
# 迁移来源：worktree `_wt/example-port/example/port/`（未合入 main 的移植验证
# 分支）的脚本/补丁/最小复现，本目录不做 git 分支合并依赖。
#
# 用法：
#   _matrix/run_canary.sh [选项]
#     --jobs N            并行度（默认 min(nproc,4)）
#     --work DIR          工作目录（默认 mktemp -d ${TMPDIR:-/tmp}/cxx14-canary-XXXX）
#     --keep              成功时也保留工作目录
#     --no-cpp-sort       跳过 cpp-sort
#     --no-cq             跳过 ConcurrentQueue
#     --with-tsan         CQ 额外跑一次 clang/gcc TSan 组合（可选，慢）
#     --no-network-check  跳过网络预检（cpp-sort 依赖 Catch2/RapidCheck 需联网）
#     --expected-cpp-sort N  期望 ctest 用例数（默认 1356）
#     --expected-cq N        期望 unittests 用例数（默认 45）
#
# 统一摘要（stdout）：
#   CANARY cpp-sort: PASS 1356/1356 warns=0
#   CANARY cq: PASS 45/45 warns=0 combos=6/6
#   CANARY a4: PASS gcc15 -O2 warnings=0
#   CANARY SUMMARY: PASS|SKIP|FAIL（+原因）
#
# 退出码：0 全部 PASS；1 任一 FAIL（真实缺陷即非 0）；2 环境不足 SKIP
#
# 约束：只读 example/<proj>/ 基线；所有构建在 --work 临时目录；不写仓库
#       build 产物；不新增第三方源码入库（补丁/脚本除外）。
# ===========================================================================

SCRIPT_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
# shellcheck source=canary/lib-common.sh
source "${SCRIPT_DIR}/canary/lib-common.sh"

WORK=""
KEEP=0
RUN_CPPSORT=1
RUN_CQ=1
WITH_TSAN=0
NETWORK_CHECK=1
EXPECTED_CPPSORT=$CANARY_CPPSORT_EXPECTED_TESTS
EXPECTED_CQ=$CANARY_CQ_EXPECTED_TESTS

usage() {
	sed -n '2,50p' "${BASH_SOURCE[0]}" | sed 's/^# \{0,1\}//'
	exit "${1:-0}"
}

while (($#)); do
	case "$1" in
	--jobs) CANARY_JOBS=${2:?--jobs 需要参数}; shift 2 ;;
	--work) WORK=${2:?--work 需要参数}; shift 2 ;;
	--keep) KEEP=1; shift ;;
	--no-cpp-sort) RUN_CPPSORT=0; shift ;;
	--no-cq) RUN_CQ=0; shift ;;
	--with-tsan) WITH_TSAN=1; shift ;;
	--no-network-check) NETWORK_CHECK=0; shift ;;
	--expected-cpp-sort) EXPECTED_CPPSORT=${2:?}; shift 2 ;;
	--expected-cq) EXPECTED_CQ=${2:?}; shift 2 ;;
	-h | --help) usage 0 ;;
	*) echo "未知选项: $1" >&2; usage 2 ;;
	esac
done

# ---------------------------------------------------------------------------
# 工作目录与全局日志
# ---------------------------------------------------------------------------
if [[ -z $WORK ]]; then
	WORK=$(mktemp -d "${TMPDIR:-/tmp}/cxx14-canary-XXXXXX")
else
	mkdir -p "$WORK"
	if [[ -n $(ls -A "$WORK" 2>/dev/null) ]]; then
		canary_die "--work 目录非空: ${WORK}（canary 要求干净目录，避免与旧产物混淆）"
	fi
fi
WORK=$(cd "$WORK" && pwd)
LOGS_DIR="${WORK}/logs"
RESULTS_TSV="${WORK}/results.tsv"
mkdir -p "$LOGS_DIR"
: >"$RESULTS_TSV"

if [[ -n ${CANARY_LOG_DIR:-} ]]; then
	mkdir -p "$CANARY_LOG_DIR"
	LOGS_DIR="$CANARY_LOG_DIR"
	canary_info "日志目录（CANARY_LOG_DIR）: ${LOGS_DIR}"
fi

MAIN_LOG="${LOGS_DIR}/run_canary.log"
exec > >(tee "$MAIN_LOG") 2>&1

cleanup() {
	local rc=$?
	if ((KEEP == 0)) && ((rc == 0)); then
		rm -rf "$WORK"
	else
		canary_info "工作目录保留: ${WORK}（日志 ${MAIN_LOG}）"
	fi
}
trap cleanup EXIT

canary_log "== cxx14 canary（真实项目移植验收）"
canary_info "repo    = ${REPO_ROOT}"
canary_info "HEAD    = $(git -C "$REPO_ROOT" rev-parse --short HEAD 2>/dev/null || echo '?')"
canary_info "include = ${CANARY_INCLUDE}"
canary_info "work    = ${WORK}"
canary_info "jobs    = ${CANARY_JOBS}"
canary_info "date    = $(date '+%Y-%m-%d %H:%M:%S %z')"
for c in cmake ctest make patch rsync git g++; do canary_require_cmd "$c"; done
canary_require_dir "$CANARY_INCLUDE"
canary_require_file "${REPO_ROOT}/include/cxx14/cxx14.hpp"
g++ --version | head -1 | sed 's/^/     g++     = /'

# ---------------------------------------------------------------------------
# 状态记录
# ---------------------------------------------------------------------------
CPPSORT_STATUS="SKIP"
CPPSORT_REASON=""
CPPSORT_PASSED=0
CPPSORT_TOTAL=$EXPECTED_CPPSORT
CPPSORT_WARNS="-"
CPPSORT_LIB_WARNS=0
CQ_STATUS="SKIP"
CQ_REASON=""
CQ_PASSED=0
CQ_LIB_WARNS=0
CQ_COMBOS_PASS=0
CQ_COMBOS_SKIP=0
CQ_COMBOS_FAIL=0
CQ_COMBOS_TOTAL=6
A4_STATUS="SKIP"
A4_REASON=""
A4_DETAIL=""

# ---------------------------------------------------------------------------
# 步骤 1：cpp-sort（C++14 + Catch2 全量测试）
# ---------------------------------------------------------------------------
if ((RUN_CPPSORT == 1)); then
	canary_log ""
	canary_log "== [1/3] cpp-sort ${CANARY_CPPSORT_TAG}（${CANARY_CPPSORT_COMMIT:0:12}）"
	if [[ ! -f "${CANARY_BASELINE_CPPSORT}/CMakeLists.txt" ]]; then
		CPPSORT_STATUS="SKIP"
		CPPSORT_REASON="基线缺失 ${CANARY_BASELINE_CPPSORT}（gitignore，不入库；先跑 _matrix/canary/fetch-baselines.sh）"
		canary_log "SKIP cpp-sort: ${CPPSORT_REASON}"
	else
		network_ok=1
		if ((NETWORK_CHECK == 1)); then
			canary_info "网络预检（Catch2 3.10 / RapidCheck 依赖需联网拉取）…"
			if ! timeout 20 git ls-remote --exit-code "$CANARY_CPPSORT_URL" HEAD >/dev/null 2>&1; then
				network_ok=0
			fi
			if ((network_ok == 0)); then
				CPPSORT_STATUS="SKIP"
				CPPSORT_REASON="无网络：cpp-sort tests 依赖 Catch2 3.10/RapidCheck（DownloadProject 联网拉取）；离线环境请预热构建目录或跳过"
				canary_log "SKIP cpp-sort: ${CPPSORT_REASON}"
			fi
		fi
		if ((network_ok == 1)); then
			apply_rc=0
			bash "${CANARY_DIR}/apply-port.sh" cpp-sort --dest "${WORK}/ported-cpp-sort" \
				>"${LOGS_DIR}/cpp-sort-apply.log" 2>&1 || apply_rc=$?
			if ((apply_rc != 0)); then
				CPPSORT_STATUS="FAIL"
				CPPSORT_REASON="补丁应用失败（见 cpp-sort-apply.log）"
				canary_log "FAIL cpp-sort: ${CPPSORT_REASON}"
			else
				port_rc=0
				bash "${CANARY_DIR}/build-cpp-sort.sh" \
					--src "${WORK}/ported-cpp-sort/cpp-sort" \
					--build "${WORK}/build-cpp-sort" \
					--include "$CANARY_INCLUDE" \
					--jobs "$CANARY_JOBS" \
					--expected "$EXPECTED_CPPSORT" \
					--result-file "$RESULTS_TSV" \
					>"${LOGS_DIR}/cpp-sort-build.log" 2>&1 || port_rc=$?
				line=$(grep '^RESULT|cpp-sort|' "$RESULTS_TSV" | tail -1 || true)
				if ((port_rc == 0)) && [[ -n $line ]]; then
					CPPSORT_STATUS="PASS"
					CPPSORT_PASSED=$(echo "$line" | cut -d'|' -f9)
					CPPSORT_TOTAL=$(echo "$line" | awk -F'|' '{print $9+$10}')
					# warns = 移植消费方源码告警（判据）；本库头告警单列（已知边界）
					CPPSORT_WARNS=$(echo "$line" | awk -F'|' '{print $8}')
					CPPSORT_LIB_WARNS=$(echo "$line" | awk -F'|' '{print $7}')
					canary_info "result: ${line}"
				else
					CPPSORT_STATUS="FAIL"
					CPPSORT_REASON="构建/测试失败（见 cpp-sort-build.log）"
					canary_log "FAIL cpp-sort: ${CPPSORT_REASON}"
					grep -E '\[FAIL\]|CMake Error|: error:' "${LOGS_DIR}/cpp-sort-build.log" | head -10 | sed 's/^/        /' || true
				fi
			fi
		fi
	fi
fi

# ---------------------------------------------------------------------------
# 步骤 2：ConcurrentQueue（6 组合矩阵：{g++,g++-11,clang++-22} × {c++11,c++14}）
# ---------------------------------------------------------------------------
if ((RUN_CQ == 1)); then
	canary_log ""
	canary_log "== [2/3] ConcurrentQueue ${CANARY_CQ_TAG}（${CANARY_CQ_COMMIT:0:12}）"
	if [[ ! -f "${CANARY_BASELINE_CQ}/build/makefile" ]]; then
		CQ_STATUS="SKIP"
		CQ_REASON="基线缺失 ${CANARY_BASELINE_CQ}（gitignore，不入库；先跑 _matrix/canary/fetch-baselines.sh）"
		canary_log "SKIP cq: ${CQ_REASON}"
	else
		apply_rc=0
		bash "${CANARY_DIR}/apply-port.sh" concurrentqueue --dest "${WORK}/ported-cq" \
			>"${LOGS_DIR}/cq-apply.log" 2>&1 || apply_rc=$?
		if ((apply_rc != 0)); then
			CQ_STATUS="FAIL"
			CQ_REASON="补丁应用失败（见 cq-apply.log）"
			canary_log "FAIL cq: ${CQ_REASON}"
		else
			CQ_PORTED="${WORK}/ported-cq/concurrentqueue"
			CQ_RESULT="${WORK}/cq-results.tsv"
			: >"$CQ_RESULT"
			for cxx in g++ g++-11 clang++-22; do
				real_cxx=$(canary_resolve_cxx "$cxx") || {
					canary_log "SKIP combo ${cxx}: 编译器不可用（未安装 ${cxx}）"
					CQ_COMBOS_SKIP=$((CQ_COMBOS_SKIP + 2))
					continue
				}
				for std in c++11 c++14; do
					tag="${cxx}-${std}"
					canary_info "combo ${tag} …"
					wrk="${WORK}/cq-${cxx}-${std}"
					rc=0
					bash "${CANARY_DIR}/build-concurrentqueue.sh" \
						--src "$CQ_PORTED" --work "$wrk" \
						--include "$CANARY_INCLUDE" \
						--cxx "$cxx" --std "$std" --cfg Release \
						--jobs "$CANARY_JOBS" \
						--expected "$EXPECTED_CQ" \
						--result-file "$CQ_RESULT" \
						>"${LOGS_DIR}/cq-${tag}.log" 2>&1 || rc=$?
					if ((rc == 0)); then
						line=$(grep "^RESULT|concurrentqueue|${cxx}|${std}|" "$CQ_RESULT" | tail -1 || true)
						CQ_COMBOS_PASS=$((CQ_COMBOS_PASS + 1))
						lw=$(echo "$line" | awk -F'|' '{print $7}')
						((lw > CQ_LIB_WARNS)) && CQ_LIB_WARNS=$lw
						CQ_PASSED=$(echo "$line" | awk -F'|' '{print $9}')
						canary_info "[ OK ] ${tag}（${line}）"
					else
						CQ_COMBOS_FAIL=$((CQ_COMBOS_FAIL + 1))
						canary_log "   [FAIL] combo ${tag}（日志 cq-${tag}.log）"
					fi
				done
			done
			if ((CQ_COMBOS_FAIL > 0)); then
				CQ_STATUS="FAIL"
				CQ_REASON="${CQ_COMBOS_FAIL} 个组合失败（见 logs/cq-*.log）"
			elif ((CQ_COMBOS_PASS == 0)); then
				CQ_STATUS="SKIP"
				CQ_REASON="无可用的 {g++,g++-11,clang++-22} 编译器，矩阵未运行"
			elif ((CQ_LIB_WARNS > 0)); then
				CQ_STATUS="FAIL"
				CQ_REASON="本库头告警 ${CQ_LIB_WARNS} 条（必须 0；见 logs/cq-*.log）"
			else
				CQ_STATUS="PASS"
			fi
			# TSan（可选）：clang++-22 -std=c++11；不参与摘要必需项
			if ((WITH_TSAN == 1)); then
				if canary_resolve_cxx clang++-22 >/dev/null 2>&1; then
					canary_info "TSan 组合（clang++-22 -std=c++11 -fsanitize=thread）…"
					tsan_rc=0
					bash "${CANARY_DIR}/build-concurrentqueue.sh" \
						--src "$CQ_PORTED" --work "${WORK}/cq-tsan" \
						--include "$CANARY_INCLUDE" \
						--cxx clang++-22 --std c++11 --tsan \
						--jobs "$CANARY_JOBS" --expected "$EXPECTED_CQ" \
						--result-file "$CQ_RESULT" \
						>"${LOGS_DIR}/cq-tsan.log" 2>&1 || tsan_rc=$?
					if ((tsan_rc == 0)); then
						canary_info "[ OK ] TSan 组合"
					else
						canary_log "   [WARN] TSan 组合未通过（可选基础设施，不计入 cq 判定；见 cq-tsan.log）"
					fi
				else
					canary_log "SKIP TSan: clang++-22 不可用"
				fi
			fi
		fi
	fi
fi

# ---------------------------------------------------------------------------
# 步骤 3：A4 回归锚点（GCC >= 12 的 -O2/-O3 atomic load 误报）
# ---------------------------------------------------------------------------
canary_log ""
canary_log "== [3/3] A4 atomic load -Wstringop-overflow 回归锚点"
A4_SRC="${CANARY_DIR}/repro/a4_atomic_load_overflow.cpp"
if [[ ! -f "${CANARY_BASELINE_CQ}/build/makefile" ]]; then
	A4_STATUS="SKIP"
	A4_REASON="ConcurrentQueue 基线缺失，无法构造复现上下文"
elif [[ ! -d "${WORK}/ported-cq/concurrentqueue" ]]; then
	A4_STATUS="SKIP"
	A4_REASON="CQ 移植树未生成（见 [2/3]），无法构造复现上下文"
else
	a4_cxx=$(canary_resolve_cxx g++) || true
	a4_major=""
	if [[ -n $a4_cxx ]]; then
		if canary_is_gcc "$a4_cxx"; then
			a4_major=$(canary_gcc_major "$a4_cxx")
		fi
	fi
	if [[ -z $a4_major ]] || ((a4_major < 12)); then
		A4_STATUS="SKIP"
		A4_REASON="当前 g++ 非 GNU 或版本 < 12（实测仅 GCC 14/15 触发该误报），锚点不适用"
	else
		a4_log="${LOGS_DIR}/a4-repro.log"
		a4_rc=0
		"$a4_cxx" -std=c++11 -O2 -Wall -Wextra \
			-I "$CANARY_INCLUDE" \
			-I "${WORK}/ported-cq/concurrentqueue" \
			"$A4_SRC" -pthread -o "${WORK}/a4-repro" >"$a4_log" 2>&1 || a4_rc=$?
		a4_warns=$(canary_count_warnings "$a4_log" "$CANARY_INCLUDE")
		if ((a4_rc != 0)); then
			A4_STATUS="FAIL"
			A4_REASON="最小复现编译失败"
			canary_log "FAIL a4: ${A4_REASON}（见 a4-repro.log）"
		elif ((a4_warns > 0)); then
			A4_STATUS="FAIL"
			A4_REASON="本库头 -Wstringop-overflow 误报回归：${a4_warns} 条（gcc ${a4_major} -O2；见 a4-repro.log）"
			canary_log "FAIL a4: ${A4_REASON}"
			grep -E ': warning:' "$a4_log" | head -5 | sed 's/^/        /' || true
		else
			A4_STATUS="PASS"
			A4_DETAIL="gcc${a4_major} -O2 warnings=0"
			canary_info "PASS：gcc${a4_major} -O2 最小复现 0 warning"
		fi
	fi
fi

# ---------------------------------------------------------------------------
# 统一摘要
# ---------------------------------------------------------------------------
canary_log ""
canary_log "================================================================================"
canary_log "CANARY SUMMARY（cxx14_on_cxx98 $(git -C "$REPO_ROOT" describe --tags --always 2>/dev/null || echo '?')）"

case "$CPPSORT_STATUS" in
PASS)
	if ((CPPSORT_LIB_WARNS > 0)); then
		printf '  注意：cpp-sort 的「超严格告警集」会在本库头产生 %d 条告警（已知边界，不计入 warns；本库告警面由 umbrella_warning_check 门禁把关）\n' "$CPPSORT_LIB_WARNS"
	fi
	printf 'CANARY cpp-sort: PASS %d/%d warns=%d\n' "$CPPSORT_PASSED" "$CPPSORT_TOTAL" "$CPPSORT_WARNS"
	;;
FAIL) printf 'CANARY cpp-sort: FAIL 0/%d warns=-（%s）\n' "$CPPSORT_TOTAL" "$CPPSORT_REASON" ;;
SKIP) printf 'CANARY cpp-sort: SKIP（%s）\n' "$CPPSORT_REASON" ;;
esac

case "$CQ_STATUS" in
PASS)
	printf 'CANARY cq: PASS %d/%d warns=%d combos=%d/%d' \
		"$CQ_PASSED" "$EXPECTED_CQ" "$CQ_LIB_WARNS" "$CQ_COMBOS_PASS" "$CQ_COMBOS_TOTAL"
	if ((CQ_COMBOS_SKIP > 0)); then
		printf '（skipped %d：编译器不可用，见上方 SKIP combo 行）' "$CQ_COMBOS_SKIP"
	fi
	printf '\n'
	;;
FAIL) printf 'CANARY cq: FAIL 0/%d warns=-（%s）\n' "$EXPECTED_CQ" "$CQ_REASON" ;;
SKIP) printf 'CANARY cq: SKIP（%s）\n' "$CQ_REASON" ;;
esac

case "$A4_STATUS" in
PASS) printf 'CANARY a4: PASS %s\n' "$A4_DETAIL" ;;
FAIL) printf 'CANARY a4: FAIL（%s）\n' "$A4_REASON" ;;
SKIP) printf 'CANARY a4: SKIP（%s）\n' "$A4_REASON" ;;
esac

overall="PASS"
overall_rc=0
if [[ $CPPSORT_STATUS == FAIL || $CQ_STATUS == FAIL || $A4_STATUS == FAIL ]]; then
	overall="FAIL"
	overall_rc=1
elif [[ $CPPSORT_STATUS == SKIP || $CQ_STATUS == SKIP ]]; then
	# 任一必需项因环境不足 SKIP：整体记 SKIP（不把「没验证」当 PASS）
	overall="SKIP"
	overall_rc=2
fi
if [[ $overall == PASS ]]; then
	canary_log "CANARY SUMMARY: PASS（真实项目 canary 通过；结果行可被 release 脚本 grep）"
else
	canary_log "CANARY SUMMARY: ${overall}（详见上方分项与 ${LOGS_DIR}）"
fi
canary_log "================================================================================"
canary_info "results: ${RESULTS_TSV}${CQ_RESULT:+ / ${CQ_RESULT}}"
exit "$overall_rc"
