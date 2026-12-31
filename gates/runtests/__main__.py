"""入口：`python3 gates/runtests <子命令> ...` 或 `python3 -m runtests`。

目录执行时 sys.path[0] 是本目录，无法使用相对导入；这里把包的上一级
（gates/）加入 sys.path，两种入口共用同一段引导代码。
"""


import os
import sys

_HERE = os.path.dirname(os.path.abspath(__file__))
_PARENT = os.path.dirname(_HERE)
if _PARENT not in sys.path:
    sys.path.insert(0, _PARENT)

from runtests.cli import main          # noqa: E402  （引导后才可导入）

if __name__ == "__main__":
    sys.exit(main())
