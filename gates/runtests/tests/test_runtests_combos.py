"""combos 组合模型单测：区间语法、笛卡尔积展开、combo 名反解析。"""

from __future__ import absolute_import

import pytest

from runtests import combos


def test_parse_int_list_plain():
    assert combos.parse_int_list("0,2,3", "opt") == ([0, 2, 3], None)


def test_parse_int_list_range():
    assert combos.parse_int_list("0-3", "opt") == ([0, 1, 2, 3], None)


def test_parse_int_list_mixed_dedup():
    got, err = combos.parse_int_list("1,0-2,2", "opt")
    assert err is None and got == [1, 0, 2]


def test_parse_int_list_rejects_reverse_range():
    got, err = combos.parse_int_list("3-1", "opt")
    assert got is None and "反向" in err


def test_parse_int_list_rejects_non_number():
    got, err = combos.parse_int_list("0,s", "opt")
    assert got is None and "整数" in err


def test_parse_int_list_respects_allowed():
    got, err = combos.parse_int_list("0-4", "opt", allowed=(0, 1, 2, 3))
    assert got is None and "不在允许集合" in err


def test_combo_name_is_single_source_format():
    assert combos.combo_name("g++", 64, 2) == "g++-64-O2"
    assert combos.Combo("clang++", 32, 0).name == "clang++-32-O0"


def test_combo_name_flattens_absolute_path_for_directory_use():
    # 绝对路径/wrapper 场景：名字要当目录名，绝不能带分隔符（否则拼出
    # 绝对路径目录，实测曾炸在 /bin/false-64-O2 的 PermissionError 上）
    assert combos.combo_name("/bin/false", 64, 2) == "false-64-O2"
    assert combos.combo_name("C:\\tools\\g++.exe", 64, 0) == "g++-64-O0"


def test_combo_name_never_escapes_a_directory_level():
    for spec in ("/a/b/cc", "..\\x\\y", "weird cc", "", "...", "a:b"):
        name = combos.combo_name(spec, 32, 1)
        assert "/" not in name and "\\" not in name
        assert not name.startswith(".") and name.endswith("-32-O1")


def test_expand_cartesian_order_is_stable():
    got = combos.expand_combos(["g++", "clang++"], [64], [2, 3])
    assert [c.name for c in got] == ["g++-64-O2", "g++-64-O3",
                                     "clang++-64-O2", "clang++-64-O3"]


def test_expand_dedups_same_name():
    got = combos.expand_combos(["g++", "g++"], [64], [2])
    assert [c.name for c in got] == ["g++-64-O2"]


def test_parse_combo_names_roundtrip():
    got, err = combos.parse_combo_names("g++-64-O2, clang++-32-O0")
    assert err is None
    assert [c.name for c in got] == ["g++-64-O2", "clang++-32-O0"]


def test_parse_combo_names_rejects_bad_shape():
    got, err = combos.parse_combo_names("g++-64-2")
    assert got is None and "不合规" in err


def test_parse_combo_names_rejects_bad_bits():
    got, err = combos.parse_combo_names("g++-16-O2")
    assert got is None and err


def test_parse_combo_names_rejects_opt_out_of_range():
    got, err = combos.parse_combo_names("g++-64-O4")
    assert got is None and "优化档" in err


def test_resolve_combos_cartesian_defaults():
    got, err = combos.resolve_combos(cxx="g++,clang++", bits="64", opt="2")
    assert err is None and [c.name for c in got] == ["g++-64-O2",
                                                     "clang++-64-O2"]


def test_resolve_combos_names_win_over_segments():
    got, err = combos.resolve_combos(cxx="g++", bits="32,64", opt="0-3",
                                     names="g++-64-O1")
    assert err is None and len(got) == 1 and got[0].opt == 1


def test_resolve_combos_empty_names_is_error():
    got, err = combos.resolve_combos(names="  ,  ")
    assert got is None and err


@pytest.mark.parametrize("text", ["0-3", "0,1,2,3"])
def test_range_syntax_equals_list_syntax(text):
    assert combos.parse_int_list(text, "opt") == \
        combos.parse_int_list("0,1,2,3", "opt")
