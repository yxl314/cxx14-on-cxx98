#!/usr/bin/env bash
# ===========================================================================
# matrix.sh —— 本地可用组合矩阵：编译器 × 配置 × 位数，逐组合构建 + 跑测试
#
# 维度：gcc15 / gcc11 / clang22 × Debug / Release × 64 / 32
# 口径：每个组合调用 build-<project>.sh（封装 README §3 基线命令），统计
#       warnings（项目源内告警）/ tests_passed / tests_failed / elapsed。
#       gcc11 缺 32 位 multilib 等环境限制记为 BLOCKED（附探测原因），不算失败。
#
# 用法：
#   matrix.sh [选项]
#   --projects LIST     cpp-sort,concurrentqueue（默认两个都跑）
#   --src-mode MODE     port   = 直接构建移植副本 example/<proj>（默认）
#                       replay = 先用 port-apply.sh 从基线 + patch 重建，再构建它
#   --compilers LIST    gcc15,gcc11,clang22（默认全部）
#   --configs LIST      Debug,Release（默认全部）
#   --bits LIST         64,32（默认全部）
#   --cq-stds LIST      ConcurrentQueue 的 -std 维度（默认 "c++11"；可 "c++11 c++14"）
#   --timeout SEC       单组合超时（默认 3600）
#   --replay-dir DIR    replay 重建目录（默认 $PORT_BUILD_ROOT/replay）
#   --deps-src DIR      cpp-sort 依赖源码缓存（best-effort；本机网络可用时无需）
#   --git-mirror DIR    cpp-sort 依赖走本地 git 镜像（Catch2.git/RapidCheck.git）
#   --result-file F     汇总 RESULT 行追加位置（默认 $PORT_LOGS_DIR/matrix-results-<stamp>.tsv）
#   --skip-capability   跳过组合能力探测，全部直接尝试
#
# 产物：$PORT_LOGS_DIR/matrix-<stamp>.log + matrix-<stamp>.md（表格）
# 退出码：0 所有非 BLOCKED 组合 PASS；1 有 FAIL/TIMEOUT；2 用法/环境错误
# ===========================================================================

SCRIPT_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
# shellcheck source=lib-common.sh
source "${SCRIPT_DIR}/lib-common.sh"

PROJECTS="cpp-sort,concurrentqueue"
SRC_MODE="port"
COMPILERS="gcc15,gcc11,clang22"
CONFIGS="Debug,Release"
BITS_LIST="64,32"
CQ_STDS="c++11"
TIMEOUT_S=3600
REPLAY_DIR=""
DEPS_SRC=""
GIT_MIRROR=""
RESULT_FILE=""
SKIP_CAP=0

while (($#)); do
	case "$1" in
	--projects) PROJECTS=${2:?}; shift 2 ;;
	--src-mode) SRC_MODE=${2:?}; shift 2 ;;
	--compilers) COMPILERS=${2:?}; shift 2 ;;
	--configs) CONFIGS=${2:?}; shift 2 ;;
	--bits) BITS_LIST=${2:?}; shift 2 ;;
	--cq-stds) CQ_STDS=${2:?}; shift 2 ;;
	--timeout) TIMEOUT_S=${2:?}; shift 2 ;;
	--replay-dir) REPLAY_DIR=${2:?}; shift 2 ;;
	--deps-src) DEPS_SRC=${2:?}; shift 2 ;;
	--git-mirror) GIT_MIRROR=${2:?}; shift 2 ;;
	--result-file) RESULT_FILE=${2:?}; shift 2 ;;
	--skip-capability) SKIP_CAP=1; shift ;;
	-h | --help) sed -n '2,35p' "${BASH_SOURCE[0]}" | sed 's/^# \{0,1\}//'; exit 0 ;;
	*) die "未知选项: $1" ;;
	esac
done

case "$SRC_MODE" in
port | replay) ;;
*) die "非法 --src-mode '$SRC_MODE'（port|replay）" ;;
esac

mkdir -p "$PORT_LOGS_DIR" "$PORT_BUILD_ROOT"
STAMP=$(date '+%Y%m%d-%H%M%S')
LOG_FILE="${PORT_LOGS_DIR}/matrix-${STAMP}.log"
MD_FILE="${PORT_LOGS_DIR}/matrix-${STAMP}.md"
[[ -n $RESULT_FILE ]] || RESULT_FILE="${PORT_LOGS_DIR}/matrix-results-${STAMP}.tsv"
: >"$RESULT_FILE"
exec > >(tee -a "$LOG_FILE") 2>&1

declare -A CXX_PATH=([gcc15]=g++ [gcc11]=g++-11 [clang22]=clang++)
declare -A CXX_LABEL=([gcc15]="gcc15 (g++)" [gcc11]="gcc11 (g++-11)" [clang22]="clang22 (clang++)")

log "== matrix: $(date '+%F %T')"
log "   projects   = ${PROJECTS}"
log "   src-mode   = ${SRC_MODE}"
log "   compilers  = ${COMPILERS}"
log "   configs    = ${CONFIGS}"
log "   bits       = ${BITS_LIST}"
log "   cq-stds    = ${CQ_STDS}"
log "   timeout    = ${TIMEOUT_S}s/combo"
log "   include    = ${CXX14_INCLUDE}"
log "   git        = $(git -C "$WT_ROOT" rev-parse --short HEAD 2>/dev/null || echo '?') (worktree $(git -C "$WT_ROOT" branch --show-current 2>/dev/null || echo '?'))"
log "   build root = ${PORT_BUILD_ROOT}"
log ""

IFS=',' read -r -a PROJ_LIST <<<"$PROJECTS"
IFS=',' read -r -a CC_LIST <<<"$COMPILERS"
IFS=',' read -r -a CFG_LIST <<<"$CONFIGS"
IFS=',' read -r -a BITS_ARR <<<"$BITS_LIST"

declare -a TABLE_ROWS=()
TOTAL_PASS=0
TOTAL_FAIL=0
TOTAL_BLOCKED=0
SUM_WARN=0
SUM_FAILED=0

# ---------- replay 源准备（patch 重放） ----------
declare -A SRC_DIR=()
declare -A PATCH_STATE=()
declare -A BLOCKED_REASON=()
for proj in "${PROJ_LIST[@]}"; do
	validate_project "$proj"
	if [[ $SRC_MODE == port ]]; then
		SRC_DIR[$proj]=$(ported_dir "$proj")
		PATCH_STATE[$proj]="n/a"
		require_dir "${SRC_DIR[$proj]}" || die "移植副本不存在: ${SRC_DIR[$proj]}"
	else
		rdir=${REPLAY_DIR:-${PORT_BUILD_ROOT}/replay}/${proj}
		log "-- replay: ${proj} ← 基线 + patches/${proj}/*.patch  → ${rdir}"
		rm -rf "$rdir"
		rc=0
		# 在子 shell 里跑，避免 port-apply 的日志重定向影响本脚本 stdout
		if ! bash "${SCRIPT_DIR}/port-apply.sh" "$proj" --dest "$rdir" --allow-empty --keep >/dev/null 2>&1; then
			rc=1
		fi
		apply_log=$(ls -t "${PORT_LOGS_DIR}"/patch-apply-"${proj}"-*.log 2>/dev/null | head -1 || true)
		apply_line=$(grep -ho 'RESULT: project=[^ ]* status=[A-Z_]*' "$apply_log" 2>/dev/null | tail -1 || true)
		if ((rc != 0)) || [[ ! -d $rdir ]] || [[ -z $(ls -A "$rdir" 2>/dev/null) ]]; then
			PATCH_STATE[$proj]="PATCH_MISSING"
			log "   [BLOCKED] ${proj}: patch 尚未产出或重放失败（${apply_line:-无 RESULT 行}）"
			BLOCKED_REASON[$proj]="patches 未产出/重放失败"
			SRC_DIR[$proj]="$rdir"
		else
			PATCH_STATE[$proj]="REPLAY_OK"
			log "   [ OK ] ${proj}: ${apply_line:-重放成功}  src=${rdir}"
			SRC_DIR[$proj]="$rdir"
		fi
	fi
done
log ""

# ---------- 逐个组合 ----------
declare -A DEPS_CACHE=()
for proj in "${PROJ_LIST[@]}"; do
	case "$proj" in
	cpp-sort) BUILDER="${SCRIPT_DIR}/build-cpp-sort.sh" ;;
	concurrentqueue) BUILDER="${SCRIPT_DIR}/build-concurrentqueue.sh" ;;
	esac
	[[ -x $BUILDER ]] || chmod +x "$BUILDER"

	if [[ ${PATCH_STATE[$proj]} == PATCH_MISSING ]]; then
		for cc in "${CC_LIST[@]}"; do
			for cfg in "${CFG_LIST[@]}"; do
				for bits in "${BITS_ARR[@]}"; do
					TABLE_ROWS+=("| ${proj} | ${CXX_LABEL[$cc]:-$cc} | ${cfg} | ${bits} | BLOCKED: ${BLOCKED_REASON[$proj]} | - | - | - | - |")
					TOTAL_BLOCKED=$((TOTAL_BLOCKED + 1))
				done
			done
		done
		continue
	fi

	log "===== ${proj} ====="
	for cc in "${CC_LIST[@]}"; do
		cxx_path=${CXX_PATH[$cc]:-$cc}
		if ! command -v "$cxx_path" >/dev/null 2>&1; then
			for cfg in "${CFG_LIST[@]}"; do
				for bits in "${BITS_ARR[@]}"; do
					TABLE_ROWS+=("| ${proj} | ${CXX_LABEL[$cc]:-$cc} | ${cfg} | ${bits} | BLOCKED: 编译器不存在 | - | - | - | - |")
					TOTAL_BLOCKED=$((TOTAL_BLOCKED + 1))
				done
			done
			continue
		fi
		for bits in "${BITS_ARR[@]}"; do
			bitsflag=""
			if ((bits == 32)); then bitsflag="-m32"; fi
			# 能力探测：编译 + 链接一个 std::thread/std::atomic 的 TU
			if ((SKIP_CAP == 0)) && ! capability_probe "$cxx_path" "c++14" "$bitsflag"; then
				reason=$(
					out=$(mktemp)
					capability_probe "$cxx_path" "c++14" "$bitsflag" "$out" || true
					grep -m1 '^reason:' "$out" | sed 's/^reason: *//' || true
					rm -f "$out"
				)
				for cfg in "${CFG_LIST[@]}"; do
					TABLE_ROWS+=("| ${proj} | ${CXX_LABEL[$cc]:-$cc} | ${cfg} | ${bits} | BLOCKED: ${reason:-环境不支持} | - | - | - | - |")
					TOTAL_BLOCKED=$((TOTAL_BLOCKED + 1))
				done
				log "-- ${proj} ${cc}/${bits}bit: BLOCKED（${reason:-环境不支持}）"
				continue
			fi
			for cfg in "${CFG_LIST[@]}"; do
				std_list=("native")
				if [[ $proj == concurrentqueue ]]; then
					read -r -a std_list <<<"$CQ_STDS"
				fi
				for std in "${std_list[@]}"; do
					stdlabel=$std
					if [[ $std == native ]]; then stdlabel="项目默认(c++11)"; fi
					# 组合唯一工作目录/日志
					suffix="${cc}-${cfg}-${bits}"
					if [[ $proj == concurrentqueue ]]; then suffix="${suffix}-$(echo "$stdlabel" | tr -d '()+.' | tr ' ' '_')"; fi
					combo_log="${PORT_LOGS_DIR}/matrix-${proj}-${suffix}-${STAMP}.log"
					res_lines=$(mktemp)
					declare -a extra=()
					if [[ $proj == cpp-sort ]]; then
						extra+=(--src "${SRC_DIR[$proj]}" --build "${PORT_BUILD_ROOT}/cpp-sort-${suffix}")
						dep=${DEPS_SRC:-${DEPS_CACHE[$proj]:-}}
						if [[ -n $dep ]]; then extra+=(--deps-src "$dep"); fi
						if [[ -n $GIT_MIRROR ]]; then extra+=(--git-mirror "$GIT_MIRROR"); fi
					else
						extra+=(--src "${SRC_DIR[$proj]}" --work "${PORT_BUILD_ROOT}/concurrentqueue-${suffix}")
						if [[ $std != native ]]; then extra+=(--std "$std"); fi
					fi

					log "-- ${proj} ${cc}/${cfg}/${bits}bit ${stdlabel}: 构建中…"
					t0=$(date +%s)
					rc=0
					timeout --signal=TERM --kill-after=60 "$TIMEOUT_S" \
						bash "$BUILDER" "${extra[@]}" \
						--cxx "$cc" --cfg "$cfg" --bits "$bits" \
						--log "$combo_log" --result-file "$res_lines" \
						>>"$LOG_FILE" 2>&1 || rc=$?
					dt=$(($(date +%s) - t0))

					res=$(grep '^RESULT|' "$res_lines" | tail -1 || true)
					if ((rc == 124 || rc == 137)); then
						status="TIMEOUT"
						warns="?"; depw="?"; passed="?"; failed="?"
					elif [[ -n $res ]]; then
						IFS='|' read -r _ _r _c _cfg _b status warns depw passed failed elapsed <<<"$res"
						if [[ -z ${elapsed:-} ]]; then elapsed=$dt; fi
					else
						status="NO_RESULT"
						warns="?"; depw="?"; passed="?"; failed="?"
					fi
					elapsed=${elapsed:-$dt}
					((elapsed > 0)) || elapsed=$dt

					if [[ $status == PASS ]]; then TOTAL_PASS=$((TOTAL_PASS + 1)); else TOTAL_FAIL=$((TOTAL_FAIL + 1)); fi
					if [[ $warns =~ ^[0-9]+$ ]]; then SUM_WARN=$((SUM_WARN + warns)); fi
					if [[ $failed =~ ^[0-9]+$ ]]; then SUM_FAILED=$((SUM_FAILED + failed)); fi
					TABLE_ROWS+=("| ${proj} | ${CXX_LABEL[$cc]:-$cc} | ${cfg} | ${bits} | ${status} | ${warns} | ${passed}/${failed} | ${depw} | $(fmt_elapsed "$elapsed") |")
					log "   → ${status}  warnings=${warns} tests=${passed}/${failed} dep_warnings=${depw} $(fmt_elapsed "$elapsed")  log=$(basename "$combo_log")"
					cat "$res_lines" >>"$RESULT_FILE" 2>/dev/null || true
					rm -f "$res_lines"

					# 注：不做依赖源码自动复用 —— CMake ExternalProject 的 git 下载步骤
					# 会先 rm -rf 源目录再 clone，符号链接复用无效；每个组合自行下载
					# （本项目网络可用，clone 约 30-60s，已计入耗时列）。
				done
			done
		done
	done
	log ""
done

# ---------- 汇总 ----------
log "== 矩阵汇总"
{
	echo "# 本地矩阵结果（$(date '+%F %T')）"
	echo ""
	echo "- worktree: \`${WT_ROOT}\`（branch \`$(git -C "$WT_ROOT" branch --show-current 2>/dev/null || echo '?')\`，HEAD \`$(git -C "$WT_ROOT" rev-parse --short HEAD 2>/dev/null || echo '?')\`）"
	echo "- 本库 include: \`${CXX14_INCLUDE}\`"
	echo "- src-mode: \`${SRC_MODE}\`"
	echo "- 超时: ${TIMEOUT_S}s/组合"
	echo ""
	echo "| 项目 | 编译器 | 配置 | 位数 | 结果 | warnings | tests passed/failed | dep_warnings | 耗时 |"
	echo "|---|---|---|---|---|---|---|---|---|"
	for r in "${TABLE_ROWS[@]}"; do echo "$r"; done
	echo ""
	echo "汇总: PASS=${TOTAL_PASS} FAIL=${TOTAL_FAIL} BLOCKED=${TOTAL_BLOCKED} warning 合计=${SUM_WARN} 失败用例合计=${SUM_FAILED}"
} | tee "$MD_FILE" | tee -a "$LOG_FILE"

log "RESULT: matrix status=$([[ $TOTAL_FAIL -eq 0 ]] && echo OK || echo FAIL) pass=${TOTAL_PASS} fail=${TOTAL_FAIL} blocked=${TOTAL_BLOCKED} warnings=${SUM_WARN} failed_tests=${SUM_FAILED} md=$(basename "$MD_FILE")"
log "结果行: ${RESULT_FILE}"

((TOTAL_FAIL == 0)) || exit 1
exit 0
