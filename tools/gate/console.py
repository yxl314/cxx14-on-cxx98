# -*- coding: utf-8 -*-
"""控制台输出编码安全（GBK/ASCII 终端不因非本编码字符崩溃）。

Windows 中文控制台默认代码页 936（GBK）。门禁输出里只要出现一个 GBK 不可
映射的字符（例如 `↔` U+2194），`print()` 就会抛 ``UnicodeEncodeError``，
把「门禁判定」变成「输出崩溃」的假红（实测 win11 fake_green_guard）。
这里统一两种防御，均不改变任何判定/退出码语义：

* ``configure_stdio()``：入口处把 stdout/stderr 的**错误处理**改为
  ``errors="replace"``，保留终端原编码（GBK 终端仍正常显示可映射的中文，
  不可映射字符显示为 ``?``）；兼容 Python 3.5（无 ``reconfigure``）。
* ``safe_print()``：逐条输出前先按当前 stdout 编码做一次可写性转换，供
  ``gate/results.py`` / ``gate/selftest.py`` 这类被多个门禁复用的报告层使用，
  即使调用方没走 ``configure_stdio()`` 也不会崩。
"""
from __future__ import print_function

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
    """优先用 Python 3.7+ 的 reconfigure；3.5 用 buffer 包一层 TextIOWrapper。"""
    if stream is None:
        return None
    try:
        stream.reconfigure(errors=_REPLACE)
        return stream
    except (AttributeError, ValueError):
        pass
    buffer = getattr(stream, "buffer", None)
    if buffer is None:
        return stream
    try:
        import io
        encoding = getattr(stream, "encoding", None) or "utf-8"
        return io.TextIOWrapper(buffer, encoding=encoding, errors=_REPLACE,
                                line_buffering=True, write_through=True)
    except (AttributeError, ValueError, OSError):
        return stream


def configure_stdio():
    """入口调用：把 stdout/stderr 的错误处理改成 replace（幂等）。"""
    for name in ("stdout", "stderr"):
        stream = getattr(sys, name, None)
        wrapped = _reconfigure(stream)
        if wrapped is not None and wrapped is not stream:
            setattr(sys, name, wrapped)
