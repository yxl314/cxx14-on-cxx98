# -*- coding: utf-8 -*-
"""tools/check_layout.py 单元测试：L1–L7 每条规则的 PASS/FAIL 分支。

覆盖口径：直接导入 ``tools/check_layout.py``，用 ``tmp_path`` 合成
``include/cxx14/`` / ``tests/`` / ``src/`` 目录树，逐条断言扫描结果与
CLI 输出；另含 ``--selftest`` 与作为 ``__main__`` 执行的入口分支。
"""

from __future__ import print_function

import os
import runpy
import sys

import pytest

import check_layout

PKG = check_layout.PROF.package
UMBRELLA = check_layout.UMBRELLA
MODULES = list(check_layout.MODULES)
TOP_ALLOWED = set(check_layout.TOP_ALLOWED_FILES)


# ---------------------------------------------------------------------------
# 合成目录树辅助
# ---------------------------------------------------------------------------
def _write(path, text=""):
    """写文件并创建父目录；返回字符串路径。"""
    path = str(path)
    parent = os.path.dirname(path)
    if parent:
        os.makedirs(parent, exist_ok=True)
    with open(path, "w", encoding="utf-8") as fh:
        fh.write(text)
    return path


def _inc(root):
    return os.path.join(str(root), "include", PKG)


def _valid_repo(tmp_path):
    """用工具自身的 _build_valid_tree 造一个合法两级公开面仓库。"""
    root = os.path.join(str(tmp_path), "repo")
    check_layout._build_valid_tree(root)
    return root


def _scan_repo(root):
    return check_layout.scan(root)


def _run_script_as_main(script_path, argv=()):
    """以 ``__main__`` 执行脚本（覆盖 ``if __name__ == "__main__"`` 分支）。

    执行期间临时把脚本所在目录移出 ``sys.path``：脚本模块级
    ``if _HERE not in sys.path`` 的 True 分支（把工具目录补进 sys.path）
    也由此覆盖。gate 包已在导入本测试模块时缓存，删除 sys.path 项不影响。
    """
    tools_dir = os.path.dirname(os.path.abspath(script_path))
    saved_path = list(sys.path)
    saved_argv = list(sys.argv)

    def _same_tools(entry):
        if not entry:
            return False
        return (os.path.normcase(os.path.realpath(entry))
                == os.path.normcase(os.path.realpath(tools_dir)))

    sys.path[:] = [p for p in sys.path if not _same_tools(p)]
    sys.argv = [script_path] + list(argv)
    try:
        with pytest.raises(SystemExit) as excinfo:
            runpy.run_path(script_path, run_name="__main__")
        return excinfo.value.code
    finally:
        sys.path[:] = saved_path
        sys.argv = saved_argv


# ---------------------------------------------------------------------------
# 基础工具函数
# ---------------------------------------------------------------------------
def test_iter_headers_sorted_and_extension_filtered(tmp_path):
    inc = os.path.join(str(tmp_path), "include", PKG)
    _write(os.path.join(inc, "b.hpp"), "")
    _write(os.path.join(inc, "a.h"), "")
    _write(os.path.join(inc, "notes.txt"), "")
    _write(os.path.join(inc, "sub", "c.hpp"), "")
    headers = check_layout._iter_headers(inc)
    assert headers == ["a.h", "b.hpp", "sub/c.hpp"]


def test_includes_of_keeps_only_package_targets(tmp_path):
    inc = os.path.join(str(tmp_path), "include", PKG)
    _write(os.path.join(inc, "sample.hpp"), (
        "#include <{pkg}/a.hpp>\n"
        "#include <vector>\n"
        '#include "{pkg}/b.hpp"\n'
        "#include <other/c.hpp>\n"
    ).format(pkg=PKG))
    assert check_layout._includes_of(inc, "sample.hpp") == [
        PKG + "/a.hpp", PKG + "/b.hpp"]


def test_scan_missing_include_root(tmp_path):
    repo = os.path.join(str(tmp_path), "empty")
    errors, stats = _scan_repo(repo)
    assert errors == ["找不到头文件根目录：%s"
                      % os.path.join(repo, "include", PKG)]
    assert stats == {}


# ---------------------------------------------------------------------------
# 合法树（L1–L7 全绿）
# ---------------------------------------------------------------------------
def test_build_valid_tree_layout(tmp_path):
    root = _valid_repo(tmp_path)
    inc = _inc(root)
    for name in TOP_ALLOWED:
        assert os.path.isfile(os.path.join(inc, name))
    for module in MODULES:
        assert os.path.isfile(os.path.join(inc, module, module + ".hpp"))
    umbrella_text = open(os.path.join(inc, UMBRELLA), encoding="utf-8").read()
    assert "#include <%s/version.hpp>" % PKG in umbrella_text
    for module in MODULES:
        assert "#include <%s/%s/%s.hpp>" % (PKG, module, module) in umbrella_text


def test_scan_valid_tree_passes_with_stats(tmp_path):
    root = _valid_repo(tmp_path)
    errors, stats = _scan_repo(root)
    assert errors == []
    assert stats["L1"] == "%d 个顶层文件 / %d 个目录" % (
        len(TOP_ALLOWED), len(MODULES))
    assert stats["L2"] == "%d 个模块聚合头" % len(MODULES)
    assert stats["L3"] == "%d 个聚合入口" % (
        len(TOP_ALLOWED) - 1 + len(MODULES))
    assert stats["L4"] == "0 个细头"
    assert stats["L5"] == "0 个 detail 实现头"
    assert stats["L6"] == "0 个消费者文件"
    assert stats["L7"] == "%d 个头文件" % (len(TOP_ALLOWED) + len(MODULES))


# ---------------------------------------------------------------------------
# L1：顶层布局
# ---------------------------------------------------------------------------
def test_l1_rejects_flat_public_header(tmp_path):
    root = _valid_repo(tmp_path)
    _write(os.path.join(_inc(root), "legacy.hpp"), "#ifndef _L\n#endif\n")
    errors, stats = _scan_repo(root)
    assert errors == ["L1 include/%s/ 根下不允许平铺文件：legacy.hpp" % PKG]
    assert stats["L1"] == "%d 个顶层文件 / %d 个目录" % (
        len(TOP_ALLOWED) + 1, len(MODULES))


def test_l1_rejects_unregistered_directory(tmp_path):
    root = _valid_repo(tmp_path)
    _write(os.path.join(_inc(root), "legacy_dir", "x.hpp"), "")
    errors, _stats = _scan_repo(root)
    assert errors == ["L1 include/%s/ 根下出现未登记目录：legacy_dir/" % PKG]


# ---------------------------------------------------------------------------
# L2：模块聚合头
# ---------------------------------------------------------------------------
def test_l2_reports_missing_module_aggregate(tmp_path):
    root = _valid_repo(tmp_path)
    missing = MODULES[1]
    os.remove(os.path.join(_inc(root), missing, missing + ".hpp"))
    errors, _stats = _scan_repo(root)
    assert any(e.startswith("L2 缺少模块聚合头：%s/%s/%s.hpp"
                            % (PKG, missing, missing)) for e in errors)
    # 伞头仍 include 该聚合头 -> 同时触发 L7 悬空 include。
    assert any(e.startswith("L7") and missing + ".hpp" in e for e in errors)


# ---------------------------------------------------------------------------
# L3：伞头
# ---------------------------------------------------------------------------
def test_l3_missing_umbrella(tmp_path):
    root = _valid_repo(tmp_path)
    os.remove(os.path.join(_inc(root), UMBRELLA))
    errors, stats = _scan_repo(root)
    assert errors == ["L3 缺少伞头 %s/%s" % (PKG, UMBRELLA)]
    # 伞头缺失时 L3 统计串为 None（scan 不登记该键）。
    assert "L3" not in stats


def test_l3_rejects_fine_header_and_missing_entries(tmp_path):
    root = _valid_repo(tmp_path)
    inc = _inc(root)
    _write(os.path.join(inc, check_layout.DETAIL_DIR, "impl.hpp"), "")
    _write(os.path.join(inc, UMBRELLA), (
        "#include <%s/version.hpp>\n"
        "#include <%s/%s/impl.hpp>\n"
        "#include <%s/%s/%s.hpp>\n"
    ) % (PKG, PKG, check_layout.DETAIL_DIR, PKG, MODULES[0], MODULES[0]))
    errors, stats = _scan_repo(root)
    assert any(e == "L3 伞头不允许包含（应只聚合模块聚合头）：<%s/%s/impl.hpp>"
               % (PKG, check_layout.DETAIL_DIR) for e in errors)
    assert any("L3 伞头漏掉必需入口：<%s/cstdint.hpp>" % PKG in e
               for e in errors)
    assert stats["L3"] == "3 个聚合入口"


# ---------------------------------------------------------------------------
# L4：细头包含面
# ---------------------------------------------------------------------------
def test_l4_cross_module_fine_header_include(tmp_path):
    root = _valid_repo(tmp_path)
    inc = _inc(root)
    fine = os.path.join(inc, "move", "move_fine.hpp")
    _write(fine, "")
    # 同模块细头互相包含：允许。
    _write(os.path.join(inc, "move", "move_other_fine.hpp"),
           "#include <%s/move/move_fine.hpp>\n" % PKG)
    # 跨模块聚合头包含该细头：违规。
    _write(os.path.join(inc, "tuple", "tuple.hpp"),
           "#include <%s/move/move_fine.hpp>\n" % PKG)
    errors, stats = _scan_repo(root)
    assert errors == [
        "L4 细头 move/move_fine.hpp 被 tuple/tuple.hpp 包含"
        "（只允许同模块聚合头 move/move.hpp 包含）"]
    assert stats["L4"] == "2 个细头"


# ---------------------------------------------------------------------------
# L5：detail/ 实现头
# ---------------------------------------------------------------------------
def test_l5_detail_header_included_by_library_is_allowed(tmp_path):
    root = _valid_repo(tmp_path)
    inc = _inc(root)
    _write(os.path.join(inc, check_layout.DETAIL_DIR, "impl.hpp"), "")
    _write(os.path.join(inc, MODULES[0], MODULES[0] + ".hpp"),
           "#include <%s/%s/impl.hpp>\n"
           % (PKG, check_layout.DETAIL_DIR))
    errors, stats = _scan_repo(root)
    assert errors == []
    assert stats["L5"] == "1 个 detail 实现头"


# ---------------------------------------------------------------------------
# L6：消费者包含面
# ---------------------------------------------------------------------------
def test_l6_consumer_include_surface(tmp_path):
    root = _valid_repo(tmp_path)
    inc = _inc(root)
    _write(os.path.join(inc, "move", "move_fine.hpp"), "")
    _write(os.path.join(root, "tests", "consumer.cpp"), (
        "#include <{pkg}/cxx14.hpp>\n"
        "#include <{pkg}/version.hpp>\n"
        "#include <{pkg}/move/move.hpp>\n"
        "#include <{pkg}/move/move_fine.hpp>\n"
        "#include <vector>\n"
    ).format(pkg=PKG))
    errors, stats = _scan_repo(root)
    assert errors == [
        "L6 消费者只允许包含伞头/模块聚合头：tests/consumer.cpp"
        " <- <%s/move/move_fine.hpp>" % PKG]
    assert stats["L6"] == "1 个消费者文件"


def test_l6_consumer_extensions_and_missing_consumer_dir(tmp_path):
    root = _valid_repo(tmp_path)
    tests = os.path.join(root, "tests")
    for name in ("a.cpp", "b.cc", "c.cxx", "d.h", "e.hpp", "f.txt"):
        _write(os.path.join(tests, name), "")
    errors, stats = _scan_repo(root)
    assert errors == []
    # src/ 不存在 -> 跳过；tests/ 下 5 个源文件被计入（.txt 不计）。
    assert stats["L6"] == "5 个消费者文件"


# ---------------------------------------------------------------------------
# L7：include 目标存在性
# ---------------------------------------------------------------------------
def test_l7_missing_targets_in_library_and_consumer(tmp_path):
    root = _valid_repo(tmp_path)
    inc = _inc(root)
    _write(os.path.join(inc, check_layout.DETAIL_DIR, "broken.hpp"),
           "#include <%s/missing/zzz.hpp>\n" % PKG)
    _write(os.path.join(root, "tests", "consumer.cpp"), (
        "#include <%s/nothere.hpp>\n"
        "#include <vector>\n"
        "#include <gtest/gtest.h>\n"
    ) % PKG)
    errors, _stats = _scan_repo(root)
    assert any(e.startswith("L7 detail/broken.hpp 里 <include %s/missing/zzz.hpp>"
                            % PKG) for e in errors)
    # 消费者悬空 include 同时命中 L6（不在允许面内）与 L7（目标不存在）。
    assert any(e.startswith("L6") and "nothere.hpp" in e for e in errors)
    assert any(e.startswith("L7 tests/consumer.cpp 里 <%s/nothere.hpp>"
                            % PKG) for e in errors)


def test_l7_valid_targets_in_library_and_consumer(tmp_path):
    root = _valid_repo(tmp_path)
    _write(os.path.join(root, "tests", "consumer.cpp"),
           "#include <%s/%s.hpp>\n" % (PKG, PKG))
    errors, _stats = _scan_repo(root)
    assert errors == []


# ---------------------------------------------------------------------------
# --selftest 与 CLI 入口
# ---------------------------------------------------------------------------
def test_selftest_passes(capsys):
    rc = check_layout.selftest()
    out = capsys.readouterr().out
    assert rc == 0
    assert "SELFTEST PASS" in out
    assert "正例 + 反例" in out


def test_main_reports_pass(tmp_path, capsys, monkeypatch):
    root = _valid_repo(tmp_path)
    monkeypatch.setattr(sys, "argv", ["check_layout.py", "--repo", root])
    rc = check_layout.main()
    out = capsys.readouterr().out
    assert rc == 0
    assert "布局守卫：" in out
    assert "L1" in out and "L7" in out
    assert "布局合规" in out


def test_main_reports_violations(tmp_path, capsys, monkeypatch):
    root = _valid_repo(tmp_path)
    _write(os.path.join(_inc(root), "legacy.hpp"), "")
    monkeypatch.setattr(sys, "argv", ["check_layout.py", "--repo", root])
    rc = check_layout.main()
    out = capsys.readouterr().out
    assert rc == 1
    assert "违规 1 项：" in out
    assert "L1 include/%s/ 根下不允许平铺文件：legacy.hpp" % PKG in out
    assert "布局合规" not in out


def test_main_selftest_flag(capsys, monkeypatch):
    monkeypatch.setattr(sys, "argv", ["check_layout.py", "--selftest"])
    rc = check_layout.main()
    out = capsys.readouterr().out
    assert rc == 0
    assert "SELFTEST PASS" in out


def test_script_entry_point_as_main(tmp_path):
    root = _valid_repo(tmp_path)
    script = os.path.join(check_layout._HERE, "check_layout.py")
    assert _run_script_as_main(script, ["--repo", root]) == 0
