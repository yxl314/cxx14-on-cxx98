# -*- coding: utf-8 -*-
"""gate.markdown：markdown 表格单元格切分、分组与列定位。"""

from gate.markdown import (find_column, is_divider_row, iter_tables,
                           split_cells, strip_md)


def test_split_cells_strips_outer_pipes_and_whitespace():
    assert split_cells("| a | b |") == ["a", "b"]
    assert split_cells("  a | b  ") == ["a", "b"]
    assert split_cells("|only|") == ["only"]
    assert split_cells("| a |  | c |") == ["a", "", "c"]


def test_split_cells_handles_escaped_pipe_and_escape():
    assert split_cells(r"| a \| b | c |") == ["a | b", "c"]
    assert split_cells(r"a\b") == ["ab"]
    assert split_cells(r"a\\|b") == ["a\\", "b"]


def test_split_cells_empty_inputs():
    assert split_cells("") == [""]
    assert split_cells("|") == [""]


def test_iter_tables_groups_consecutive_rows():
    lines = ["| h |", "|---|", "| a |", "", "text", "| x |", "| y |"]
    assert list(iter_tables(lines)) == [
        ["| h |", "|---|", "| a |"],
        ["| x |", "| y |"],
    ]


def test_iter_tables_without_tables_yields_nothing():
    assert list(iter_tables(["plain", "", "text"])) == []
    assert list(iter_tables([])) == []


def test_iter_tables_accepts_any_iterable():
    assert list(iter_tables(iter(["| a |", "| b |"]))) == [["| a |", "| b |"]]


def test_strip_md_removes_bold_and_code_marks():
    assert strip_md("  **bold** `code`  ") == "bold code"
    assert strip_md("`plain`") == "plain"
    assert strip_md("*A*") == "A"
    assert strip_md("") == ""


def test_find_column_returns_first_regex_match():
    header = ["ID", "类别", "说明", "类别"]
    assert find_column(header, r"^(?:类|分类|判定|类别)$") == 1
    assert find_column(header, r"说明") == 2
    assert find_column(header, r"不存在") is None
    assert find_column([], r"x") is None


def test_is_divider_row_only_dash_colon_space():
    assert is_divider_row(["---", ":---:", " - "]) is True
    assert is_divider_row(["", " "]) is True
    assert is_divider_row([]) is True
    assert is_divider_row(["---", "x"]) is False
    assert is_divider_row(["abc", "---"]) is False
