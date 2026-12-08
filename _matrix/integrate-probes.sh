#!/usr/bin/env bash
# =============================================================================
# integrate-probes.sh —— 顺序合入 v8.3「签名级接口探针」各模块分支并验证
#
# 用法：./_matrix/integrate-probes.sh [--dry-run]
#   分支基线：probe/base（已含 tests/api_probe/conformance.hpp、
#   tools/conformance_guard.py、typeindex 参考探针、tests/ 头 include 路径）
#   合并顺序：先大模块后小模块（冲突时停止并列出文件；解决后重跑幂等）。
# =============================================================================
set -uo pipefail
REPO="${CXX14_REPO:-$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)}"
cd "$REPO" || exit 1

DRY=0
for a in "$@"; do
  [ "$a" = "--dry-run" ] && DRY=1
done

BRANCHES=(
  probe/rev-consumer      # container（160 契约行）
  probe/fix-code          # algorithm（102）
  probe/fix-gates         # bitset/move/utility/cxx14（147）
  probe/rev-build         # memory/smart_ptr/iterator（129）
  probe/rev-engineering   # chrono/atomic（100）
  probe/fix-build         # functional/error/concurrency（89+26）
  probe/fix-version       # tuple/variadic（76）
  probe/fix-docs          # type_traits（123）
)

echo "== 当前分支：$(git rev-parse --abbrev-ref HEAD)"
for b in "${BRANCHES[@]}"; do
  if ! git rev-parse --verify --quiet "$b" >/dev/null; then
    echo "SKIP 分支不存在：$b"
    continue
  fi
  if git merge-base --is-ancestor "$b" HEAD; then
    echo "SKIP 已合入：$b"
    continue
  fi
  if [ "$DRY" = "1" ]; then
    echo "DRY 将合并：$b（$(git log --oneline "HEAD..$b" | wc -l) 个提交）"
    continue
  fi
  echo "== 合并 $b"
  if ! git merge --no-ff --no-edit "$b" -m "merge $b"; then
    echo "!! 冲突：$(git diff --name-only --diff-filter=U | tr '\n' ' ')"
    echo "   解决后 git add -A && git commit，然后重跑本脚本（幂等）"
    exit 1
  fi
done

if [ "$DRY" = "1" ]; then
  exit 0
fi
echo "== 合并完成，下一步验证："
cat <<'EOF'
  1) rm -rf _fullbuild && cmake -S . -B _fullbuild -DCMAKE_BUILD_TYPE=Debug \
       -DCXX14_ENABLE_INFRA_TESTS=ON && cmake --build _fullbuild -j8
  2) ctest --test-dir _fullbuild --output-on-failure -j8          # 343 项
  3) python3 tools/conformance_guard.py --repo . --gate           # 契约行探针
  4) python3 tools/guards/run_all.py --repo .                     # 15 门禁
  5) 覆盖率：rm -rf _covfull && cmake -S . -B _covfull -DCMAKE_BUILD_TYPE=Debug \
       -DCXX14_ENABLE_COVERAGE=ON -DCXX14_ENABLE_INFRA_TESTS=OFF
     cmake --build _covfull -j8 && ctest --test-dir _covfull -L cxx14_public -j8
     python3 tools/coverage_report.py --repo . --build-dir _covfull \
       --format json --no-exceptions > /tmp/cov-raw.json
     python3 tools/apply_coverage_gaps.py --repo . --from-json /tmp/cov-raw.json --write
     python3 tools/coverage_report.py --repo . --build-dir _covfull --gate
  6) 6 平台矩阵：_matrix/run_matrix.sh + _matrix/run_win11.sh
  7) git push origin main --tags（全部 PASS 后）
EOF
