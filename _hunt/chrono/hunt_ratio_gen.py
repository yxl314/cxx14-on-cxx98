#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""hunt_ratio_gen.py —— 生成 cxx14::ratio vs std::ratio 的编译期差分 TU。

用法：python3 hunt_ratio_gen.py > hunt_ratio.cpp
       g++ -std=c++14 -O1 -Wall -Wextra -pedantic -Werror -Iinclude hunt_ratio.cpp

覆盖：ratio<N,D> 约分/符号、ratio_multiply/divide/add/subtract、ratio_less 系列、
SI 前缀别名。组合在 Python 侧用精确有理数筛选「结果 num/den 可表示」的实例
（标准规定 ratio 运算只在结果不可表示时 ill-formed；中间量溢出但最终可表示的
实例必须被接受——这是历史 BUG 面）。std 侧与 cxx14 侧逐项 static_assert。
"""
import math
import random
import sys

IMAX = 2 ** 63 - 1
IMIN = -IMAX - 1
random.seed(20261207)

# 值域：含 1、质数、接近 intmax 的极端值
VALS = [1, 2, 3, 5, 7, 11, 13, 17, 19, 23, 29, 31, 37, 41, 43, 47,
        60, 100, 999, 1000, 1024, 3600, 1000000, 1000000000]
EXTREMES = [IMAX, IMAX - 1, IMAX // 2, IMAX // 3, 2 ** 62, 2 ** 61,
            -(IMAX // 2), -(IMAX // 3)]


def norm(n, d):
    """约分为最简、分母为正；返回 (num, den) 或 None（不可表示）。"""
    if d == 0:
        return None
    if n == 0:
        return (0, 1)
    g = math.gcd(abs(n), abs(d))
    n //= g
    d //= g
    if d < 0:
        n, d = -n, -d
    if not (IMIN <= n <= IMAX and 1 <= d <= IMAX):
        return None
    return (n, d)


def add(n1, d1, n2, d2):
    return norm(n1 * d2 + n2 * d1, d1 * d2)


def sub(n1, d1, n2, d2):
    return norm(n1 * d2 - n2 * d1, d1 * d2)


def mul(n1, d1, n2, d2):
    return norm(n1 * n2, d1 * d2)


def div(n1, d1, n2, d2):
    if n2 == 0:
        return None
    return norm(n1 * d2, d1 * n2)


def less(n1, d1, n2, d2):
    return n1 * d2 < n2 * d1


def main():
    out = []
    out.append("// 由 hunt_ratio_gen.py 生成：cxx14::ratio vs std::ratio 编译期差分")
    out.append("// 编译：g++ -std=c++14 -O1 -Wall -Wextra -pedantic -Werror -Iinclude hunt_ratio.cpp")
    out.append("#include <ratio>")
    out.append("#include <cxx14/chrono/ratio.hpp>")
    out.append("")
    out.append("template<intmax_t N, intmax_t D> struct C14R { typedef cxx14::ratio<N, D> type; };")
    out.append("template<intmax_t N, intmax_t D> struct StdR { typedef std::ratio<N, D> type; };")
    out.append("")
    out.append("#define RATIO_EQ(N1,D1,N2,D2) \\")
    out.append("  static_assert(cxx14::ratio<N1,D1>::num == std::ratio<N1,D1>::num, \"ratio num\"); \\")
    out.append("  static_assert(cxx14::ratio<N1,D1>::den == std::ratio<N1,D1>::den, \"ratio den\"); \\")
    out.append("  static_assert(cxx14::ratio_less<cxx14::ratio<N1,D1>, cxx14::ratio<N2,D2> >::value \\")
    out.append("                == std::ratio_less<std::ratio<N1,D1>, std::ratio<N2,D2> >::value, \"ratio_less\"); \\")
    out.append("  static_assert(cxx14::ratio_equal<cxx14::ratio<N1,D1>, cxx14::ratio<N2,D2> >::value \\")
    out.append("                == std::ratio_equal<std::ratio<N1,D1>, std::ratio<N2,D2> >::value, \"ratio_equal\");")
    out.append("")
    out.append("#define RATIO_ARITH(N1,D1,N2,D2) \\")
    out.append("  static_assert(cxx14::ratio_multiply<cxx14::ratio<N1,D1>, cxx14::ratio<N2,D2> >::num \\")
    out.append("                == std::ratio_multiply<std::ratio<N1,D1>, std::ratio<N2,D2> >::num, \"mul num\"); \\")
    out.append("  static_assert(cxx14::ratio_multiply<cxx14::ratio<N1,D1>, cxx14::ratio<N2,D2> >::den \\")
    out.append("                == std::ratio_multiply<std::ratio<N1,D1>, std::ratio<N2,D2> >::den, \"mul den\"); \\")
    out.append("  static_assert(cxx14::ratio_divide<cxx14::ratio<N1,D1>, cxx14::ratio<N2,D2> >::num \\")
    out.append("                == std::ratio_divide<std::ratio<N1,D1>, std::ratio<N2,D2> >::num, \"div num\"); \\")
    out.append("  static_assert(cxx14::ratio_divide<cxx14::ratio<N1,D1>, cxx14::ratio<N2,D2> >::den \\")
    out.append("                == std::ratio_divide<std::ratio<N1,D1>, std::ratio<N2,D2> >::den, \"div den\"); \\")
    out.append("  static_assert(cxx14::ratio_add<cxx14::ratio<N1,D1>, cxx14::ratio<N2,D2> >::num \\")
    out.append("                == std::ratio_add<std::ratio<N1,D1>, std::ratio<N2,D2> >::num, \"add num\"); \\")
    out.append("  static_assert(cxx14::ratio_add<cxx14::ratio<N1,D1>, cxx14::ratio<N2,D2> >::den \\")
    out.append("                == std::ratio_add<std::ratio<N1,D1>, std::ratio<N2,D2> >::den, \"add den\"); \\")
    out.append("  static_assert(cxx14::ratio_subtract<cxx14::ratio<N1,D1>, cxx14::ratio<N2,D2> >::num \\")
    out.append("                == std::ratio_subtract<std::ratio<N1,D1>, std::ratio<N2,D2> >::num, \"sub num\"); \\")
    out.append("  static_assert(cxx14::ratio_subtract<cxx14::ratio<N1,D1>, cxx14::ratio<N2,D2> >::den \\")
    out.append("                == std::ratio_subtract<std::ratio<N1,D1>, std::ratio<N2,D2> >::den, \"sub den\");")
    out.append("")
    out.append("int main() { return 0; }")
    out.append("")

    # 1) 单个 ratio 的约分/符号（含负分母、负分子）
    pairs = []
    for n in VALS + EXTREMES:
        for d in VALS + [-1, -3, -1000] + [IMAX, IMAX - 1, IMAX // 2]:
            if d == 0:
                continue
            if norm(n, d) is None:
                continue
            pairs.append((n, d))
    rnd = random.Random(7)
    rnd.shuffle(pairs)
    pairs = pairs[:800]
    for (n, d) in pairs:
        out.append("static_assert(cxx14::ratio<%d, %d>::num == std::ratio<%d, %d>::num, \"red num\");"
                   % (n, d, n, d))
        out.append("static_assert(cxx14::ratio<%d, %d>::den == std::ratio<%d, %d>::den, \"red den\");"
                   % (n, d, n, d))

    # 2) 二元运算组合（结果可表示才生成）
    combos = 0
    for _ in range(6000):
        n1 = rnd.choice(VALS + EXTREMES)
        d1 = rnd.choice(VALS)
        n2 = rnd.choice(VALS + EXTREMES)
        d2 = rnd.choice(VALS)
        r = add(n1, d1, n2, d2)
        sb = sub(n1, d1, n2, d2)
        mm = mul(n1, d1, n2, d2)
        dd = div(n1, d1, n2, d2)
        if r is None or sb is None or mm is None or dd is None:
            continue
        out.append("RATIO_ARITH(%d, %d, %d, %d)" % (n1, d1, n2, d2))
        combos += 1
        if combos >= 1500:
            break

    # 3) ratio_less 全序抽样（含跨符号）
    for _ in range(800):
        n1 = rnd.choice(VALS + EXTREMES + [-x for x in VALS])
        d1 = rnd.choice(VALS)
        n2 = rnd.choice(VALS + EXTREMES + [-x for x in VALS])
        d2 = rnd.choice(VALS)
        out.append("static_assert(cxx14::ratio_less<cxx14::ratio<%d,%d>, cxx14::ratio<%d,%d> >::value "
                   "== std::ratio_less<std::ratio<%d,%d>, std::ratio<%d,%d> >::value, \"less\");"
                   % (n1, d1, n2, d2, n1, d1, n2, d2))

    # 4) SI 前缀别名
    sis = ["atto", "femto", "pico", "nano", "micro", "milli", "centi", "deci",
           "deca", "hecto", "kilo", "mega", "giga", "tera", "peta", "exa"]
    for s in sis:
        out.append("static_assert(cxx14::%s::num == std::%s::num, \"SI %s num\");"
                   % (s, s, s))
        out.append("static_assert(cxx14::%s::den == std::%s::den, \"SI %s den\");"
                   % (s, s, s))

    sys.stdout.write("\n".join(out) + "\n")


if __name__ == "__main__":
    main()
