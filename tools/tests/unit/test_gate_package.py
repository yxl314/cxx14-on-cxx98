# -*- coding: utf-8 -*-
"""gate 包元数据冒烟测试（导入即覆盖 __init__.py）。"""

import gate


def test_package_version_is_exposed():
    assert isinstance(gate.__version__, str)
    assert gate.__version__ == "1.0.0"


def test_package_docstring_lists_framework_modules():
    doc = gate.__doc__ or ""
    for module in ("gate.layout", "gate.source", "gate.configio", "gate.results",
                   "gate.markdown", "gate.proc", "gate.cli", "gate.selftest",
                   "gate.profile"):
        assert module in doc
