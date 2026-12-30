"""组合模型：把命令行参数展开成规范化的 combo 列表。

combo 名规范（同时用作构建子目录名与日志前缀）：

    <cc 别名>-<bits>-O<opt>     例：g++-64-O2、cl32-32-O0

要点
    * `--cxx/--bits/--opt` 三段做笛卡尔积展开，别名保持大小写与 `+`；
    * `--combos a,b,c` 点名时直接反解析 combo 名，不再做笛卡尔积；
    * 数值段支持 `0-3` 区间语法（`--opt 0-2` == `--opt 0,1,2`）；
    * 不依赖 dict 迭代序：展开顺序固定为 cxx → bits → opt 三重循环。
"""

from __future__ import absolute_import

import re

VALID_BITS = (32, 64)
VALID_OPT = (0, 1, 2, 3)

# combo 名反解析：cc 别名贪婪在前，位数与优化档从右锚定。
COMBO_RE = re.compile(r"^(?P<cc>.+)-(?P<bits>32|64)-O(?P<opt>[0-9]+)$")

# combo 名要当**目录名**用：路径分隔符、Windows 非法字符、前导点一律收掉
_UNSAFE = re.compile(r"[^0-9A-Za-z._+\-]+")


def alias_for_spec(spec):
    """把 `--cxx` 取值收成可做目录名的短别名。

    wrapper/绝对路径场景（`/opt/wr/g++-12.exe`、`C:\\tools\\cl.exe`）如果
    原样进 combo 名，拼出来的构建目录会变成**绝对路径**（实测炸在
    `/bin/false-64-O2` 上，PermissionError 崩栈）。这里取 basename、去
    `.exe`、把非法字符换成 `_`，并禁止前导点（防 `..` 越界）。
    """
    text = str(spec or "").strip()
    base = text.replace("\\", "/").rsplit("/", 1)[-1]
    if base.lower().endswith(".exe"):
        base = base[:-4]
    base = _UNSAFE.sub("_", base)
    base = base.lstrip(".")
    return base or "cxx"


class Combo(object):
    """一个矩阵格：编译器别名 + 位数 + 优化档（纯规格，不含路径）。"""

    __slots__ = ("cxx", "bits", "opt")

    def __init__(self, cxx, bits, opt):
        self.cxx = cxx
        self.bits = int(bits)
        self.opt = int(opt)

    @property
    def name(self):
        return combo_name(self.cxx, self.bits, self.opt)

    def as_dict(self):
        return {"cxx": self.cxx, "bits": self.bits, "opt": self.opt}

    def __eq__(self, other):
        return (isinstance(other, Combo) and self.cxx == other.cxx
                and self.bits == other.bits and self.opt == other.opt)

    def __ne__(self, other):
        return not self.__eq__(other)

    def __hash__(self):
        return hash((self.cxx, self.bits, self.opt))

    def __repr__(self):
        return "Combo(%s)" % self.name


def combo_name(cxx, bits, opt):
    """combo 规范名（唯一入口，禁止各处自行拼接）。"""
    return "%s-%d-O%d" % (alias_for_spec(cxx), int(bits), int(opt))


def parse_int_list(text, what, allowed=None):
    """解析 `0,1,2-3` 形式的整数列表（支持 `A-B` 闭区间）。

    返回 (列表, 错误说明或 None)；列表保持用户书写顺序并去重。
    """
    out = []
    for raw in str(text).split(","):
        token = raw.strip()
        if not token:
            continue
        span = re.match(r"^(\d+)\s*-\s*(\d+)$", token)
        if span:
            lo, hi = int(span.group(1)), int(span.group(2))
            if lo > hi:
                return None, "%s 区间反向：%r" % (what, token)
            values = list(range(lo, hi + 1))
        else:
            if not re.match(r"^\d+$", token):
                return None, "%s 不是整数或区间：%r" % (what, token)
            values = [int(token)]
        for v in values:
            if allowed is not None and v not in allowed:
                return None, ("%s 取值 %d 不在允许集合 %s"
                              % (what, v,
                                 ",".join(str(a) for a in allowed)))
            if v not in out:
                out.append(v)
    if not out:
        return None, "%s 为空" % what
    return out, None


def parse_split_list(text, what):
    """逗号分隔的字符串列表（编译器别名用）；返回 (列表, 错误或 None)。"""
    out = []
    for raw in str(text).split(","):
        token = raw.strip()
        if token and token not in out:
            out.append(token)
    if not out:
        return None, "%s 为空" % what
    return out, None


def expand_combos(cxx_list, bits_list, opt_list):
    """笛卡尔积展开（cxx → bits → opt 固定序）；返回 Combo 列表。"""
    combos = []
    seen = set()
    for cxx in cxx_list:
        for bits in bits_list:
            for opt in opt_list:
                combo = Combo(cxx, bits, opt)
                if combo.name in seen:
                    continue
                seen.add(combo.name)
                combos.append(combo)
    return combos


def parse_combo_names(text):
    """解析 `--combos a,b,c` 点名串；返回 (Combo 列表, 错误或 None)。"""
    out = []
    for raw in str(text).split(","):
        token = raw.strip()
        if not token:
            continue
        m = COMBO_RE.match(token)
        if not m:
            return None, ("combo 名不合规：%r（应为 <cc>-<32|64>-O<opt>，"
                          "如 g++-64-O2）" % token)
        bits = int(m.group("bits"))
        opt = int(m.group("opt"))
        if bits not in VALID_BITS:
            return None, "combo %r 位数非法：%d" % (token, bits)
        if opt not in VALID_OPT:
            return None, ("combo %r 优化档 %d 非法（允许 0-3）"
                          % (token, opt))
        combo = Combo(m.group("cc"), bits, opt)
        if combo not in out:
            out.append(combo)
    if not out:
        return None, "--combos 为空"
    return out, None


def resolve_combos(cxx=None, bits=None, opt=None, names=None):
    """按 CLI 参数得到 combo 列表；返回 (combos 或 None, 错误或 None)。

    规则：给了 names（--combos）则直接点名，忽略 cxx/bits/opt；否则三段
    笛卡尔积，缺省用 cxx=g++、bits=64、opt=2。
    """
    if names:
        return parse_combo_names(names)
    cxx_list, err = parse_split_list(cxx or "g++", "--cxx")
    if err:
        return None, err
    bits_list, err = parse_int_list(bits or "64", "--bits", VALID_BITS)
    if err:
        return None, err
    opt_list, err = parse_int_list(opt or "2", "--opt", VALID_OPT)
    if err:
        return None, err
    combos = expand_combos(cxx_list, bits_list, opt_list)
    if not combos:
        return None, "展开后没有任何组合"
    return combos, None
