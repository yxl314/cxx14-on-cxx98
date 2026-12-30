"""入口：`python3 gates/runtests <子命令> ...`（目录执行）或 `-m runtests`。

目录执行时 sys.path[0] 是本目录、包上下文为空，相对导入不可用；这里把
包的**上一级**（gates/）插到 sys.path 再按绝对导入取 cli，两种入口
（目录执行 / -m）共用同一段引导代码。
"""

from __future__ import absolute_import

import os
import sys

_HERE = os.path.dirname(os.path.abspath(__file__))
_PARENT = os.path.dirname(_HERE)
if _PARENT not in sys.path:
    sys.path.insert(0, _PARENT)

from runtests.cli import main          # noqa: E402  （引导后才可导入）

if __name__ == "__main__":
    sys.exit(main())
