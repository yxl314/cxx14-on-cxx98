#!/usr/bin/env python3
"""探测项 1：头文件自足性矩阵。

对 include/cxx14 下全部 18 个 .hpp（含 detail/ 与细头）逐个做「唯一 include」编译：
    #include <cxx14/xxx.hpp>
    int main() { return 0; }
编译器：g++（开发机）/ clang++（开发机）/ gcc44（本机 GCC 4.4.7，与 el6 同版本）。
参数：-std=c++98 -Wall -Wextra -pedantic。

另外验证 5 个模块聚合头 + 伞头 + 各 detail 头的单独可用性（本脚本已覆盖全部 18 个，
模块聚合头即这些文件本身；聚合关系由 check_layout.py 守护）。

复跑：
    python3 src/tools/probe/probe_headers.py --repo src
退出码：0 = 三端全部无错误/无告警；1 = 存在不通过项。
"""

from __future__ import annotations

import argparse
import sys
from pathlib import Path

from common import (ProbeResult, add_common_args, compilers, compile_only,
                    list_headers, main_guard, parallel_map, repo_paths)


def main() -> int:
    ap = argparse.ArgumentParser(description="头文件自足性矩阵（三端 C++98）")
    add_common_args(ap)
    args = ap.parse_args()

    include, _ = repo_paths(args.repo)
    headers = list_headers(include)
    cxxs = compilers(only=args.cxx)
    if not cxxs:
        print("错误：找不到任何编译器（g++ / clang++ / gcc44）", file=sys.stderr)
        return 2

    print("头文件自足性矩阵：%d 个头 × %d 个编译器（-std=c++98 -Wall -Wextra -pedantic）"
          % (len(headers), len(cxxs)))
    print("include: %s" % include)
    print("编译器: %s" % ", ".join("%s=%s" % (k, Path(v).name) for k, v in cxxs.items()))

    result = ProbeResult("探测项 1：头文件自足性")

    def job(item):
        header, cname = item
        source = "#include <%s>\nint main() { return 0; }\n" % header
        rc, out = compile_only(source, cxxs[cname], include)
        return header, cname, rc, out

    tasks = [(h, c) for h in headers for c in cxxs]
    rows = parallel_map(job, tasks, args.jobs)

    for header, cname, rc, out in rows:
        warns = out.count("warning:")
        ok = rc == 0 and warns == 0
        note = ""
        if not ok:
            tail = " | ".join(l.strip() for l in out.splitlines()
                              if "error:" in l or "warning:" in l)[:300]
            note = ("rc=%d warn=%d %s" % (rc, warns, tail))
        result.add("头自足/%s" % cname, header, ok, note)

    result.print(show_pass=True)
    if not result.failures():
        print("\n结论：%d 个头文件在 el6 双编译器 C++98 下全部可单独 include，0 错误 0 告警。"
              % len(headers))
    return result.exit_code()


if __name__ == "__main__":
    main_guard(main)
