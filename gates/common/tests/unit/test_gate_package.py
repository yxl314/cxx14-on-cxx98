"""gate 包元数据冒烟测试（导入即覆盖 __init__.py）。"""

import gate


def test_package_version_is_exposed():
    assert isinstance(gate.__version__, str)
    assert gate.__version__ == "1.0.0"


def test_package_docstring_describes_framework():
    doc = gate.__doc__ or ""
    assert "门禁工具共享框架" in doc
    assert "gate.profile" in doc
    assert "__all__" in doc
