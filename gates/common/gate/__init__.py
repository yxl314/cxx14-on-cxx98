"""gate —— 门禁工具共享框架层（纯标准库）。

项目专有事实（包名、模块、目录与命名约定）来自
``gate/profiles/<name>.json``（见 :mod:`gate.profile`），包内代码不硬编码项目名词。

公开导出面只有包版本元数据 ``__all__``；子模块按模块名显式导入，本包初始化
不做任何 import 或 re-export。对外契约是各入口脚本的 CLI。
"""

__version__ = "1.0.0"

__all__ = ["__version__"]
