"""state 单测：provenance 落盘/读取、源标识校验（默认只警告）。"""

from __future__ import absolute_import

import io
import os

from conftest import make_combo, make_tc

from runtests import builder
from runtests import state as state_mod


def _state(**over):
    data = {"combo": "g++-64-O2", "cxx": "g++", "bits": 64, "opt": 2,
            "generator": "Ninja", "src_id": "abc123", "cmake_version": "3.22",
            "compiler_version_line": "g++ (GCC) 11.0.0",
            "flags_release": "-O2 -DNDEBUG", "extra_cmake_args": [],
            "built_utc": "2026-01-01T00:00:00Z",
            "rc": {"cfg": 0, "build": 0}}
    data.update(over)
    return data


def test_write_then_read_roundtrip(tmp_path):
    path = state_mod.write_state(str(tmp_path), _state())
    got = state_mod.read_state(str(tmp_path))
    assert got["combo"] == "g++-64-O2" and got["rc"]["cfg"] == 0
    assert os.path.basename(path) == state_mod.STATE_FILE


def test_state_file_is_utf8_and_key_sorted(tmp_path):
    state_mod.write_state(str(tmp_path), _state(combo="格-64-O2"))
    raw = io.open(state_mod.state_path(str(tmp_path)), encoding="utf-8")
    text = raw.read()
    raw.close()
    assert "格-64-O2" in text                 # 中文不转 \uXXXX
    assert text.index('"bits"') < text.index('"combo"')   # sort_keys 稳定


def test_read_state_missing_is_none(tmp_path):
    assert state_mod.read_state(str(tmp_path / "nope")) is None


def test_read_state_corrupt_is_none(tmp_path):
    path = state_mod.state_path(str(tmp_path))
    io.open(path, "w", encoding="utf-8").write("{ not json")
    assert state_mod.read_state(str(tmp_path)) is None


def test_source_id_uses_marker_without_git(tmp_path, monkeypatch):
    monkeypatch.setattr(state_mod, "_run_quiet", lambda cmd, cwd: None)
    assert state_mod.source_id(str(tmp_path)) == "unknown"
    io.open(os.path.join(str(tmp_path), state_mod.SRC_ID_FILE), "w",
            encoding="utf-8").write("rev-2026-12-30\n")
    assert state_mod.source_id(str(tmp_path)) == "rev-2026-12-30"


def test_source_id_prefers_git_describe(tmp_path, monkeypatch):
    monkeypatch.setattr(state_mod, "_run_quiet",
                        lambda cmd, cwd: "v2.0.0-3-gabc"
                        if "describe" in cmd else "deadbeef")
    assert state_mod.source_id(str(tmp_path)) == "v2.0.0-3-gabc"


def test_check_state_match_has_no_notes(tmp_path):
    state_mod.write_state(str(tmp_path), _state())
    state, notes = state_mod.check_state(str(tmp_path), "abc123")
    assert state and notes == []


def test_check_state_mismatch_warns_not_raises(tmp_path):
    # 规格：不一致只**警告**（默认不阻断复跑旧产物的场景）
    state_mod.write_state(str(tmp_path), _state())
    _st, notes = state_mod.check_state(str(tmp_path), "zzz999")
    assert len(notes) == 1 and "源标识不一致" in notes[0]


def test_check_state_missing_state_notes(tmp_path):
    state, notes = state_mod.check_state(str(tmp_path / "x"), "abc")
    assert state is None and any("缺" in n for n in notes)


def test_check_state_unknown_current_skips_comparison(tmp_path):
    # 当前源拿不到标识（无 git 无 marker）→ 不做无意义比对
    state_mod.write_state(str(tmp_path), _state())
    _st, notes = state_mod.check_state(str(tmp_path), "unknown")
    assert notes == []


def test_make_state_records_flags_release(tmp_path, monkeypatch):
    monkeypatch.setattr(state_mod, "source_id", lambda root: "sid")
    monkeypatch.setattr(builder, "cmake_version", lambda cmake=None: (3, 22))
    res = builder.BuildResult(make_combo(opt=1), str(tmp_path),
                              make_tc())
    res.rc_cfg, res.rc_build = 0, 0
    st = builder.make_state(make_combo(opt=1), make_tc(), "cmake", "Ninja",
                            "ON", [], res, str(tmp_path))
    assert st["flags_release"] == "-O1 -DNDEBUG"
    assert st["src_id"] == "sid" and st["cmake_version"] == "3.22"


def test_write_state_keeps_whitelisted_fields_only(tmp_path):
    """write_state 按 FIELDS 白名单落盘：漏登记的新字段会被静默丢掉。

    这条测试钉住 infra 已登记（曾经的回归点），并验证未知键不入档。
    """
    data = _state(infra="ON")
    data["unknown_key"] = "不应落盘"
    state_mod.write_state(str(tmp_path), data)
    got = state_mod.read_state(str(tmp_path))
    assert got["infra"] == "ON"
    assert "unknown_key" not in got
