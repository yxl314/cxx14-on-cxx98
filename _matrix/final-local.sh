#!/usr/bin/env bash
# 本机全量验收（v8.3 接口一致性探针轮）：全量构建+ctest+门禁+覆盖率+缺口锚点
set -uo pipefail
REPO="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$REPO" || exit 1
LOG="$REPO/_matrix/logs/final-local.log"
mkdir -p "$REPO/_matrix/logs"
: > "$LOG"
say() { echo "===== $*" | tee -a "$LOG"; }

say "1/6 全量构建（Release + INFRA ON）"
rm -rf _fullbuild
cmake -S . -B _fullbuild -DCMAKE_BUILD_TYPE=Release -DCXX14_ENABLE_INFRA_TESTS=ON >>"$LOG" 2>&1
cmake --build _fullbuild -j8 >>"$LOG" 2>&1
BUILD_RC=$?
say "build rc=$BUILD_RC warnings=$(grep -c 'warning:' "$LOG" || true)"
grep -E 'warning:' "$LOG" | head -10 | tee -a "$LOG"

say "2/6 全量 ctest"
ctest --test-dir _fullbuild -j8 --output-on-failure > /tmp/ctest-full.log 2>&1
CTEST_RC=$?
tail -6 /tmp/ctest-full.log | tee -a "$LOG"
grep -E '^\s*[0-9]+ - ' /tmp/ctest-full.log | head -20 | tee -a "$LOG"

say "3/6 run_all 门禁（15 项）"
python3 tools/guards/run_all.py --repo . > /tmp/runall.log 2>&1
RUNALL_RC=$?
tail -25 /tmp/runall.log | tee -a "$LOG"

say "4/6 覆盖率全量构建（-O0 --coverage）"
rm -rf _covfull
cmake -S . -B _covfull -DCMAKE_BUILD_TYPE=Debug -DCXX14_ENABLE_COVERAGE=ON -DCXX14_ENABLE_INFRA_TESTS=OFF >>"$LOG" 2>&1
cmake --build _covfull -j8 >>"$LOG" 2>&1
COVBUILD_RC=$?
find _covfull -name '*.gcda' -delete
ctest --test-dir _covfull -L cxx14_public -j8 > /tmp/covctest.log 2>&1
tail -3 /tmp/covctest.log | tee -a "$LOG"

say "5/6 未覆盖清单 + 缺口报告 → 锚点例外"
python3 tools/coverage_report.py --repo . --build-dir _covfull --format json --no-exceptions > /tmp/cov-final.json 2>/tmp/cov-final.err
COVJSON_RC=$?
tail -2 /tmp/cov-final.err | tee -a "$LOG"
python3 tools/apply_coverage_gaps.py --repo . --from-json /tmp/cov-final.json --write --report _review/gaps-applied-final.md > /tmp/apply.log 2>&1
APPLY_RC=$?
tail -22 /tmp/apply.log | tee -a "$LOG"

say "6/6 覆盖率门禁"
python3 tools/coverage_report.py --repo . --build-dir _covfull --gate > /tmp/covgate.log 2>&1
COVGATE_RC=$?
tail -30 /tmp/covgate.log | tee -a "$LOG"

say "SUMMARY build=$BUILD_RC ctest=$CTEST_RC runall=$RUNALL_RC covbuild=$COVBUILD_RC json=$COVJSON_RC apply=$APPLY_RC covgate=$COVGATE_RC"
