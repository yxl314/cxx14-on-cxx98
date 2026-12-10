# -*- coding: utf-8 -*-
"""Guard 型门禁工具的共享 CLI 骨架。

两个构建依赖型门禁（fake_green / install_export）的入口完全同构：
公共参数 → --selftest 直返 → 定位仓库 → 构造 Guard → run()/cleanup()。
"""
from __future__ import print_function

import argparse

from .console import configure_stdio
from .layout import default_repo


def guard_main(description, make_guard, selftest, setup=None):
    """解析标准参数并驱动 Guard。

    make_guard(repo, args) 需返回带 ``run()``/``cleanup()`` 的对象；
    setup(parser) 可追加工具专有参数。返回进程退出码。
    """
    configure_stdio()
    parser = argparse.ArgumentParser(description=description)
    parser.add_argument("--repo", default=None,
                        help="仓库根或 src 目录（默认：本工具上一级）")
    parser.add_argument("--build-dir", default=None,
                        help="已有构建目录（缺省自动临时 configure）")
    parser.add_argument("--cxx", default="g++", help="C++ 编译器")
    parser.add_argument("--gate", action="store_true",
                        help="门禁模式（违规退出 1）")
    parser.add_argument("--selftest", action="store_true",
                        help="合成树自检（不扫描真实仓库）")
    if setup:
        setup(parser)
    args = parser.parse_args()
    if args.selftest:
        return selftest()
    guard = make_guard(args.repo or default_repo(), args)
    try:
        return guard.run()
    finally:
        guard.cleanup()
