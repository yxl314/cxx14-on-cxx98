"""gate.console：终端编码安全（safe_text / safe_print / configure_stdio）。"""

import codecs
import io
import sys
from types import SimpleNamespace

from gate.console import (_reconfigure, configure_stdio, safe_print, safe_text)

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


class _Reconfigurable:
    def __init__(self, fail=False):
        self.encoding = "utf-8"
        self.calls = []
        self.fail = fail

    def reconfigure(self, **kwargs):
        self.calls.append(kwargs)
        if self.fail:
            raise ValueError("cannot reconfigure")


class _AsciiCapture(io.StringIO):
    encoding = "ascii"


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


def test_safe_print_writes_args_and_forwards_kwargs(capsys):
    safe_print("hello", 42)
    assert capsys.readouterr().out == "hello 42\n"


def test_safe_print_converts_args_with_ascii_stdout(monkeypatch):
    capture = _AsciiCapture()
    monkeypatch.setattr(sys, "stdout", capture)
    safe_print("a☃b", 7, sep="|", end="!")
    assert capture.getvalue() == "a?b|7!"


def test_reconfigure_none_returns_none():
    assert _reconfigure(None) is None


def test_reconfigure_prefers_stream_reconfigure():
    stream = _Reconfigurable()
    assert _reconfigure(stream) is stream
    assert stream.calls == [{"errors": "replace"}]


def test_reconfigure_without_reconfigure_returns_stream():
    stream = object()
    assert _reconfigure(stream) is stream


def test_reconfigure_value_error_returns_stream():
    class _NoReconfigure:
        encoding = "utf-8"

        def reconfigure(self, **kwargs):
            raise ValueError("closed")

    stream = _NoReconfigure()
    assert _reconfigure(stream) is stream


def test_configure_stdio_reconfigures_stdout_and_stderr(monkeypatch):
    out = _Reconfigurable()
    err = _Reconfigurable()
    monkeypatch.setattr(sys, "stdout", out)
    monkeypatch.setattr(sys, "stderr", err)

    configure_stdio()

    assert sys.stdout is out
    assert sys.stderr is err
    assert out.calls == [{"errors": "replace"}]
    assert err.calls == [{"errors": "replace"}]


def test_configure_stdio_tolerates_missing_streams(monkeypatch):
    monkeypatch.setattr(sys, "stdout", None)
    monkeypatch.setattr(sys, "stderr", None)
    configure_stdio()
    assert sys.stdout is None
    assert sys.stderr is None
