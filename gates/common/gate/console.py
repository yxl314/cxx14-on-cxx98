"""控制台输出编码安全。

Windows 中文控制台默认代码页 936（GBK），输出含不可映射字符（如 ``↔``）时
``print()`` 会抛 ``UnicodeEncodeError``，使门禁判定变成输出崩溃。这里提供两种
不改变判定与退出码的防御：

* ``configure_stdio()``：入口处把 stdout/stderr 的错误处理设为 ``replace``，
  保留终端原编码（可映射字符正常显示，不可映射字符显示为 ``?``）。
* ``safe_print()``：输出前按当前 stdout 编码转换文本，供 results/selftest
  等报告层使用，调用方未执行 ``configure_stdio()`` 时也不会崩溃。
"""

import sys

_REPLACE = "replace"


def safe_text(text):
    """把 text 转成当前 stdout 编码可写的形式（不可映射字符替换，不抛异常）。"""
    if not isinstance(text, str):
        return text
    stream = getattr(sys, "stdout", None)
    encoding = getattr(stream, "encoding", None)
    if not encoding:
        return text
    try:
        text.encode(encoding)
    except (UnicodeEncodeError, LookupError):
        try:
            return text.encode(encoding, _REPLACE).decode(encoding, _REPLACE)
        except (UnicodeEncodeError, LookupError):
            return text.encode("ascii", _REPLACE).decode("ascii")
    return text


def safe_print(*args, **kwargs):
    """print 的编码安全版本：字符串参数先经 ``safe_text`` 转换。"""
    print(*[safe_text(arg) for arg in args], **kwargs)


def _reconfigure(stream):
    """把流错误处理改为 replace；无该能力或已关闭时保持原样。"""
    if stream is None:
        return None
    try:
        stream.reconfigure(errors=_REPLACE)
    except (AttributeError, ValueError):
        pass
    return stream


def configure_stdio():
    """入口调用：把 stdout/stderr 的错误处理改成 replace（幂等）。"""
    for name in ("stdout", "stderr"):
        _reconfigure(getattr(sys, name, None))
