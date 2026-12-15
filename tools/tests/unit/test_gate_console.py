# -*- coding: utf-8 -*-
"""gate.console：终端编码安全（safe_text / safe_print / configure_stdio）。"""

import codecs
import io
import sys
from types import SimpleNamespace

from gate.console import (_reconfigure, configure_stdio, safe_print, safe_text)

# 一个“即使 errors=replace 也编码失败”的测试专用 codec，用于覆盖 safe_text 的
# 最终 ASCII 回退分支（正常内置 codec 的 replace 不会失败）。
_ALWAYS_FAIL = "gatefailcodec"


def _fail_encode(text, errors="strict"):
    raise UnicodeEncodeError(_ALWAYS_FAIL, text, 0, max(len(text), 1),
                             "always fails")


def _identity_decode(data, errors="strict"):
    return data.decode("utf-8", "replace"), len(data)


def _search_codec(name):
    if name == _ALWAYS_FAIL:
        return codecs.CodecInfo(name=_ALWAYS_FAIL, encode=_fail_encode,
                                decode=_identity_decode)
    return None


codecs.register(_search_codec)


class _Reconfigurable(object):
    def __init__(self, fail=False):
        self.encoding = "utf-8"
        self.calls = []
        self.fail = fail

    def reconfigure(self, **kwargs):
        self.calls.append(kwargs)
        if self.fail:
            raise ValueError("cannot reconfigure")


class _BytesStream(object):
    """无 reconfigure、只有 buffer 的旧式流（覆盖 TextIOWrapper 包装分支）。"""

    def __init__(self, encoding="utf-8", buffer=None):
        self.buffer = io.BytesIO() if buffer is None else buffer
        if encoding is not None:
            self.encoding = encoding

    def flush(self):
        pass


class _AsciiCapture(io.StringIO):
    encoding = "ascii"


# -- safe_text -------------------------------------------------------------

def test_safe_text_returns_non_str_unchanged():
    assert safe_text(123) == 123
    assert safe_text(None) is None
    sentinel = object()
    assert safe_text(sentinel) is sentinel


def test_safe_text_returns_text_when_stdout_has_no_encoding(monkeypatch):
    monkeypatch.setattr(sys, "stdout", SimpleNamespace(encoding=None))
    assert safe_text("中文") == "中文"
    monkeypatch.setattr(sys, "stdout", SimpleNamespace())
    assert safe_text("中文") == "中文"


def test_safe_text_keeps_encodable_text(monkeypatch):
    monkeypatch.setattr(sys, "stdout", SimpleNamespace(encoding="utf-8"))
    assert safe_text("中文☃") == "中文☃"


def test_safe_text_replaces_unencodable_chars_for_current_encoding(monkeypatch):
    monkeypatch.setattr(sys, "stdout", SimpleNamespace(encoding="ascii"))
    assert safe_text("a☃b") == "a?b"


def test_safe_text_unknown_encoding_falls_back_to_ascii(monkeypatch):
    monkeypatch.setattr(sys, "stdout",
                        SimpleNamespace(encoding="gate-missing-codec-xyz"))
    assert safe_text("a☃b") == "a?b"


def test_safe_text_codec_failing_even_with_replace_falls_back_to_ascii(
        monkeypatch):
    monkeypatch.setattr(sys, "stdout", SimpleNamespace(encoding=_ALWAYS_FAIL))
    assert safe_text("a☃b") == "a?b"


# -- safe_print ------------------------------------------------------------

def test_safe_print_writes_args_and_forwards_kwargs(capsys):
    safe_print("hello", 42)
    assert capsys.readouterr().out == "hello 42\n"


def test_safe_print_converts_args_with_ascii_stdout(monkeypatch):
    capture = _AsciiCapture()
    monkeypatch.setattr(sys, "stdout", capture)
    safe_print("a☃b", 7, sep="|", end="!")
    assert capture.getvalue() == "a?b|7!"


# -- _reconfigure ----------------------------------------------------------

def test_reconfigure_none_returns_none():
    assert _reconfigure(None) is None


def test_reconfigure_prefers_stream_reconfigure():
    stream = _Reconfigurable()
    assert _reconfigure(stream) is stream
    assert stream.calls == [{"errors": "replace"}]


def test_reconfigure_without_reconfigure_and_no_buffer_returns_stream():
    stream = object()
    assert _reconfigure(stream) is stream


def test_reconfigure_value_error_without_buffer_returns_stream():
    class _NoBuffer(object):
        encoding = "utf-8"

        def reconfigure(self, **kwargs):
            raise ValueError("closed")

    stream = _NoBuffer()
    assert _reconfigure(stream) is stream


def test_reconfigure_wraps_buffer_with_replace_errors():
    stream = _BytesStream(encoding="ascii")
    wrapped = _reconfigure(stream)
    assert wrapped is not stream
    assert isinstance(wrapped, io.TextIOWrapper)
    assert wrapped.encoding == "ascii"
    assert wrapped.errors == "replace"
    wrapped.write("a☃b")
    wrapped.flush()
    assert stream.buffer.getvalue() == b"a?b"


def test_reconfigure_defaults_to_utf8_when_stream_has_no_encoding():
    stream = _BytesStream(encoding=None)
    wrapped = _reconfigure(stream)
    assert wrapped is not stream
    assert wrapped.encoding == "utf-8"
    wrapped.write("中文")
    wrapped.flush()
    assert stream.buffer.getvalue() == "中文".encode("utf-8")


def test_reconfigure_wrap_failure_returns_original_stream():
    closed = io.BytesIO()
    closed.close()
    stream = _BytesStream(encoding="utf-8", buffer=closed)
    assert _reconfigure(stream) is stream


# -- configure_stdio -------------------------------------------------------

def test_configure_stdio_replaces_only_reconfigured_streams(monkeypatch):
    out = _Reconfigurable()
    err = _Reconfigurable(fail=True)
    err.encoding = "ascii"
    err.buffer = io.BytesIO()
    monkeypatch.setattr(sys, "stdout", out)
    monkeypatch.setattr(sys, "stderr", err)

    configure_stdio()

    assert sys.stdout is out
    assert out.calls == [{"errors": "replace"}]
    assert sys.stderr is not err
    assert isinstance(sys.stderr, io.TextIOWrapper)
    sys.stderr.write("a☃b")
    sys.stderr.flush()
    assert err.buffer.getvalue() == b"a?b"


def test_configure_stdio_tolerates_missing_streams(monkeypatch):
    monkeypatch.setattr(sys, "stdout", None)
    monkeypatch.setattr(sys, "stderr", None)
    configure_stdio()
    assert sys.stdout is None
    assert sys.stderr is None
