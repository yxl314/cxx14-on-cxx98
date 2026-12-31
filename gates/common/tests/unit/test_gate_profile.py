"""gate.profile：项目档案默认值、候选路径与加载/失败语义。"""

import json
import os

import pytest

from gate import profile
from gate.profile import (DEFAULT_PROFILE, ENV_VAR, Profile, _candidate_paths,
                          load)


def _write_profile(path, data):
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps(data, ensure_ascii=False), encoding="utf-8")
    return str(path)


@pytest.fixture
def isolated_profiles(tmp_path, monkeypatch):
    """把内置档案目录指向临时目录并清掉环境变量，避免依赖仓库真实档案。"""
    builtin = tmp_path / "builtin"
    builtin.mkdir()
    monkeypatch.setattr(profile, "_PROFILES_DIR", str(builtin))
    monkeypatch.delenv(ENV_VAR, raising=False)
    return builtin


def test_profile_defaults_and_accessors():
    prof = Profile("demo", {"package": "pkgx"}, "/p/pkgx.json")
    assert prof.name == "demo"
    assert prof.path == "/p/pkgx.json"
    assert prof.package == "pkgx"
    assert prof.get("package") == "pkgx"
    assert prof.get("missing") is None
    assert prof.get("missing", "dflt") == "dflt"
    assert prof.modules == []
    assert prof.modules is not prof.modules
    assert prof.umbrella == ""
    assert prof.detail_dir == "detail"
    assert prof.top_allowed_files == set()
    assert prof.contract_dir == "docs/test-contract"
    assert prof.contract() == "docs/test-contract"
    assert prof.contract("a", "b") == os.path.join(
        "docs/test-contract", "a", "b")
    assert prof.consumer_dirs == ["tests", "src"]
    assert prof.version_macro_prefix == ""
    assert prof.test("unit_dir") is None
    assert prof.test("unit_dir", "fallback") == "fallback"


def test_profile_overrides_and_test_subtable():
    data = {
        "package": "pkgx",
        "modules": ["algorithm", "tuple"],
        "umbrella": "pkgx/pkgx.hpp",
        "top_allowed_files": ["a.hpp", "b.hpp"],
        "version_header": "ver.hpp",
        "detail_dir": "detail_x",
        "consumer_dirs": ["tests"],
        "contract_dir": "contracts",
        "version_macro_prefix": "PKGX_",
        "test": {"unit_dir": "u", "target_prefix": "t_"},
    }
    prof = Profile("pkgx", data)
    assert prof.modules == ["algorithm", "tuple"]
    assert prof.umbrella == "pkgx/pkgx.hpp"
    assert prof.top_allowed_files == {"a.hpp", "b.hpp"}
    assert prof.detail_dir == "detail_x"
    assert prof.consumer_dirs == ["tests"]
    assert prof.contract_dir == "contracts"
    assert prof.contract("x.md") == os.path.join("contracts", "x.md")
    assert prof.version_macro_prefix == "PKGX_"
    assert prof.get("version_header") == "ver.hpp"
    assert prof.test("unit_dir") == "u"
    assert prof.test("missing") is None


def test_candidate_paths_without_special_name(isolated_profiles, tmp_path):
    builtin = str(isolated_profiles)
    repo = str(tmp_path / "repo")
    assert _candidate_paths("plain", None) == [
        os.path.join(builtin, "plain.json")]
    assert _candidate_paths("plain", repo) == [
        os.path.join(repo, "gates", "common", "gate", "profiles", "plain.json"),
        os.path.join(builtin, "plain.json"),
    ]


def test_candidate_paths_json_name_and_separator(isolated_profiles, tmp_path,
                                                 monkeypatch):
    monkeypatch.chdir(tmp_path)
    builtin = str(isolated_profiles)
    assert _candidate_paths("rel.json", None)[0] == str(tmp_path / "rel.json")
    sep_name = "sub" + os.sep + "prof"
    repo = str(tmp_path / "repo")
    paths = _candidate_paths(sep_name, repo)
    assert paths[0] == os.path.abspath(sep_name)
    assert paths[1] == os.path.join(repo, "gates", "common", "gate", "profiles",
                                    sep_name + ".json")
    assert paths[2] == os.path.join(builtin, sep_name + ".json")


def test_load_explicit_absolute_path(isolated_profiles, tmp_path):
    path = _write_profile(tmp_path / "custom.json",
                          {"package": "custompkg", "modules": ["x"]})
    prof = load(path)
    assert prof.name == path
    assert prof.path == path
    assert prof.package == "custompkg"
    assert prof.modules == ["x"]


def test_load_relative_json_name(isolated_profiles, tmp_path, monkeypatch):
    monkeypatch.chdir(tmp_path)
    path = _write_profile(tmp_path / "rel.json", {"package": "relpkg"})
    prof = load("rel.json")
    assert prof.package == "relpkg"
    assert prof.path == path


def test_load_repo_profile_takes_precedence(isolated_profiles, tmp_path):
    repo = tmp_path / "repo"
    repo_path = _write_profile(
        repo / "gates" / "common" / "gate" / "profiles" / "cxx14.json",
        {"package": "fromrepo"})
    _write_profile(isolated_profiles / "cxx14.json", {"package": "frombuiltin"})
    prof = load("cxx14", repo=str(repo))
    assert prof.package == "fromrepo"
    assert prof.path == repo_path


def test_load_falls_back_to_builtin_profile(isolated_profiles, tmp_path):
    repo = tmp_path / "repo"
    repo.mkdir()
    builtin_path = _write_profile(isolated_profiles / "cxx14.json",
                                  {"package": "frombuiltin"})
    prof = load("cxx14", repo=str(repo))
    assert prof.package == "frombuiltin"
    assert prof.path == builtin_path


def test_load_uses_env_var_then_default_profile(isolated_profiles, monkeypatch):
    _write_profile(isolated_profiles / "cxx14.json",
                   {"package": "builtin-default"})
    _write_profile(isolated_profiles / "envp.json", {"package": "envpkg"})
    assert DEFAULT_PROFILE == "cxx14"
    prof = load()
    assert prof.name == DEFAULT_PROFILE
    assert prof.package == "builtin-default"
    monkeypatch.setenv(ENV_VAR, "envp")
    prof = load()
    assert prof.name == "envp"
    assert prof.package == "envpkg"


def test_load_explicit_name_overrides_env_var(isolated_profiles, monkeypatch):
    _write_profile(isolated_profiles / "cxx14.json", {"package": "explicit"})
    _write_profile(isolated_profiles / "envp.json", {"package": "env"})
    monkeypatch.setenv(ENV_VAR, "envp")
    prof = load("cxx14")
    assert prof.package == "explicit"


def test_load_missing_profile_exits_with_tried_paths(isolated_profiles,
                                                     tmp_path, capsys):
    repo = tmp_path / "repo"
    repo.mkdir()
    with pytest.raises(SystemExit) as exc:
        load("nope", repo=str(repo))
    assert exc.value.code == 2
    msg = capsys.readouterr().err
    assert "找不到项目档案 'nope'" in msg
    assert os.path.join(str(repo), "gates", "common", "gate", "profiles",
                        "nope.json") in msg
    assert os.path.join(str(isolated_profiles), "nope.json") in msg


def test_load_missing_package_key_exits(isolated_profiles, capsys):
    bad = _write_profile(isolated_profiles / "bad.json", {"modules": []})
    with pytest.raises(SystemExit) as exc:
        load("bad")
    assert exc.value.code == 2
    msg = capsys.readouterr().err
    assert "档案缺少必填键 package" in msg
    assert bad in msg


def test_load_invalid_profile_json_exits_usage(isolated_profiles, capsys):
    bad = isolated_profiles / "badjson.json"
    bad.write_text("{bad", encoding="utf-8")
    with pytest.raises(SystemExit) as exc:
        load("badjson")
    assert exc.value.code == 2
    assert "无法解析项目档案" in capsys.readouterr().err
