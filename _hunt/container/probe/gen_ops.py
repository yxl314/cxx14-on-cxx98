#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""生成 container 差分模糊测试操作流 ops.bin。

文件格式（小端，均为 uint32）：
  [magic=0xC0FFEE00][ncat=5][cnt0..cnt4] 然后按类别顺序：cnt 个 (c,a,b) int32 三元组。
类别顺序固定：0=SEQ, 1=ASSOC, 2=UNORDERED, 3=FWD, 4=ADAPTER。
两个 TU（std C++14 参考侧 / cxx14 C++98 被测侧）读取同一文件，逐 op 回放相同操作，
输出逐 op trace 后 diff。PRNG 用 xorshift32 保证与编译标准无关的可复现性。
"""
import struct
import sys

MASK = 0xFFFFFFFF


def xs32(state):
    x = state & MASK
    x ^= (x << 13) & MASK
    x ^= x >> 17
    x ^= (x << 5) & MASK
    return x & MASK


def gen(n, seed):
    s = seed & MASK
    out = []
    for _ in range(n):
        s = xs32(s)
        out.append(s)
    return out


def triples(vals):
    """把随机数打包成 (c,a,b) 三元组，c 取 5 bit 让各类 op 频度均衡。"""
    ops = []
    for i in range(0, len(vals) - 2, 3):
        x, y, z = vals[i], vals[i + 1], vals[i + 2]
        ops.append((x % 21, y % 4096, (z >> 4) % 1000))
    return ops


def main(path, n_seq=100000, n_assoc=100000, n_unord=100000, n_fwd=60000, n_adapt=60000):
    cats = [
        triples(gen(n_seq * 3, 0x1234567)),
        triples(gen(n_assoc * 3, 0x7654321)),
        triples(gen(n_unord * 3, 0x9ABCDEF)),
        triples(gen(n_fwd * 3, 0x0F1E2D3C)),
        triples(gen(n_adapt * 3, 0x5A5A5A5A)),
    ]
    with open(path, "wb") as f:
        f.write(struct.pack("<7I", 0xC0FFEE00, 5, *[len(c) for c in cats]))
        for cat in cats:
            for c, a, b in cat:
                f.write(struct.pack("<3i", c, a, b))
    print("ops.bin: " + ", ".join("cat%d=%d" % (i, len(c)) for i, c in enumerate(cats)))


if __name__ == "__main__":
    main(sys.argv[1] if len(sys.argv) > 1 else "ops.bin")
