"""gate.configio：配置/规则 JSON 的定位、读取与必填字段校验。"""

import json

import pytest

from gate.configio import find_config, load_json, load_rules


def _write_json(path, data):
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps(data), encoding="utf-8")
    return str(path)


def test_find_config_explicit_path_wins(tmp_path):
    explicit = str(tmp_path / "whatever.json")
    repo = tmp_path / "repo"
    _write_json(repo / "rules.json", {})
    assert find_config(str(repo), "rules.json", explicit=explicit) == explicit


def test_find_config_prefers_repo_root_over_tools(tmp_path):
    root = tmp_path / "repo"
    _write_json(root / "rules.json", {})
    _write_json(root / "gates" / "common" / "config" / "rules.json", {})
    assert find_config(str(root), "rules.json", explicit="") == str(
        root / "rules.json")


def test_find_config_does_not_search_parent_dir(tmp_path):
    root = tmp_path / "repo"
    _write_json(tmp_path / "rules.json", {})
    assert find_config(str(root), "rules.json") == str(root / "rules.json")


def test_find_config_finds_tools_dir_candidate(tmp_path):
    root = tmp_path / "repo"
    _write_json(root / "gates" / "common" / "config" / "rules.json", {})
    assert find_config(str(root), "rules.json") == str(
        root / "gates" / "common" / "config" / "rules.json")


def test_find_config_name_starting_with_tools_skips_tools_insert(tmp_path):
    root = tmp_path / "repo"
    name = "gates/header_invocation/config/rules.json"
    _write_json(root / "gates" / "common" / "config" / "rules.json",
                {"decoy": True})
    expected = _write_json(root / "gates" / "header_invocation" / "config"
                           / "rules.json", {})
    assert find_config(str(root), name) == expected


def test_find_config_returns_first_candidate_when_none_exists(tmp_path):
    root = tmp_path / "repo"
    root.mkdir()
    assert find_config(str(root), "rules.json") == str(root / "rules.json")


def test_load_json_reads_utf8(tmp_path):
    path = tmp_path / "data.json"
    path.write_text('{"key": "值", "num": 3}', encoding="utf-8")
    assert load_json(str(path)) == {"key": "值", "num": 3}


def test_load_json_invalid_json_raises(tmp_path):
    path = tmp_path / "bad.json"
    path.write_text("{not json", encoding="utf-8")
    with pytest.raises(ValueError):
        load_json(str(path))


def test_load_rules_reads_and_validates_keys(tmp_path):
    root = tmp_path / "repo"
    path = _write_json(root / "rules.json", {"a": 1, "b": [2]})
    data, found = load_rules("tool_x", str(root), "rules.json",
                             keys=("a", "b"))
    assert data == {"a": 1, "b": [2]}
    assert found == path


def test_load_rules_explicit_path_without_keys(tmp_path):
    data_in = {"anything": True}
    path = _write_json(tmp_path / "explicit.json", data_in)
    data, found = load_rules("tool_x", str(tmp_path / "no-repo"), "rules.json",
                             explicit=path)
    assert data == data_in
    assert found == path


def test_load_rules_missing_file_exits(tmp_path, capsys):
    root = tmp_path / "repo"
    root.mkdir()
    expected = str(root / "rules.json")
    with pytest.raises(SystemExit) as exc:
        load_rules("tool_x", str(root), "rules.json")
    assert exc.value.code == 2
    msg = capsys.readouterr().err
    assert "[tool_x] ERROR: 找不到规则文件" in msg
    assert expected in msg


def test_load_rules_missing_required_key_exits(tmp_path, capsys):
    root = tmp_path / "repo"
    path = _write_json(root / "rules.json", {"a": 1})
    with pytest.raises(SystemExit) as exc:
        load_rules("tool_x", str(root), "rules.json", keys=("a", "b"))
    assert exc.value.code == 2
    msg = capsys.readouterr().err
    assert "[tool_x] ERROR: 规则文件缺少字段 'b'" in msg
    assert path in msg


def test_load_rules_invalid_json_exits_usage(tmp_path, capsys):
    root = tmp_path / "repo"
    root.mkdir()
    path = root / "rules.json"
    path.write_text("{bad", encoding="utf-8")
    with pytest.raises(SystemExit) as exc:
        load_rules("tool_x", str(root), "rules.json")
    assert exc.value.code == 2
    assert "无法解析规则文件" in capsys.readouterr().err
