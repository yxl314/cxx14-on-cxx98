#!/usr/bin/env bash
# ===========================================================================
# run.sh —— 逐条编译/运行 range-v3 移植发现的最小复现
#
# 用法：bash run.sh [--inc <cxx14 include>]
# 结果：PASS=编译+运行成功；COMPILE-FAIL=编译失败（多数 r0x 的“差异现场”）；
#       RUN-FAIL=运行失败。逐条预期见 README.md。
# ===========================================================================
set -u
INC=${CXX14_INCLUDE:-/home/wpx/桌面/tmp/main-project/cxx14-on-cxx98/include}
CXX=${CXX:-g++}
OUT=/tmp/rv3-repro-bin
mkdir -p "$OUT"
for f in r*.cpp; do
	bin="$OUT/${f%.cpp}"
	log="${f%.cpp}.log"
	if "$CXX" -std=c++14 -isystem "$INC" -o "$bin" "$f" >"$log" 2>&1; then
		if "$bin" >>"$log" 2>&1; then
			printf '%-42s PASS\n' "$f"
		else
			printf '%-42s RUN-FAIL\n' "$f"
		fi
	else
		printf '%-42s COMPILE-FAIL\n' "$f"
	fi
done
