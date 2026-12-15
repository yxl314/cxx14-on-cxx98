# -*- coding: utf-8 -*-
"""gate.source：逻辑行/include 解析、去注释、文件遍历与读写。"""

import os

import pytest

from gate.source import (iter_files, iter_headers, line_of, logical_lines,
                         parse_includes, read_text, rel_posix, strip_code,
                         strip_comments, write_text)


# -- logical_lines ---------------------------------------------------------

def test_logical_lines_merges_backslash_continuations():
    text = (
        "#include <a.hpp>\n"
        "int x = 1; \\\n"
        " + 2;\n"
        "// tail\\\n"
    )
    assert logical_lines(text) == [
        (1, "#include <a.hpp>"),
        (2, "int x = 1;   + 2;"),
        (4, "// tail"),
    ]


def test_logical_lines_without_continuations_and_empty_text():
    assert logical_lines("a\nb\n") == [(1, "a"), (2, "b")]
    assert logical_lines("") == []


# -- parse_includes --------------------------------------------------------

def test_parse_includes_direct_defines_and_macro_forms():
    text = (
        "#include <a.hpp>\n"                 # 1
        "  # include \"b.hpp\"  \n"          # 2
        "#define H <c.hpp>\n"                # 3
        "#define Q \"d.hpp\"\n"              # 4
        "#define NOHEADER\n"                 # 5 非头文件宏
        "#include H\n"                       # 6 宏间接
        "#include Q\n"                       # 7 宏间接（仍记 <）
        "#include LATE\n"                    # 8 宏在后面才定义
        "#include UNKNOWN\n"                 # 9 未定义宏不登记
        "#include <plain.hpp> // tail\n"     # 10 行尾注释
        "int x = 0;\n"                       # 11 非 include
        "#define LATE <late.hpp>\n"          # 12
    )
    assert parse_includes(text) == [
        (1, "a.hpp", "<"),
        (2, "b.hpp", '"'),
        (6, "c.hpp", "<"),
        (7, "d.hpp", "<"),
        (8, "late.hpp", "<"),
        (10, "plain.hpp", "<"),
    ]


def test_parse_includes_merges_continuation_lines():
    text = (
        "#include \\\n"
        " <cont.hpp>\n"
        "#define MAC \\\n"
        " <mac.hpp>\n"
        "#include MAC\n"
    )
    assert parse_includes(text) == [
        (1, "cont.hpp", "<"),
        (5, "mac.hpp", "<"),
    ]


# -- strip_code / line_of --------------------------------------------------

def test_strip_code_removes_comments_and_strings_preserving_newlines():
    text = (
        "int a = 1; // head comment\n"
        "/* block\n"
        "   still comment */ int b = 2;\n"
        "const char *s = \"hi /* not code */\";\n"
        "char q = 'x';\n"
        "const char *e = \"a\\\"b\"; // tail\n"
    )
    out = strip_code(text)
    assert out.count("\n") == text.count("\n")
    assert "head comment" not in out
    assert "block" not in out and "still comment" not in out
    assert "hi /* not code */" not in out
    assert "int a = 1;" in out
    assert "int b = 2;" in out
    assert '""' in out
    assert "char q = 'x';" in out
    assert 'const char *e = "";' in out


def test_strip_comments_keeps_quoted_include_strings():
    text = ('// #include <fake.hpp>\n'
            '/* #include "fake2.hpp" */\n'
            '#include "cxx14/real.hpp"\n')
    out = strip_comments(text)
    assert 'fake.hpp' not in out and 'fake2.hpp' not in out
    assert '#include "cxx14/real.hpp"' in out


def test_line_of_maps_character_offsets_to_line_numbers():
    text = "abc\ndef\nghi"
    assert line_of(text, 0) == 1
    assert line_of(text, 3) == 1  # 换行符本身算上一行
    assert line_of(text, 4) == 2
    assert line_of(text, text.index("ghi")) == 3


# -- read_text / write_text ------------------------------------------------

def test_read_text_reads_utf8_and_replaces_invalid_bytes(tmp_path):
    good = tmp_path / "good.txt"
    good.write_text("中文 text\n", encoding="utf-8")
    assert read_text(str(good)) == "中文 text\n"
    bad = tmp_path / "bad.bin"
    bad.write_bytes(b"a\xffb")
    assert read_text(str(bad)) == "a\ufffdb"


def test_read_text_missing_file_raises_without_default(tmp_path):
    missing = str(tmp_path / "missing.txt")
    with pytest.raises(OSError):
        read_text(missing)
    with pytest.raises(OSError):
        read_text(missing, None)


def test_read_text_missing_file_returns_default(tmp_path):
    missing = str(tmp_path / "missing.txt")
    assert read_text(missing, "fallback") == "fallback"
    assert read_text(missing, "") == ""
    assert read_text(missing, 0) == 0


def test_write_text_creates_parent_dirs(tmp_path):
    target = tmp_path / "a" / "b" / "c.txt"
    write_text(str(target), "内容")
    assert target.read_text(encoding="utf-8") == "内容"


def test_write_text_overwrites_existing_and_handles_empty_parent(
        tmp_path, monkeypatch):
    existing = tmp_path / "existing.txt"
    existing.write_text("old", encoding="utf-8")
    write_text(str(existing), "new")
    assert existing.read_text(encoding="utf-8") == "new"
    # 相对文件名 -> dirname 为空，不创建目录
    monkeypatch.chdir(tmp_path)
    write_text("plain.txt", "plain")
    assert (tmp_path / "plain.txt").read_text(encoding="utf-8") == "plain"


# -- rel_posix / iter_files / iter_headers ---------------------------------

def test_rel_posix_uses_forward_slashes(tmp_path):
    base = tmp_path / "repo"
    nested = base / "src" / "a" / "b.hpp"
    nested.parent.mkdir(parents=True)
    nested.write_text("", encoding="utf-8")
    assert rel_posix(str(nested), str(base)) == "src/a/b.hpp"
    assert rel_posix(str(base), str(base)) == "."


def test_iter_files_filters_extensions_and_sorts(tmp_path):
    root = tmp_path / "tree"
    (root / "sub" / "deep").mkdir(parents=True)
    (root / "b.cpp").write_text("", encoding="utf-8")
    (root / "a.hpp").write_text("", encoding="utf-8")
    (root / "sub" / "c.hpp").write_text("", encoding="utf-8")
    (root / "sub" / "d.txt").write_text("", encoding="utf-8")
    (root / "sub" / "deep" / "e.hpp").write_text("", encoding="utf-8")

    expected = sorted([str(root / "a.hpp"), str(root / "sub" / "c.hpp"),
                       str(root / "sub" / "deep" / "e.hpp")])
    assert iter_files(str(root), (".hpp",)) == expected
    assert iter_files(str(root), (".cpp", ".txt")) == sorted(
        [str(root / "b.cpp"), str(root / "sub" / "d.txt")])
    assert iter_files(str(root), (".zzz",)) == []
    assert iter_files(str(tmp_path / "missing"), (".hpp",)) == []


def test_iter_headers_returns_sorted_posix_rel_paths(tmp_path):
    root = tmp_path / "repo"
    pkg = root / "cxx14"
    (pkg / "sub").mkdir(parents=True)
    (pkg / "z.hpp").write_text("", encoding="utf-8")
    (pkg / "a.hpp").write_text("", encoding="utf-8")
    (pkg / "sub" / "m.hpp").write_text("", encoding="utf-8")
    (pkg / "sub" / "skip.cpp").write_text("", encoding="utf-8")
    (root / "other").mkdir()
    (root / "other" / "outside.hpp").write_text("", encoding="utf-8")

    assert iter_headers(str(root), "cxx14") == [
        ("cxx14/a.hpp", str(pkg / "a.hpp")),
        ("cxx14/sub/m.hpp", str(pkg / "sub" / "m.hpp")),
        ("cxx14/z.hpp", str(pkg / "z.hpp")),
    ]


def test_iter_headers_custom_extensions_and_missing_root(tmp_path):
    root = tmp_path / "repo"
    pkg = root / "pkg"
    pkg.mkdir(parents=True)
    (pkg / "x.h").write_text("", encoding="utf-8")
    assert iter_headers(str(root), "pkg", exts=(".h",)) == [
        ("pkg/x.h", str(pkg / "x.h"))]
    assert iter_headers(str(tmp_path / "missing"), "pkg") == []
