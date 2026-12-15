# -*- coding: utf-8 -*-
"""`tools/api_diff.py` 单元测试。

全部使用合成 JSON payload / 临时文件，不触发 api_inventory / libclang。
"""

from __future__ import print_function

import builtins
import importlib.util
import json
import os
import sys
import types

import pytest


def _load_tool(filename, module_name):
    """按 coverage 的 `--cov=tools/<file>.py` 模块名加载工具源码。

    coverage 7.18 会把非目录的 --cov 值当作模块名；用该模块名加载后，
    给定覆盖率命令才能匹配并统计到本文件。
    """

    root = os.path.dirname(os.path.dirname(os.path.dirname(
        os.path.abspath(__file__))))
    path = os.path.join(root, filename)
    spec = importlib.util.spec_from_file_location(module_name, path)
    module = importlib.util.module_from_spec(spec)
    sys.modules[module_name] = module
    spec.loader.exec_module(module)
    return module


def _run_as_main(module, module_name):
    path = module.__file__
    with open(path, "r", encoding="utf-8") as handle:
        source = handle.read()
    namespace = {
        "__name__": "__main__",
        "__file__": path,
        "__spec__": types.SimpleNamespace(name=module_name),
    }
    with pytest.raises(SystemExit) as exc:
        exec(compile(source, path, "exec"), namespace)
    return exc.value


api_diff = _load_tool("api_diff.py", "tools/api_diff.py")


def _payload(*symbols):
    return {"module": "m", "surface": "target", "count": len(symbols),
            "symbols": list(symbols)}


def _symbol(qualname, kind="function", signature=""):
    return {"qualname": qualname, "kind": kind, "signature": signature}


def _result(module, **overrides):
    result = {
        "module": module,
        "reference": 3,
        "target": 4,
        "missing": [],
        "missing_exempt": 0,
        "extra": [],
        "extra_allowed": 0,
        "mismatch": [],
        "top_missing": [],
        "member_missing": [],
        "top_extra": [],
        "member_extra": [],
        "top_mismatch": [],
        "member_mismatch": [],
    }
    result.update(overrides)
    return result


def _emit_args(**overrides):
    values = dict(json=False, gate=False, strict_extra=False,
                  strict_mismatch=False, report="", check_report=False)
    values.update(overrides)
    return types.SimpleNamespace(**values)


def _write_json(path, payload):
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps(payload, ensure_ascii=False), encoding="utf-8")


# ---------------------------------------------------------------------------
# 规范化 / 索引
# ---------------------------------------------------------------------------


def test_load_json_uses_json_loads(tmp_path):
    path = tmp_path / "payload.json"
    path.write_text('{"键": [1, 2]}', encoding="utf-8")
    assert api_diff._load_json(str(path)) == {"键": [1, 2]}


@pytest.mark.parametrize("text,expected", [
    ("plain", "plain"),
    ("vector<int>", "vector"),
    ("pair<int, vector<double>>", "pair"),
    ("map<int, pair<char, long>>", "map"),
    ("vector<int>::iterator", "vector::iterator"),
    ("a<b>c<d>", "ac"),
])
def test_strip_template_args(text, expected):
    assert api_diff._strip_template_args(text) == expected


@pytest.mark.parametrize("qualname,expected", [
    ("std::vector<int>", "vector"),
    ("cxx14::Widget", "Widget"),
    ("cxx14::ns::Thing", "ns::Thing"),
    ("plain::Name", "plain::Name"),
    ("std::pair<int, int>", "pair"),
    ("cxx14::Wrapper<int>", "Wrapper"),
    ("vector<int>::iterator", "vector::iterator"),
    ("foo::std::Bar", "foo::std::Bar"),
])
def test_norm(qualname, expected):
    assert api_diff._norm(qualname) == expected


def test_match_any_handles_empty_and_short_circuit():
    assert api_diff._match_any("foo", []) is False
    assert api_diff._match_any("foo", ["bar", "f*"]) is True
    assert api_diff._match_any("foo", ["f*", "bar"]) is True
    assert api_diff._match_any("foo", ["bar", "baz"]) is False
    assert api_diff._match_any("foo_bar", ["foo_*"]) is True


def test_index_merges_signatures_and_defaults():
    index = api_diff._index([
        _symbol("std::vector<X>::push_back", "member", "void(X)"),
        _symbol("std::vector<X>::push_back", "member", "void(X)"),
        _symbol("std::vector<X>::push_back", "member", "void(X&&)"),
        _symbol("cxx14::Widget", "class"),
    ])
    assert index[("vector::push_back", "member")] == {"void(X)", "void(X&&)"}
    assert index[("Widget", "class")] == {""}
    assert api_diff._index([]) == {}


def test_name_kinds_groups_names():
    index = api_diff._index([
        _symbol("std::foo", "function"),
        _symbol("std::foo", "class"),
        _symbol("std::bar", "variable"),
    ])
    assert api_diff._name_kinds(index) == {
        "foo": {"function", "class"},
        "bar": {"variable"},
    }


@pytest.mark.parametrize("ref_kind,tgt_kind,expected", [
    ("class", "class", True),
    ("enum", "class", True),
    ("class", "enum", True),
    ("class", "alias", True),
    ("function", "alias", True),
    ("enum", "alias", True),
    ("variable", "alias", True),
    ("alias", "alias", True),
    ("alias", "class", True),
    ("alias", "function", True),
    ("alias", "enum", True),
    ("alias", "variable", True),
    ("function", "class", False),
    ("member", "class", False),
    ("member", "alias", False),
    ("alias", "member", False),
    ("class", "member", False),
    ("variable", "function", False),
])
def test_kind_compatible(ref_kind, tgt_kind, expected):
    assert api_diff._kind_compatible(ref_kind, tgt_kind) is expected


# ---------------------------------------------------------------------------
# missing / extra / mismatch
# ---------------------------------------------------------------------------


def test_exempt_matches_full_qualname_then_basename():
    assert api_diff._exempt("std::detail::helper", "function", []) is False
    assert api_diff._exempt(
        "std::detail::helper", "function", ["std::detail::*"]) is True
    assert api_diff._exempt(
        "std::vector::push_back", "member", ["push_back"]) is True
    assert api_diff._exempt(
        "std::vector::push_back", "member", ["pop_back"]) is False


@pytest.mark.parametrize("key,expected", [
    (("vector::push_back", "member"), True),
    (("vector::size", "field"), True),
    (("foo", "member"), True),
    (("foo", "class"), False),
    (("foo::bar", "function"), True),
    (("foo", "function"), False),
])
def test_member_level(key, expected):
    assert api_diff._member_level(key) is expected


def test_missing_items_skips_present_compatible_and_exempt():
    ref = api_diff._index([
        _symbol("std::foo", "function", "int()"),
        _symbol("std::bar", "class"),
        _symbol("std::baz", "enum"),
        _symbol("std::qux", "function", "void()"),
        _symbol("std::wrong", "class"),
        _symbol("std::exempt_me", "function", "void()"),
        _symbol("std::exempt_ns::thing", "function", "void()"),
        _symbol("std::gone", "function", "void()"),
    ])
    missing_src = api_diff._index([
        _symbol("std::foo", "function", "int()"),
        _symbol("std::bar", "alias"),
        _symbol("std::baz", "class"),
        _symbol("std::qux", "variable"),
        _symbol("std::wrong", "function", "void()"),
    ])
    missing, exempt = api_diff._missing_items(
        ref, missing_src, ["exempt_me", "thing"])
    assert exempt == 2
    assert missing == [
        {"qualname": "gone", "kind": "function"},
        {"qualname": "qux", "kind": "function"},
        {"qualname": "wrong", "kind": "class"},
    ]


def test_extra_items_skips_present_compatible_and_allowed():
    ref = api_diff._index([
        _symbol("std::foo", "function", "int()"),
        _symbol("std::bar", "class"),
        _symbol("std::baz", "enum"),
        _symbol("std::gone", "function", "void()"),
    ])
    tgt = api_diff._index([
        _symbol("cxx14::foo", "alias"),
        _symbol("cxx14::bar", "alias"),
        _symbol("cxx14::baz", "class"),
        _symbol("cxx14::gone", "function", "void()"),
        _symbol("cxx14::new_var", "variable"),
        _symbol("cxx14::allowed_thing", "class"),
        _symbol("cxx14::group::widget", "function", "void()"),
        _symbol("cxx14::extra_fn", "function", "void()"),
    ])
    extra, allowed = api_diff._extra_items(
        ref, tgt, ["allowed_*", "widget"])
    assert allowed == 2
    assert extra == [
        {"qualname": "extra_fn", "kind": "function"},
        {"qualname": "new_var", "kind": "variable"},
    ]


def test_mismatch_items_compares_only_non_empty_signatures():
    ref = {
        ("sig_same", "function"): {"int(int)"},
        ("sig_diff", "function"): {"int()", "void()"},
        ("sig_diff", "class"): {""},
        ("only_ref", "function"): {"void()"},
        ("empty_ref", "function"): {""},
        ("empty_both", "function"): {""},
        ("three_diff", "function"): {"a()", "b()", "c()", "d()"},
        ("empty_tgt", "function"): {"int()"},
        ("reordered", "function"): {"x()", "y()"},
    }
    tgt = {
        ("sig_same", "function"): {"int(int)"},
        ("sig_diff", "function"): {"long()"},
        ("sig_diff", "class"): {""},
        ("only_tgt", "function"): {"void()"},
        ("empty_ref", "function"): {"x()"},
        ("empty_both", "function"): {""},
        ("three_diff", "function"): {"z()"},
        ("empty_tgt", "function"): {""},
        ("reordered", "function"): {"y()", "x()"},
    }
    mismatch = api_diff._mismatch_items(ref, tgt)
    assert mismatch == [
        {"qualname": "sig_diff", "kind": "function",
         "reference": ["int()", "void()"], "target": ["long()"]},
        {"qualname": "three_diff", "kind": "function",
         "reference": ["a()", "b()", "c()"], "target": ["z()"]},
    ]


def test_split_levels_separates_member_and_top_items():
    items = [
        {"qualname": "foo", "kind": "function"},
        {"qualname": "vector::push_back", "kind": "member"},
        {"qualname": "vector::data", "kind": "field"},
        {"qualname": "ns::bar", "kind": "function"},
        {"qualname": "Widget", "kind": "class"},
    ]
    top, members = api_diff._split_levels(items)
    assert top == [
        {"qualname": "foo", "kind": "function"},
        {"qualname": "Widget", "kind": "class"},
    ]
    assert members == [
        {"qualname": "vector::push_back", "kind": "member"},
        {"qualname": "vector::data", "kind": "field"},
        {"qualname": "ns::bar", "kind": "function"},
    ]


# ---------------------------------------------------------------------------
# 单模块对账
# ---------------------------------------------------------------------------


def _diff_cfg():
    return {
        "modules": {
            "m": {
                "exempt_missing": ["mod_exempt"],
                "allowed_extra": ["mod_extra*"],
            },
        },
        "exempt_missing": ["global_exempt"],
        "allowed_extra": ["global_extra*"],
    }


def test_diff_module_merges_config_exemptions_and_classifies_levels():
    ref = _payload(
        _symbol("std::foo", "function", "int()"),
        _symbol("std::bar", "class"),
        _symbol("std::mod_exempt", "function", "void()"),
        _symbol("std::global_exempt", "function", "void()"),
        _symbol("std::vector", "class"),
    )
    tgt = _payload(
        _symbol("cxx14::foo", "function", "long()"),
        _symbol("cxx14::vector", "class"),
        _symbol("cxx14::mod_extra_one", "function", "void()"),
        _symbol("cxx14::global_extra_two", "function", "void()"),
        _symbol("cxx14::extra_ns::leaf", "function", "void()"),
        _symbol("cxx14::top_extra_fn", "function", "void()"),
    )
    result = api_diff._diff_module("m", ref, tgt, _diff_cfg())
    assert result["module"] == "m"
    assert result["reference"] == 5
    assert result["target"] == 6
    assert result["missing"] == [{"qualname": "bar", "kind": "class"}]
    assert result["missing_exempt"] == 2
    assert result["top_missing"] == [{"qualname": "bar", "kind": "class"}]
    assert result["member_missing"] == []
    assert result["extra"] == [
        {"qualname": "extra_ns::leaf", "kind": "function"},
        {"qualname": "top_extra_fn", "kind": "function"},
    ]
    assert result["extra_allowed"] == 2
    assert result["top_extra"] == [
        {"qualname": "top_extra_fn", "kind": "function"}]
    assert result["member_extra"] == [
        {"qualname": "extra_ns::leaf", "kind": "function"}]
    assert result["mismatch"] == [{
        "qualname": "foo", "kind": "function",
        "reference": ["int()"], "target": ["long()"]}]
    assert result["top_mismatch"] == result["mismatch"]
    assert result["member_mismatch"] == []


def test_diff_module_uses_missing_payload_and_missing_module_cfg():
    ref = _payload(_symbol("std::foo", "function", "int()"))
    tgt = _payload(
        _symbol("cxx14::foo", "function", "int()"),
        _symbol("cxx14::bar", "function", "void()"),
    )
    umbrella = _payload(_symbol("std::foo", "function", "int()"))
    cfg = {"modules": {}, "exempt_missing": [], "allowed_extra": []}
    result = api_diff._diff_module(
        "ext", ref, tgt, cfg, missing_payload=umbrella)
    assert result["missing"] == []
    assert result["top_extra"] == [{"qualname": "bar", "kind": "function"}]
    assert result["reference"] == 1
    assert result["target"] == 2


@pytest.mark.parametrize("ref_symbols,tgt_symbols,message", [
    ([], [_symbol("cxx14::x")], "m 的 reference 清单为空"),
    ([_symbol("std::x")], [], "m 的 target 清单为空"),
])
def test_diff_module_rejects_empty_surfaces(ref_symbols, tgt_symbols,
                                            message):
    with pytest.raises(api_diff._DataError) as exc:
        api_diff._diff_module(
            "m", {"symbols": ref_symbols}, {"symbols": tgt_symbols},
            {"modules": {}})
    assert str(exc.value) == message


# ---------------------------------------------------------------------------
# surface / umbrella 读取
# ---------------------------------------------------------------------------


def _write_surface(root, module, surface, payload):
    _write_json(root / "data" / "api" / ("%s-%s.json" % (module, surface)),
                payload)


def test_load_surface_missing_valid_and_corrupt(tmp_path):
    repo = str(tmp_path)
    assert api_diff._load_surface(repo, "m", "target", "data/api") is None
    _write_surface(tmp_path, "m", "target", _payload(_symbol("cxx14::x")))
    assert api_diff._load_surface(repo, "m", "target", "data/api") == \
        _payload(_symbol("cxx14::x"))
    (tmp_path / "data" / "api" / "m-reference.json").write_text(
        "{not json", encoding="utf-8")
    with pytest.raises(api_diff._DataError) as exc:
        api_diff._load_surface(repo, "m", "reference", "data/api")
    assert "m-reference.json" in str(exc.value)


def test_load_surface_wraps_oserror(tmp_path, monkeypatch):
    repo = str(tmp_path)
    _write_surface(tmp_path, "m", "target", _payload())

    def fake_load(path):
        raise OSError("denied")

    monkeypatch.setattr(api_diff, "_load_json", fake_load)
    with pytest.raises(api_diff._DataError) as exc:
        api_diff._load_surface(repo, "m", "target", "data/api")
    assert "denied" in str(exc.value)


def test_load_umbrella_missing_valid_and_corrupt(tmp_path):
    repo = str(tmp_path)
    assert api_diff._load_umbrella(repo, "data/api") is None
    _write_surface(tmp_path, "umbrella", "target", {"count": 0})
    assert api_diff._load_umbrella(repo, "data/api") == {"count": 0}
    (tmp_path / "data" / "api" / "umbrella-target.json").write_text(
        "oops", encoding="utf-8")
    with pytest.raises(api_diff._DataError):
        api_diff._load_umbrella(repo, "data/api")


# ---------------------------------------------------------------------------
# 报告生成 / 报告校验
# ---------------------------------------------------------------------------


def test_report_markdown_renders_extension_sections_and_truncation():
    extension = _result("move", extension=True, reference=0, target=106)
    mismatch_items = [
        {"qualname": "mismatch_%03d" % index, "kind": "function",
         "reference": ["a()"], "target": ["b()"]}
        for index in range(101)
    ]
    big = _result(
        "big",
        top_missing=[{"qualname": "missing_%03d" % index, "kind": "function"}
                     for index in range(205)],
        member_missing=[{"qualname": "member", "kind": "member"}] * 1,
        top_extra=[{"qualname": "extra", "kind": "function"}],
        member_extra=[{"qualname": "mextra", "kind": "member"}] * 2,
        top_mismatch=[{"qualname": "tm", "kind": "function"}] * 2,
        mismatch=mismatch_items,
    )
    empty = _result("empty")
    small = _result(
        "small",
        top_missing=[{"qualname": "only", "kind": "function"}],
        top_extra=[{"qualname": "allowed", "kind": "class"}],
        mismatch=[{"qualname": "foo", "kind": "function",
                   "reference": ["int()"], "target": ["long()"]}],
    )
    markdown = api_diff._report_markdown(
        [extension, big, empty, small], "repo")
    assert markdown.startswith("# API 清单对账报告")
    assert "| move（扩展） | - | 106 | - | - | - | - | - |" in markdown
    assert "| big | 3 | 4 | 205 | 1 | 1 | 2 | 2 |" in markdown
    assert "### 未豁免缺失（顶层）（205）" in markdown
    assert "- … 其余 5 项见 JSON" in markdown
    assert "### 未登记多余（顶层）（1）" in markdown
    assert "### 签名偏差（101）" in markdown
    assert "- `foo`（function）：reference=['int()'] target=['long()']" in \
        markdown
    # empty 模块：空列表走 “（无）” 分支，且没有 mismatch 段。
    empty_section = markdown.split("## empty", 1)[1].split("## small", 1)[0]
    assert "### 未豁免缺失（顶层）（0）" in empty_section
    assert "（无）" in empty_section
    assert "### 签名偏差" not in empty_section
    # small 模块：非空但 <= 200，逐项输出。
    small_section = markdown.split("## small", 1)[1]
    assert "- `only`（function）" in small_section
    assert "- `allowed`（class）" in small_section
    assert "### 签名偏差（1）" in small_section


def test_parse_args_defaults_and_all_options():
    defaults = api_diff._parse_args([])
    assert defaults.repo == "."
    assert defaults.config == api_diff.DEFAULT_CONFIG
    assert defaults.out_dir == os.path.join("data", "api")
    assert defaults.module == []
    assert defaults.json is False
    assert defaults.gate is False
    assert defaults.strict_extra is False
    assert defaults.strict_mismatch is False
    assert defaults.umbrella is False
    assert defaults.report == api_diff.REPORT_REL
    assert defaults.check_report is False

    args = api_diff._parse_args([
        "--repo", "/repo", "--config", "cfg.json", "--out-dir", "out",
        "--module", "a", "--module", "b", "--json", "--gate",
        "--strict-extra", "--strict-mismatch", "--umbrella",
        "--report", "rep.md", "--check-report",
    ])
    assert args.repo == "/repo"
    assert args.config == "cfg.json"
    assert args.out_dir == "out"
    assert args.module == ["a", "b"]
    assert args.json is True
    assert args.gate is True
    assert args.strict_extra is True
    assert args.strict_mismatch is True
    assert args.umbrella is True
    assert args.report == "rep.md"
    assert args.check_report is True


# ---------------------------------------------------------------------------
# 结果收集 / 门禁判定
# ---------------------------------------------------------------------------


def test_collect_results_handles_skip_extension_and_umbrella(tmp_path):
    repo = str(tmp_path)
    out_dir = os.path.join("data", "api")
    cfg = {
        "modules": {
            "std_mod": {"std": ["vector"]},
            "ext_mod": {"std": []},
            "skipped": {"std": ["x"], "skip": True},
        },
    }
    _write_surface(tmp_path, "std_mod", "reference", _payload(
        _symbol("std::foo", "function", "int()"),
        _symbol("std::bar", "class")))
    _write_surface(tmp_path, "std_mod", "target", _payload(
        _symbol("cxx14::foo", "function", "int()"),
        _symbol("cxx14::extra", "function", "void()")))
    _write_surface(tmp_path, "ext_mod", "target",
                   _payload(_symbol("cxx14::ext")))
    umbrella = _payload(
        _symbol("std::foo", "function", "int()"),
        _symbol("std::bar", "class"))
    _write_surface(tmp_path, "umbrella", "target", umbrella)

    results = api_diff._collect_results(
        cfg, repo, ["std_mod", "ext_mod", "skipped", "ghost"], out_dir)
    assert len(results) == 2
    std_result, ext_result = results
    assert std_result["missing"] == [{"qualname": "bar", "kind": "class"}]
    assert std_result["top_missing"] == [
        {"qualname": "bar", "kind": "class"}]
    assert std_result["extra"] == [
        {"qualname": "extra", "kind": "function"}]
    assert ext_result == _result(
        "ext_mod", extension=True, reference=0, target=1, missing=[],
        missing_exempt=0, extra=[], extra_allowed=0, mismatch=[],
        top_missing=[], member_missing=[], top_extra=[], member_extra=[],
        top_mismatch=[], member_mismatch=[])

    umbrella_payload = api_diff._load_umbrella(repo, out_dir)
    with_umbrella = api_diff._collect_results(
        cfg, repo, ["std_mod"], out_dir, umbrella=umbrella_payload)
    assert with_umbrella[0]["missing"] == []
    assert with_umbrella[0]["top_missing"] == []


def test_collect_results_passes_umbrella_to_diff_module(monkeypatch):
    recorded = {}
    cfg = {"modules": {"m": {"std": ["x"]}}}
    ref = _payload(_symbol("std::x"))
    tgt = _payload(_symbol("cxx14::x"))
    umbrella = _payload(_symbol("std::x"))

    def fake_load(repo, module, surface, out_dir):
        return {"reference": ref, "target": tgt}[surface]

    def fake_diff(module, ref_payload, tgt_payload, cfg_arg,
                  missing_payload=None):
        recorded["args"] = (module, ref_payload, tgt_payload, cfg_arg,
                            missing_payload)
        return "RESULT"

    monkeypatch.setattr(api_diff, "_load_surface", fake_load)
    monkeypatch.setattr(api_diff, "_diff_module", fake_diff)
    assert api_diff._collect_results(
        cfg, "/repo", ["m"], "out", umbrella=umbrella) == ["RESULT"]
    assert recorded["args"] == ("m", ref, tgt, cfg, umbrella)
    assert api_diff._collect_results(
        cfg, "/repo", ["m"], "out") == ["RESULT"]
    assert recorded["args"] == ("m", ref, tgt, cfg, None)


def test_collect_results_rejects_missing_or_empty_data(monkeypatch):
    cfg = {"modules": {"m": {"std": ["x"]}}}
    valid_target = _payload(_symbol("cxx14::x"))

    def run_loading(target, reference):
        monkeypatch.setattr(
            api_diff, "_load_surface",
            lambda repo, module, surface, out_dir:
            target if surface == "target" else reference)
        with pytest.raises(api_diff._DataError) as exc:
            api_diff._collect_results(cfg, "/repo", ["m"], "out")
        return str(exc.value)

    assert "缺少 m 的 target 清单 JSON" in run_loading(None, None)
    assert "m 的 target 清单为空" in run_loading(
        {"symbols": []}, None)
    assert "缺少 m 的 reference 清单 JSON" in run_loading(
        valid_target, None)


def test_collect_results_skips_unknown_module_without_loading(monkeypatch):
    monkeypatch.setattr(
        api_diff, "_load_surface",
        lambda *args: pytest.fail("未知模块不应读取清单"))
    assert api_diff._collect_results(
        {"modules": {}}, "/repo", ["ghost"], "out") == []


def test_gate_reasons_defaults_to_top_missing_only():
    reason = {"top_missing": [{"qualname": "a"}], "top_extra": [
        {"qualname": "b"}], "top_mismatch": [{"qualname": "c"}]}
    assert api_diff._gate_reasons(
        reason, types.SimpleNamespace()) == ["顶层 missing=1"]
    assert api_diff._gate_reasons(
        reason, types.SimpleNamespace(strict_extra=True)) == [
            "顶层 missing=1", "顶层 extra=1"]
    assert api_diff._gate_reasons(
        reason, types.SimpleNamespace(strict_mismatch=True)) == [
            "顶层 missing=1", "顶层 mismatch=1"]
    assert api_diff._gate_reasons(
        reason, types.SimpleNamespace(
            strict_extra=True, strict_mismatch=True)) == [
            "顶层 missing=1", "顶层 extra=1", "顶层 mismatch=1"]


def test_gate_reasons_without_any_findings():
    clean = {"top_missing": [], "top_extra": [], "top_mismatch": []}
    assert api_diff._gate_reasons(clean, types.SimpleNamespace()) == []
    assert api_diff._gate_reasons(
        clean, types.SimpleNamespace(
            strict_extra=True, strict_mismatch=True)) == []


# ---------------------------------------------------------------------------
# 报告输出
# ---------------------------------------------------------------------------


def test_emit_report_check_requires_report_path(capsys):
    args = types.SimpleNamespace(check_report=True, report="", json=False)
    assert api_diff._emit_report([], args, "/repo") == 2
    assert "需要非空 --report" in capsys.readouterr().err


def test_emit_report_check_missing_file(tmp_path, capsys):
    args = types.SimpleNamespace(
        check_report=True, report="docs/missing.md", json=False)
    assert api_diff._emit_report([], args, str(tmp_path)) == 1
    assert "缺少报告" in capsys.readouterr().err


def test_emit_report_check_matching_and_stale(tmp_path, capsys):
    results = [_result("m")]
    report_path = tmp_path / "docs" / "report.md"
    report_path.parent.mkdir(parents=True)
    report_path.write_text(
        api_diff._report_markdown(results, str(tmp_path)), encoding="utf-8")
    args = types.SimpleNamespace(
        check_report=True, report=os.path.join("docs", "report.md"),
        json=False)
    assert api_diff._emit_report(results, args, str(tmp_path)) == 0
    assert "report check PASS" in capsys.readouterr().out

    report_path.write_text("stale", encoding="utf-8")
    assert api_diff._emit_report(results, args, str(tmp_path)) == 1
    assert "与当前清单不一致" in capsys.readouterr().err


def test_emit_report_check_read_error(tmp_path, monkeypatch, capsys):
    results = [_result("m")]
    report_path = tmp_path / "docs" / "report.md"
    report_path.parent.mkdir(parents=True)
    report_path.write_text("existing", encoding="utf-8")
    args = types.SimpleNamespace(
        check_report=True, report=os.path.join("docs", "report.md"),
        json=False)
    target = str(report_path)
    real_open = builtins.open

    def fake_open(path, *open_args, **open_kwargs):
        if str(path) == target:
            raise OSError("denied")
        return real_open(path, *open_args, **open_kwargs)

    monkeypatch.setattr(builtins, "open", fake_open)
    assert api_diff._emit_report(results, args, str(tmp_path)) == 2
    assert "无法读取" in capsys.readouterr().err


@pytest.mark.parametrize("as_json", [False, True])
def test_emit_report_writes_markdown(tmp_path, capsys, as_json):
    results = [_result("m")]
    args = types.SimpleNamespace(
        check_report=False, report=os.path.join("docs", "report.md"),
        json=as_json)
    assert api_diff._emit_report(results, args, str(tmp_path)) == 0
    path = tmp_path / "docs" / "report.md"
    assert path.read_text(encoding="utf-8") == \
        api_diff._report_markdown(results, str(tmp_path))
    captured = capsys.readouterr()
    if as_json:
        assert "report ->" in captured.err
        assert "report ->" not in captured.out
    else:
        assert "report ->" in captured.out


def test_emit_report_without_report_path_is_noop(capsys):
    args = types.SimpleNamespace(check_report=False, report="", json=False)
    assert api_diff._emit_report([], args, "/repo") == 0
    captured = capsys.readouterr()
    assert captured.out == ""
    assert captured.err == ""


# ---------------------------------------------------------------------------
# 总输出 / 门禁
# ---------------------------------------------------------------------------


def test_emit_table_and_json(capsys):
    results = [_result("m", reference=2, target=3)]
    assert api_diff._emit(results, _emit_args(), "/repo") == 0
    out = capsys.readouterr().out
    assert "module" in out
    assert "m" in out
    assert "2" in out
    assert "3" in out

    assert api_diff._emit(results, _emit_args(json=True), "/repo") == 0
    assert json.loads(capsys.readouterr().out) == results


def test_emit_gate_pass_and_fail(capsys):
    clean = [_result("m")]
    assert api_diff._emit(
        clean, _emit_args(gate=True, report=""), "/repo") == 0
    out = capsys.readouterr()
    assert "GATE PASS" in out.out
    assert out.err == ""

    dirty = [_result("m", top_missing=[{"qualname": "missing"}])]
    assert api_diff._emit(
        dirty, _emit_args(gate=True, report=""), "/repo") == 1
    captured = capsys.readouterr()
    assert "GATE FAIL" in captured.err
    assert "顶层 missing=1" in captured.err


def test_emit_gate_strict_extra_and_mismatch(capsys):
    results = [_result(
        "m",
        top_extra=[{"qualname": "extra"}],
        top_mismatch=[{"qualname": "mismatch"}],
    )]
    assert api_diff._emit(
        results, _emit_args(gate=True, report=""), "/repo") == 0
    capsys.readouterr()
    assert api_diff._emit(
        results,
        _emit_args(gate=True, report="", strict_extra=True,
                   strict_mismatch=True),
        "/repo") == 1
    err = capsys.readouterr().err
    assert "顶层 extra=1" in err
    assert "顶层 mismatch=1" in err


def test_emit_propagates_report_check_failure(capsys):
    args = _emit_args(check_report=True, report="")
    assert api_diff._emit([], args, "/repo") == 2
    assert "需要非空 --report" in capsys.readouterr().err


# ---------------------------------------------------------------------------
# main
# ---------------------------------------------------------------------------


def _repo_with_data(tmp_path, missing=True):
    repo = tmp_path / "repo"
    _write_surface(repo, "m", "reference", _payload(
        _symbol("std::foo", "function", "int()"),
        _symbol("std::bar", "class")))
    _write_surface(repo, "m", "target", _payload(
        _symbol("cxx14::foo", "function", "int()")))
    cfg = {"modules": {"m": {"std": ["vector"]}}}
    cfg_path = repo / "cfg.json"
    _write_json(cfg_path, cfg)
    return repo, cfg_path


def test_main_report_and_json_mode(tmp_path, capsys):
    repo, cfg_path = _repo_with_data(tmp_path)
    rc = api_diff.main([
        "--repo", str(repo), "--config", str(cfg_path),
        "--out-dir", "data/api", "--report",
        os.path.join("docs", "report.md"), "--json",
    ])
    assert rc == 0
    assert "report ->" in capsys.readouterr().err
    assert (repo / "docs" / "report.md").is_file()
    # --json 的 JSON 输出在 stdout；重新运行以单独断言。
    rc = api_diff.main([
        "--repo", str(repo), "--config", str(cfg_path),
        "--out-dir", "data/api", "--report", "", "--json",
    ])
    assert rc == 0
    payload = json.loads(capsys.readouterr().out)
    assert payload[0]["module"] == "m"
    assert payload[0]["missing"] == [{"qualname": "bar", "kind": "class"}]


def test_main_gate_fail_and_umbrella_pass(tmp_path, capsys):
    repo, cfg_path = _repo_with_data(tmp_path)
    assert api_diff.main([
        "--repo", str(repo), "--config", str(cfg_path),
        "--out-dir", "data/api", "--report", "", "--gate",
    ]) == 1
    assert "GATE FAIL" in capsys.readouterr().err

    _write_surface(repo, "umbrella", "target", _payload(
        _symbol("std::foo", "function", "int()"),
        _symbol("std::bar", "class")))
    assert api_diff.main([
        "--repo", str(repo), "--config", str(cfg_path),
        "--out-dir", "data/api", "--report", "", "--gate", "--umbrella",
    ]) == 0
    out = capsys.readouterr().out
    assert "GATE PASS" in out


def test_main_check_report_pass_and_stale(tmp_path, capsys):
    repo, cfg_path = _repo_with_data(tmp_path)
    common = [
        "--repo", str(repo), "--config", str(cfg_path),
        "--out-dir", "data/api", "--report",
        os.path.join("docs", "report.md"),
    ]
    assert api_diff.main(common) == 0
    capsys.readouterr()
    assert api_diff.main(common + ["--check-report", "--module", "m"]) == 0
    captured = capsys.readouterr()
    assert "report check PASS" in captured.out

    (repo / "docs" / "report.md").write_text("stale", encoding="utf-8")
    assert api_diff.main(common + ["--check-report"]) == 1
    assert "REPORT CHECK FAIL" in capsys.readouterr().err


def test_main_returns_2_for_bad_config(tmp_path, capsys):
    repo, _cfg_path = _repo_with_data(tmp_path)
    bad_config = repo / "bad.json"
    bad_config.write_text("{bad", encoding="utf-8")
    assert api_diff.main([
        "--repo", str(repo), "--config", str(bad_config),
        "--out-dir", "data/api", "--report", "",
    ]) == 2
    assert "无法读取清单/配置" in capsys.readouterr().err

    assert api_diff.main([
        "--repo", str(repo), "--config", str(repo / "missing.json"),
        "--out-dir", "data/api", "--report", "",
    ]) == 2
    assert "无法读取清单/配置" in capsys.readouterr().err


def test_main_returns_2_for_missing_surface(tmp_path, capsys):
    repo, cfg_path = _repo_with_data(tmp_path)
    (repo / "data" / "api" / "m-target.json").unlink()
    assert api_diff.main([
        "--repo", str(repo), "--config", str(cfg_path),
        "--out-dir", "data/api", "--report", "",
    ]) == 2
    assert "缺少 m 的 target" in capsys.readouterr().err


def test_main_umbrella_requires_file(tmp_path, capsys):
    repo, cfg_path = _repo_with_data(tmp_path)
    assert api_diff.main([
        "--repo", str(repo), "--config", str(cfg_path),
        "--out-dir", "data/api", "--report", "", "--umbrella",
    ]) == 2
    assert "缺少 umbrella-target.json" in capsys.readouterr().err


def test_main_uses_sys_argv_when_argv_falsy(tmp_path, monkeypatch, capsys):
    repo, cfg_path = _repo_with_data(tmp_path)
    monkeypatch.setattr(sys, "argv", [
        "api_diff.py", "--repo", str(repo), "--config", str(cfg_path),
        "--out-dir", "data/api", "--report", "", "--json",
    ])
    assert api_diff.main([]) == 0
    payload = json.loads(capsys.readouterr().out)
    assert payload[0]["module"] == "m"


def test_module_main_guard(monkeypatch, tmp_path, capsys):
    repo, cfg_path = _repo_with_data(tmp_path)
    monkeypatch.setattr(sys, "argv", [
        "api_diff.py", "--repo", str(repo), "--config", str(cfg_path),
        "--out-dir", "data/api", "--report", "", "--json", "--gate",
    ])
    code = _run_as_main(api_diff, "tools/api_diff.py").code
    assert code == 1
    assert "GATE FAIL" in capsys.readouterr().err
