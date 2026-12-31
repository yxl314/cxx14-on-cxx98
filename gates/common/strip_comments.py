#!/usr/bin/env python3
"""移除仓库源码注释（默认排除 third_party/ 与 .git/ 等目录）。

按扩展名/文件名识别 C/C++、Python、CMake、Shell、YAML、MASM(.asm)、Makefile 等语言。
默认只预览；--apply 写回，--check 有改动时退出 1，--keep 指定保留的注释正则。
"""
import argparse
import codecs
import fnmatch
import io
import os
import re
import sys
import tokenize

_HERE = os.path.dirname(os.path.abspath(__file__))
sys.path[:0] = [_HERE]
from gate.layout import default_repo
from gate.selftest import SelfChecks

C_EXTS = {
    ".c", ".cc", ".cpp", ".cxx", ".c++", ".h", ".hh", ".hpp", ".hxx",
    ".h++", ".inl", ".ipp", ".tcc",
}
SKIP_DIRS = {".git", ".hg", ".svn", "__pycache__", ".pytest_cache", ".cache"}
DEFAULT_EXCLUDES = ("third_party/",)
HEX_DIGITS = "0123456789abcdefABCDEF"


def _guess_extensionless(path):
    name = os.path.basename(path)
    low = name.lower()
    if low in ("makefile", "gnumakefile"):
        return "make"
    if name in ("BUCK", "WORKSPACE", "BUILD.bazel"):
        return "python"
    if low in ("license", "copying", "copying3", "changes", "version"):
        return None
    try:
        with open(path, "rb") as fh:
            head = fh.read(512).decode("utf-8", "ignore")
    except OSError:
        return None
    if head.startswith("#!"):
        if "python" in head:
            return "python"
        if "sh" in head or "bash" in head:
            return "shell"
    if any(tok in head for tok in ("#include", "#ifndef", "#if ", "/*", "//")):
        return "c"
    return None


SPECIAL_NAMES = {
    "cmakelists.txt": "cmake", "doxyfile.in": "hash",
    ".gitignore": "hash", ".clang-tidy": "hash", ".cmd": "shell",
    "buck": "python", "workspace": "python", "build.bazel": "python",
    "makefile": "make", "gnumakefile": "make",
}
EXT_LANG = {ext: "c" for ext in C_EXTS}
EXT_LANG.update({
    ".cmake": "cmake", ".rc": "c", ".dot": "c", ".lst": "c",
    ".modulemap": "c", ".s": "gas", ".def": "def", ".tex": "tex",
    ".pl": "perl", ".bat": "batch", ".html": "xml", ".svg": "xml",
    ".xml": "xml", ".py": "python", ".sh": "shell", ".bash": "shell",
    ".yml": "yaml", ".yaml": "yaml", ".asm": "masm", ".ini": "hash",
    ".sln": "hash",
})


def _language_by_suffix(low, ext):
    if low.endswith(".cmake.in"):
        return "cmake"
    if low.endswith(".sh.in"):
        return "shell"
    if low.endswith(".hpp.in") or low.endswith(".h.in"):
        return "c"
    return None


def language_for(path):
    """按文件名/扩展名返回处理器名；不支持返回 None。"""
    low = os.path.basename(path).lower()
    ext = os.path.splitext(low)[1]
    lang = SPECIAL_NAMES.get(low)
    if lang:
        return lang
    lang = EXT_LANG.get(ext)
    if lang:
        return lang
    lang = _language_by_suffix(low, ext)
    if lang:
        return lang
    if not ext:
        return _guess_extensionless(path)
    return None


def _compile_keep(patterns):
    if not patterns:
        return None
    return re.compile("|".join("(?:%s)" % p for p in patterns))


def _is_kept(pattern, comment):
    return bool(pattern and pattern.search(comment))


def _trim_out_ws(out):
    """删除输出末尾的水平空白（不跨越换行）。"""
    while out:
        tail = out[-1].rstrip(" \t")
        if tail:
            out[-1] = tail
            return
        out.pop()


def _only_newlines(text):
    return "".join(ch for ch in text if ch in "\r\n")


def _block_newlines(text):
    out, i, n = [], 0, len(text)
    while i < n:
        if text[i] == "\\" and i + 1 < n and text[i + 1] in "\r\n":
            if text.startswith("\r\n", i + 1):
                out.append("\\\r\n")
                i += 3
            else:
                out.append("\\" + text[i + 1])
                i += 2
            continue
        if text.startswith("\r\n", i):
            out.append("\r\n")
            i += 2
            continue
        if text[i] in "\r\n":
            out.append(text[i])
        i += 1
    return "".join(out)


def _skip_quoted(text, i, quote, allow_newline=False):
    """从引号内容起点扫描到闭合引号之后；未闭合/非法换行时安全返回。"""
    n = len(text)
    while i < n:
        ch = text[i]
        if ch == "\\":
            if text.startswith("\r\n", i + 1):
                i += 3
            else:
                i += 2
            continue
        if ch == quote:
            return i + 1
        if not allow_newline and ch in "\r\n":
            return i
        i += 1
    return n


def _raw_end(text, after_quote):
    """解析 C++ raw string：after_quote 指向 R" 的引号之后。"""
    n = len(text)
    j = after_quote
    start = j
    while j < n and j - start <= 16:
        ch = text[j]
        if ch == "(":
            delim = text[start:j]
            break
        if ch in " \t\r\n()\\":
            return None
        j += 1
    else:
        return None
    if j >= n:
        return None
    marker = ")" + delim + '"'
    end = text.find(marker, j + 1)
    return n if end < 0 else end + len(marker)


def _raw_end_at_prefix(text, i):
    if i > 0 and (text[i - 1].isalnum() or text[i - 1] in "_$"):
        return None
    for pref in ('u8R"', 'uR"', 'UR"', 'LR"', 'R"'):
        if text.startswith(pref, i):
            return _raw_end(text, i + len(pref))
    return None


def _digit_sep(text, i):
    return (0 < i < len(text) - 1 and text[i - 1] in HEX_DIGITS
            and text[i + 1] in HEX_DIGITS)


def _line_comment_end(text, start, splice):
    """start 指向 // 或 #；返回 (end, comment)。splice 控制反斜杠续行。"""
    n = len(text)
    j = start + (2 if text.startswith("//", start) else 1)
    while j < n:
        ch = text[j]
        if ch in "\r\n":
            break
        if splice and ch == "\\":
            if text.startswith("\n", j + 1):
                j += 2
                continue
            if text.startswith("\r\n", j + 1):
                j += 3
                continue
        j += 1
    return j, text[start:j]


def _remove_line(out, text, start, splice, keep_pat, keep_whole=False):
    """删除一条行注释；keep_whole 时保留原文（Python 首行 shebang 用）。"""
    end, comment = _line_comment_end(text, start, splice)
    if keep_whole or _is_kept(keep_pat, comment):
        out.append(text[start:end])
        return end
    _trim_out_ws(out)
    out.append(_only_newlines(comment))
    return end


def _remove_block(out, text, start, end, keep_pat, preserve_splice=False):
    comment = text[start:end]
    if _is_kept(keep_pat, comment):
        out.append(comment)
        return
    nl = _block_newlines(comment) if preserve_splice else _only_newlines(comment)
    if nl:
        _trim_out_ws(out)
        out.append(nl)
        return
    prev = text[start - 1] if start > 0 else "\n"
    nxt = text[end] if end < len(text) else "\n"
    if prev in " \t\r\n":
        if nxt in "\r\n" or end >= len(text):
            _trim_out_ws(out)
        return
    if nxt in " \t\r\n" or end >= len(text):
        return
    out.append(" ")


def _block_end(text, start):
    end = text.find("*/", start + 2)
    return len(text) if end < 0 else end + 2


def strip_c_family(text, keep_pat=None):
    out, seg, i, n = [], 0, 0, len(text)
    while i < n:
        ch = text[i]
        if ch == "/" and i + 1 < n and text[i + 1] == "/":
            out.append(text[seg:i])
            i = _remove_line(out, text, i, True, keep_pat)
            seg = i
        elif ch == "/" and i + 1 < n and text[i + 1] == "*":
            out.append(text[seg:i])
            end = _block_end(text, i)
            _remove_block(out, text, i, end, keep_pat, True)
            i = seg = end
        elif ch == '"':
            i = _skip_quoted(text, i + 1, '"')
        elif ch == "'":
            i = i + 1 if _digit_sep(text, i) else _skip_quoted(text, i + 1, "'")
        elif ch in "uULR":
            end = _raw_end_at_prefix(text, i)
            i = end if end is not None else i + 1
        else:
            i += 1
    out.append(text[seg:])
    return "".join(out)


def strip_python(text, keep_pat=None):
    lines = text.splitlines(True)
    toks = tokenize.generate_tokens(io.StringIO(text).readline)
    changes = {}
    for tok in toks:
        if tok.type != tokenize.COMMENT:
            continue
        row, col = tok.start
        end_col = tok.end[1]
        comment = tok.string
        keep = _is_kept(keep_pat, comment)
        if row == 1 and comment.startswith("#!"):
            keep = True
        if keep:
            continue
        changes.setdefault(row, []).append((col, end_col))
    for row, spans in changes.items():
        line = lines[row - 1]
        for col, end_col in sorted(spans, reverse=True):
            prefix = line[:col]
            suffix = line[end_col:]
            if not prefix.strip(" \t"):
                line = suffix
            else:
                line = prefix.rstrip(" \t") + suffix
        lines[row - 1] = line
    return "".join(lines)


BRACKET_RE = re.compile(r"\[(=*)\[")


def _bracket_open(text, i):
    m = BRACKET_RE.match(text, i)
    return len(m.group(1)) if m else None


def _bracket_end(text, start, eq):
    marker = "]" + "=" * eq + "]"
    pos = text.find(marker, start)
    return len(text) if pos < 0 else pos + len(marker)


def strip_cmake(text, keep_pat=None):
    out, seg, i, n = [], 0, 0, len(text)
    while i < n:
        ch = text[i]
        if ch == '"':
            i = _skip_quoted(text, i + 1, '"', allow_newline=True)
        elif ch == "[":
            eq = _bracket_open(text, i)
            if eq is None:
                i += 1
            else:
                i = _bracket_end(text, i + eq + 2, eq)
        elif ch == "#":
            if i + 1 < n and text[i + 1] == "[":
                eq = _bracket_open(text, i + 1)
                if eq is not None:
                    out.append(text[seg:i])
                    end = _bracket_end(text, i + eq + 3, eq)
                    _remove_block(out, text, i, end, keep_pat)
                    i = seg = end
                    continue
            out.append(text[seg:i])
            i = _remove_line(out, text, i, False, keep_pat)
            seg = i
        else:
            i += 1
    out.append(text[seg:])
    return "".join(out)


def _skip_shell_single(text, i, escapes=False):
    n = len(text)
    while i < n:
        ch = text[i]
        if escapes and ch == "\\":
            i += 2
            continue
        if ch == "'":
            return i + 1
        i += 1
    return n


def _skip_shell_double(text, i):
    n = len(text)
    while i < n:
        ch = text[i]
        if ch == "\\":
            i += 2
            continue
        if ch == '"':
            return i + 1
        i += 1
    return n


def _skip_shell_backtick(text, i):
    n = len(text)
    while i < n:
        ch = text[i]
        if ch == "\\":
            i += 2
            continue
        if ch == "`":
            return i + 1
        i += 1
    return n


def _shell_comment_start(text, i):
    if i == 0:
        return True
    prev = text[i - 1]
    if prev not in " \t\r\n;|&()<>":
        return False
    if prev == "{" and i >= 2 and text[i - 2] == "$":
        return False
    return True


def _strip_line_comment(out, text, seg, i, keep_pat):
    """截断行注释前段并移除注释；返回新的未刷新段起点。"""
    out.append(text[seg:i])
    keep_whole = i == 0 and text.startswith("#!")
    return _remove_line(out, text, i, False, keep_pat, keep_whole)


def strip_shell(text, keep_pat=None):
    out, seg, i, n = [], 0, 0, len(text)
    while i < n:
        ch = text[i]
        if ch == "\\":
            i += 2 if i + 1 < n else 1
        elif ch == "'":
            i = _skip_shell_single(text, i + 1, i > 0 and text[i - 1] == "$")
        elif ch == '"':
            i = _skip_shell_double(text, i + 1)
        elif ch == "`":
            i = _skip_shell_backtick(text, i + 1)
        elif ch == "#" and _shell_comment_start(text, i):
            i = _strip_line_comment(out, text, seg, i, keep_pat)
            seg = i
        else:
            i += 1
    out.append(text[seg:])
    return "".join(out)


def _yaml_skip_quote(line, i, quote):
    n = len(line)
    i += 1
    while i < n:
        ch = line[i]
        if quote == "'" and ch == "'":
            if i + 1 < n and line[i + 1] == "'":
                i += 2
                continue
            return i + 1
        if quote == '"' and ch == "\\":
            i += 2
            continue
        if quote == '"' and ch == '"':
            return i + 1
        i += 1
    return n


def _yaml_line_comment(line, keep_pat):
    out, i, n = [], 0, len(line)
    while i < n:
        ch = line[i]
        if ch in "'\"":
            j = _yaml_skip_quote(line, i, ch)
            out.append(line[i:j])
            i = j
            continue
        if ch == "#" and (i == 0 or line[i - 1] in " \t"):
            comment = line[i:].rstrip("\r\n")
            if _is_kept(keep_pat, comment):
                out.append(line[i:])
            else:
                while out and out[-1] in " \t":
                    out.pop()
                out.append(line[i + len(comment):])
            return "".join(out)
        out.append(ch)
        i += 1
    return "".join(out)

YAML_BLOCK_END_RE = re.compile(r"(?:^|[:\-?]\s)[|>][-+0-9]*\s*$")


def strip_yaml(text, keep_pat=None):
    lines = text.splitlines(True)
    out, block_indent = [], None
    for line in lines:
        stripped = line.strip()
        indent = len(line) - len(line.lstrip(" "))
        if block_indent is not None:
            if stripped == "" or indent > block_indent:
                out.append(line)
                continue
            block_indent = None
        new_line = _yaml_line_comment(line, keep_pat)
        out.append(new_line)
        body = new_line.rstrip("\r\n")
        if body.strip() and YAML_BLOCK_END_RE.search(body):
            block_indent = len(body) - len(body.lstrip(" "))
    return "".join(out)


def strip_masm(text, keep_pat=None):
    out = []
    for line in text.splitlines(True):
        idx, quote = None, None
        i = 0
        while i < len(line):
            ch = line[i]
            if quote:
                if ch == quote:
                    quote = None
            elif ch in "'\"":
                quote = ch
            elif ch == ";":
                idx = i
                break
            i += 1
        if idx is None or _is_kept(keep_pat, line[idx:].rstrip("\r\n")):
            out.append(line)
        else:
            out.append(line[:idx].rstrip(" \t") + line[len(line.rstrip("\r\n")):])
    return "".join(out)


def _strip_full_lines(text, marker, keep_pat=None):
    out = []
    for line in text.splitlines(True):
        content = line.rstrip("\r\n")
        eol = line[len(content):]
        body = content.lstrip(" \t")
        if body.startswith(marker):
            if _is_kept(keep_pat, body):
                out.append(line)
            else:
                out.append(eol)
        else:
            out.append(line)
    return "".join(out)


def strip_hash_line(text, keep_pat=None):
    return _strip_full_lines(text, "#", keep_pat)


def strip_gas(text, keep_pat=None):
    return _strip_full_lines(strip_c_family(text, keep_pat), "#", keep_pat)


def strip_def(text, keep_pat=None):
    return _strip_full_lines(strip_c_family(text, keep_pat), ";", keep_pat)


def strip_tex(text, keep_pat=None):
    out = []
    for line in text.splitlines(True):
        content = line.rstrip("\r\n")
        eol = line[len(content):]
        i, cut = 0, None
        while i < len(content):
            if content[i] == "\\":
                i += 2
                continue
            if content[i] == "%":
                cut = i
                break
            i += 1
        if cut is None:
            out.append(line)
        elif _is_kept(keep_pat, content[cut:]):
            out.append(line)
        else:
            out.append(content[:cut].rstrip(" \t") + eol)
    return "".join(out)


def _skip_perl_regex(text, i):
    n = len(text)
    i += 1
    in_class = False
    while i < n:
        ch = text[i]
        if ch == "\\":
            i += 2
            continue
        if ch == "[":
            in_class = True
        elif ch == "]":
            in_class = False
        elif ch == "/" and not in_class:
            return i + 1
        elif ch in "\r\n":
            return i
        i += 1
    return n


def strip_perl(text, keep_pat=None):
    out, seg, i, n = [], 0, 0, len(text)
    while i < n:
        ch = text[i]
        if ch in "'\"":
            if ch == "\"":
                i = _skip_quoted(text, i + 1, ch)
            else:
                i = _skip_shell_single(text, i + 1, True)
        elif ch == "/" and (i == 0 or text[i - 1] in "=(~,![{"
                             or (text[i - 1] == "m" and (i < 2 or not text[i - 2].isalnum()))):
            i = _skip_perl_regex(text, i)
        elif ch == "#":
            i = _strip_line_comment(out, text, seg, i, keep_pat)
            seg = i
        else:
            i += 1
    out.append(text[seg:])
    return "".join(out)


def strip_batch(text, keep_pat=None):
    out = []
    for line in text.splitlines(True):
        body = line.lstrip(" \t")
        low = body.lower()
        if low.startswith("rem ") or low.startswith("::"):
            if not _is_kept(keep_pat, body):
                line = line[len(line.rstrip("\r\n")):]
        out.append(line)
    return "".join(out)


def strip_xml(text, keep_pat=None):
    def repl(match):
        comment = match.group(0)
        if _is_kept(keep_pat, comment):
            return comment
        return _only_newlines(comment)
    return re.sub(r"<!--.*?-->", repl, text, flags=re.S)


HANDLERS = {
    "c": strip_c_family,
    "python": strip_python,
    "cmake": strip_cmake,
    "shell": strip_shell,
    "yaml": strip_yaml,
    "masm": strip_masm,
    "hash": strip_hash_line,
    "make": strip_hash_line,
    "gas": strip_gas,
    "def": strip_def,
    "tex": strip_tex,
    "perl": strip_perl,
    "batch": strip_batch,
    "xml": strip_xml,
}


def _excluded(rel, patterns):
    rel = rel.replace("\\", "/")
    for pat in patterns:
        pat = pat.replace("\\", "/")
        if pat.endswith("/"):
            if rel == pat[:-1] or rel.startswith(pat):
                return True
        elif rel == pat or rel.startswith(pat + "/"):
            return True
        elif fnmatch.fnmatch(rel, pat):
            return True
    return False


def _walk(root, excludes):
    for dirpath, dirnames, names in os.walk(root):
        dirnames[:] = sorted(d for d in dirnames if d not in SKIP_DIRS)
        for name in sorted(names):
            path = os.path.join(dirpath, name)
            rel = os.path.relpath(path, root).replace(os.sep, "/")
            if not _excluded(rel, excludes):
                yield path


def _collect(root, inputs, excludes):
    if not inputs:
        return list(_walk(root, excludes))
    files = []
    for item in inputs:
        path = item if os.path.isabs(item) else os.path.abspath(item)
        if os.path.isfile(path):
            files.append(path)
        elif os.path.isdir(path):
            files.extend(_walk(path, excludes))
        else:
            print("warning: not found: %s" % item, file=sys.stderr)
    return files


def _read_file(path):
    with open(path, "rb") as fh:
        raw = fh.read()
    if b"\x00" in raw[:8192]:
        return None, None, None
    bom = raw.startswith(codecs.BOM_UTF8)
    try:
        encoding = "utf-8"
        text = raw.decode("utf-8-sig" if bom else "utf-8")
    except UnicodeDecodeError:
        encoding = "latin-1"
        bom = False
        text = raw.decode("latin-1")
    return text, encoding, bom


def _write_file(path, text, encoding, bom):
    data = text.encode(encoding)
    if bom:
        data = codecs.BOM_UTF8 + data
    with open(path, "wb") as fh:
        fh.write(data)


def _line_entries(old_lines, new_lines):
    entries = []
    for old_line, new_line in zip(old_lines, new_lines):
        removed = bool(old_line.strip()) and not new_line.strip()
        entries.append((removed, new_line))
    return entries


def _drop_comment_lines(entries):
    out = []
    removed_since = False
    for removed, line in entries:
        if removed:
            removed_since = True
            continue
        if not line.strip() and removed_since and out and not out[-1].strip():
            continue
        out.append(line)
        removed_since = False
    return out


def _has_removed_before_code(entries):
    code_seen = False
    for removed, line in entries:
        if removed and not code_seen:
            return True
        if not removed and line.strip():
            code_seen = True
    return False


def _has_removed_after_code(entries):
    flag = False
    for removed, line in entries:
        if removed:
            flag = True
        elif line.strip():
            flag = False
    return flag


def _drop_emptied_lines(old_text, new_text):
    old_lines = old_text.splitlines(True)
    new_lines = new_text.splitlines(True)
    if len(old_lines) != len(new_lines):
        return new_text
    entries = _line_entries(old_lines, new_lines)
    out = _drop_comment_lines(entries)
    if _has_removed_before_code(entries):
        while out and not out[0].strip():
            out.pop(0)
    if _has_removed_after_code(entries):
        while out and not out[-1].strip():
            out.pop()
    return "".join(out)

def strip_text(text, lang, keep_pat):
    new_text = HANDLERS[lang](text, keep_pat)
    return _drop_emptied_lines(text, new_text)


def process_file(path, keep_pat):
    lang = language_for(path)
    if lang is None:
        return None
    try:
        text, encoding, bom = _read_file(path)
    except OSError as exc:
        print("warning: skip %s (%s)" % (path, exc), file=sys.stderr)
        return None
    if text is None:
        return None
    new_text = strip_text(text, lang, keep_pat)
    return text, new_text, encoding, bom


def selftest():
    checks = SelfChecks()

    def eq(label, got, want):
        checks.expect(label, got == want, "got=%r want=%r" % (got, want))

    eq("C 行注释", strip_c_family('int a = 1; // x\n'), "int a = 1;\n")
    eq("字符串内注释符号", strip_c_family('s = "// not"; /* c */\n'),
       's = "// not";\n')
    src = 'auto s = R"x(// raw /* x */)x"; // tail\n'
    eq("C++ raw string", strip_c_family(src),
       'auto s = R"x(// raw /* x */)x";\n')
    eq("数字分隔符", strip_c_family("int x = 1'000; // c\n"),
       "int x = 1'000;\n")
    eq("续行注释", strip_c_family("a // c \\\nnext\nb\n"), "a\n\nb\n")
    eq("块注释保留行号", strip_c_family("a /* x\ny */ b\n"), "a\n b\n")
    eq("Python", strip_python("# c\nx = '#'  # d\n"), "\nx = '#'\n")
    eq("CMake", strip_cmake("# c\nset(A \"#x\")\n"), '\nset(A "#x")\n')
    eq("Shell", strip_shell("#!/bin/sh\n# c\necho \"#x\" ${#A}\n"),
       "#!/bin/sh\n\necho \"#x\" ${#A}\n")
    eq("YAML", strip_yaml("# c\nk: v # d\n"), "\nk: v\n")
    eq("MASM", strip_masm("; c\nmov eax, 1\n"), "\nmov eax, 1\n")
    eq("keep 正则", strip_c_family("// SPDX\nint x; // c\n",
                                   re.compile("SPDX")), "// SPDX\nint x;\n")
    eq("续行宏注释",
       strip_c_family("#define M(x) \\\n  x /* a \\\n b */ \\\n  y\n"),
       "#define M(x) \\\n  x\\\n \\\n  y\n")
    eq("hash 行注释", strip_hash_line("# c\nkey: v\n"), "\nkey: v\n")
    eq("gas", strip_gas("sym#\n# 1 \"x\"\n// c\n"), "sym#\n\n\n")
    eq("def", strip_def("; c\n*foo*;\n"), "\n*foo*;\n")
    eq("tex", strip_tex("% c\n50\\% ok\n"), "\n50\\% ok\n")
    eq("perl", strip_perl("#!/usr/bin/perl\n# c\nm/^#x/; # d\n"),
       "#!/usr/bin/perl\n\nm/^#x/;\n")
    eq("xml", strip_xml("<!-- c -->\n<a/>\n"), "\n<a/>\n")
    eq("drop emptied", _drop_emptied_lines("// c\nint x;\n", "\nint x;\n"),
       "int x;\n")
    eq("keep blank", _drop_emptied_lines("a\n\nb\n", "a\n\nb\n"),
       "a\n\nb\n")
    eq("drop comment block",
       _drop_emptied_lines("a\n\n// c\n\nb\n", "a\n\n\n\nb\n"),
       "a\n\nb\n")
    eq("drop leading comments",
       _drop_emptied_lines("// a\n\n// b\n\nint x;\n", "\n\n\n\nint x;\n"),
       "int x;\n")
    eq("strip_text", strip_text("# c\nx = 1\n", "python", None), "x = 1\n")
    return checks.report("内建断言")


def _resolve_root(repo):
    return os.path.abspath(repo or default_repo())


def main(argv=None):
    parser = argparse.ArgumentParser(description="移除仓库源码注释")
    parser.add_argument("paths", nargs="*", help="指定文件或目录（默认整个仓库）")
    parser.add_argument("--repo", default=None,
                        help="仓库根（默认：本工具上一级）")
    parser.add_argument("--apply", action="store_true", help="写回文件（默认预览）")
    parser.add_argument("--check", action="store_true", help="只检查，有注释退出 1")
    parser.add_argument("--exclude", action="append", default=[],
                        help="额外排除相对路径/glob，可重复")
    parser.add_argument("--keep", action="append", default=[],
                        help="保留匹配的注释正则，可重复")
    parser.add_argument("--selftest", action="store_true", help="运行内建自检")
    args = parser.parse_args(argv)
    if args.selftest:
        return selftest()
    root = _resolve_root(args.repo)
    excludes = list(DEFAULT_EXCLUDES) + args.exclude
    keep_pat = _compile_keep(args.keep)
    files = _collect(root, args.paths, excludes)
    scanned = changed = 0
    for path in files:
        if language_for(path) is None:
            continue
        try:
            rel_root = os.path.relpath(path, root).replace(os.sep, "/")
        except ValueError:
            rel_root = path.replace(os.sep, "/")
        if not rel_root.startswith("..") and _excluded(rel_root, excludes):
            continue
        scanned += 1
        result = process_file(path, keep_pat)
        if result is None:
            continue
        old_text, new_text, encoding, bom = result
        if new_text == old_text:
            continue
        changed += 1
        rel = os.path.relpath(path, root).replace(os.sep, "/")
        if args.apply:
            _write_file(path, new_text, encoding, bom)
            print("stripped: %s" % rel)
        else:
            print("would strip: %s" % rel)
    print("scanned=%d changed=%d mode=%s" % (
        scanned, changed, "apply" if args.apply else "preview"))
    if args.check and changed:
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
