# -*- coding: utf-8 -*-
"""gate —— C++ 项目门禁（guard）工具的共享框架层（纯标准库，通用）。

包内不允许出现任何项目专有名词/路径/词表：项目事实一律来自
``gate/profiles/<name>.json`` 项目档案（见 :mod:`gate.profile`）。

模块一览：
  gate.layout    仓库布局定位（新布局 include/<pkg>、旧布局 src/include/<pkg>）
  gate.source    源码文本处理（去注释/字符串、include 正则、文件遍历、读写文件）
  gate.configio  配置/规则 JSON 的定位、读取、字段校验
  gate.results   检查结果登记（PASS/FAIL 行 + A/B/C 分类小结；违规收集器 Checker）
  gate.markdown  markdown 表格解析（单元格切分、表格分组），供契约类门禁共用
  gate.proc      子进程执行（超时/输出捕获）、可执行文件与 cmake 版本、configure 兼容
  gate.cli       Guard 型门禁工具的共享 main 骨架（公共参数/selftest/仓库定位）
  gate.selftest  --selftest 公共断言收集器（SelfChecks：PASS/FAIL + 退出码）
  gate.profile   项目档案（项目专有数据的唯一入口）

公开导出面：只有包版本元数据（``__all__``）。子模块是内部实现细节，由
使用方按模块名显式导入，本包初始化不做任何 import/re-export；对仓库外部
的唯一契约是各入口工具的 CLI（见 ``tools/tests/unit/test_package_exposure.py``）。
"""

__version__ = "1.0.0"

__all__ = ["__version__"]
