#!/usr/bin/env python3
"""探测项 11：模块级公开面烟测（17 个模块聚合头，逐模块独立编译 + 运行）。

契约（见 docs/cxx14兼容说明.md §10）：
  * 公开面 = 伞头 `<cxx14/cxx14.hpp>` + 17 个模块聚合头 `<cxx14/<m>/<m>.hpp>`；
  * 每个模块聚合头必须**单独 include 即可用**（会按 DAG 带入其前置模块，
    但不要求用户包含细头）；
  * 本探测为每个模块构造一个只 include 该模块聚合头的 TU，调用该模块的
    代表性 API 并断言结果；任何模块编译/运行/警告失败即判 FAIL。

复跑：
    python3 tools/probe/probe_modules.py --repo . [--cxx g++]
"""

from __future__ import annotations

import argparse
import os
import shutil
import sys
import tempfile
from pathlib import Path

from common import (ProbeResult, add_common_args, compilers, compile_file,
                    is_msvc, main_guard, parallel_map, repo_paths, run,
                    warning_count)

# 每个模块：只 include 本模块聚合头 + 代表性 API 调用（C++98 语法）。
# 断言失败用 CHECK；main 返回非 0 表示运行失败。
SMOKE = {
"type_traits": r"""
  CHECK((cxx14::is_same<int, int>::value));
  CHECK(!(cxx14::is_same<int, long>::value));
  typedef cxx14::remove_const<const int>::type R;
  CHECK((cxx14::is_same<R, int>::value));
  CHECK(sizeof(cxx14::common_type<int, long>::type) > 0);
  CHECK((cxx14::is_constructible<int, int>::value));
  CHECK(cxx14::alignment_of<double>::value > 0);
  CHECK(sizeof(cxx14::aligned_storage<8>::type) >= 8);
""",
"move": r"""
  MoveProbe mp;
  cxx14::tag<MoveProbe> t(mp);
  CHECK(t.get().v == 1);
  CHECK((cxx14::is_tag<cxx14::tag<MoveProbe> >::value));
  int x = 3;
  int y = cxx14::move(x);    // 平凡类型：move 返回副本
  CHECK(y == 3);
  CHECK((cxx14::is_rvalue<cxx14::rvalue<MoveProbe> >::value));
""",
"variadic": r"""
  typedef cxx14::typelist<int, cxx14::null_type> TL;
  CHECK(cxx14::tuple_size<TL>::value == 1);
  CHECK((cxx14::contains<TL, int>::value));
  typedef CXX14_TYPELIST(int, char) TL2;
  CHECK(cxx14::tuple_size<TL2>::value == 2);
""",
"atomic": r"""
  cxx14::atomic<int> a;
  a.store(1);
  CHECK(a.load() == 1);
  CHECK(a.fetch_add(2) == 1);
  CHECK(a.load() == 3);
  cxx14::atomic_flag f;
  CHECK(!f.test_and_set());
  f.clear();
""",
"error": r"""
  cxx14::error_code e = cxx14::make_error_code(cxx14::errc::invalid_argument);
  CHECK(static_cast<bool>(e));
  CHECK(e.message().size() > 0);
  cxx14::exception_ptr p = cxx14::make_exception_ptr(cxx14::system_error(e));
  CHECK(p != cxx14::exception_ptr());
""",
"functional": r"""
  int x = 1;
  cxx14::less<int> l;
  CHECK(l(1, 2));
  cxx14::reference_wrapper<int> rw(x);
  rw.get() = 5;
  CHECK(x == 5);
  int one = 1, two = 2;
  CHECK(cxx14::bind(AddFn(), one, cxx14::placeholders::_1)(two) == 3);
""",
"iterator": r"""
  int a[3] = {1, 2, 3};
  CHECK(cxx14::begin(a) == a);
  CHECK(cxx14::end(a) == a + 3);
  CHECK(*cxx14::next(a) == 2);
  CHECK(*cxx14::prev(a + 3) == 3);
  cxx14::reverse_iterator<int*> r(a + 3);
  CHECK(*r == 3);
""",
"container": r"""
  cxx14::vector<int> v;
  v.push_back(1);
  v.emplace_back(2);
  CHECK(v.size() == 2);
  cxx14::map<int, int> m;
  m[1] = 2;
  CHECK(m[1] == 2);
  cxx14::unordered_map<int, int> u;
  u[3] = 4;
  CHECK(u[3] == 4);
  cxx14::list<int> lst;
  lst.push_back(1);
  CHECK(!lst.empty());
""",
"smart_ptr": r"""
  cxx14::unique_ptr<int> u(new int(2));
  CHECK(*u == 2);
  cxx14::shared_ptr<int> s = cxx14::make_shared<int>(7);
  CHECK(*s == 7);
  cxx14::weak_ptr<int> w(s);
  CHECK(!w.expired());
  CHECK(w.lock() == s);
""",
"tuple": r"""
  cxx14::tuple<int, const char*> t(1, "x");
  CHECK(cxx14::get<0>(t) == 1);
  CHECK((cxx14::tuple_size<cxx14::tuple<int, const char*> >::value == 2));
  CHECK(cxx14::get<1>(cxx14::make_tuple(2, 3)) == 3);
""",
"utility": r"""
  cxx14::pair<int, int> p(1, 2);
  CHECK(p.first == 1);
  CHECK(p.second == 2);
  CHECK(cxx14::make_pair(3, 4).second == 4);
""",
"bitset": r"""
  cxx14::bitset<8> b;
  b.set(2);
  CHECK(b.test(2));
  CHECK(b.count() == 1);
  CHECK(b.to_ulong() == 4);
  b.reset(2);
  CHECK(!b.test(2));
""",
"typeindex": r"""
  cxx14::type_index ti(typeid(int));
  CHECK(ti == cxx14::type_index(typeid(int)));
  CHECK(ti != cxx14::type_index(typeid(long)));
  CHECK(ti.name() != 0);
""",
"memory": r"""
  cxx14::allocator<int> a;
  int* p = a.allocate(1);
  a.construct(p, 5);
  CHECK(*p == 5);
  a.destroy(p);
  a.deallocate(p, 1);
  CHECK(cxx14::allocator_traits<cxx14::allocator<int> >::max_size(a) >= 1);
""",
"chrono": r"""
  cxx14::chrono::seconds s(2);
  cxx14::chrono::milliseconds ms =
    cxx14::chrono::duration_cast<cxx14::chrono::milliseconds>(s);
  CHECK(ms.count() == 2000);
  CHECK(cxx14::chrono::system_clock::now() >
        cxx14::chrono::system_clock::time_point());
  typedef cxx14::ratio_add<cxx14::ratio<1, 3>, cxx14::ratio<1, 6> >::type R;
  CHECK(R::num == 1);
  CHECK(R::den == 2);
  CHECK((cxx14::ratio_equal<cxx14::ratio<2, 4>, cxx14::ratio<1, 2> >::value));
#if CXX14_CHRONO_HAS_STEADY_CLOCK
  CHECK(cxx14::chrono::steady_clock::now() >
        cxx14::chrono::steady_clock::time_point());
#endif
""",
"concurrency": r"""
  cxx14::thread t(worker);
  CHECK(t.joinable());
  t.join();
  CHECK(!t.joinable());
  cxx14::this_thread::yield();
  cxx14::mutex m;
  {
    cxx14::lock_guard<cxx14::mutex> g(m);
  }
  cxx14::condition_variable cv;
  cxx14::unique_lock<cxx14::mutex> lk(m);
  cv.notify_one();
""",
"algorithm": r"""
  int a[3] = {3, 1, 2};
  cxx14::sort(a, a + 3);
  CHECK(a[0] == 1 && a[1] == 2 && a[2] == 3);
  CHECK(cxx14::find(a, a + 3, 2) == a + 1);
  CHECK(cxx14::all_of(a, a + 3, LessThan(4)));
""",
}

PROLOGUE = {
    "concurrency": "static void worker() { }\n",
}

HEADER = """// 模块级公开面烟测：只 include <cxx14/{m}/{m}.hpp>
#include <cxx14/{m}/{m}.hpp>

#include <cstdio>
#include <typeinfo>

static int failures = 0;
#define CHECK(cond)                                                          \\
  do {                                                                       \\
    if (!(cond)) {                                                           \\
      ++failures;                                                            \\
      std::printf("FAIL %s:%d %s\\n", __FILE__, __LINE__, #cond);            \\
    }                                                                        \\
  } while (0)

struct LessThan
{
  int v;
  explicit LessThan(int x) : v(x) {}
  bool operator()(int x) const { return x < v; }
};

struct AddFn
{
  typedef int result_type;
  int operator()(int a, int b) const { return a + b; }
};

struct MoveProbe
{
  int v;
  MoveProbe() : v(1) {}
  MoveProbe(const MoveProbe&) {}
};


{prologue}
int main()
{
{body}
  if (failures) { std::printf("module {m}: FAIL (%d)\\n", failures); return 1; }
  std::printf("module {m}: PASS\\n");
  return 0;
}
"""


def main() -> int:
    ap = argparse.ArgumentParser(description="模块级公开面烟测（17 个模块聚合头）")
    add_common_args(ap)
    args = ap.parse_args()

    src = Path(args.repo).resolve()
    include, _ = repo_paths(args.repo)
    # --cxx 既接受名字（g++/clang++），也接受绝对路径（ctest 传 CMAKE_CXX_COMPILER）
    if args.cxx:
        cxxs = {}
        for c in args.cxx:
            if os.path.isabs(c) or os.sep in c:
                cxxs[os.path.basename(c)] = c
            else:
                cxxs.update(compilers(only=[c]))
    else:
        cxxs = compilers()
    if not cxxs:
        print("没有可用编译器")
        return 2
    cname, cxx = sorted(cxxs.items())[0]
    outdir = tempfile.mkdtemp(prefix="cxx14mod-")
    result = ProbeResult("探测项 11：模块级公开面烟测（%s）" % cname)
    try:
        jobs = []
        for m, body in SMOKE.items():
            src_path = os.path.join(outdir, m + ".cpp")
            with open(src_path, "w", encoding="utf-8") as f:
                f.write(HEADER.replace("{m}", m)
                        .replace("{prologue}", PROLOGUE.get(m, ""))
                        .replace("{body}", body))
            jobs.append((m, src_path))

        def job(item):
            m, src_path = item
            # 跨编译器命令形态（GCC: -std=c++98 -Wall -Wextra -pedantic；
            # MSVC: /std:c++14 /W4 /utf-8 + /Fe）：收口在 common.compile_file。
            exe = os.path.join(outdir, m + (".exe" if os.name == "nt" else ""))
            opt = ["/O2"] if is_msvc(cxx) else ["-O2"]
            rc, out = compile_file(cxx, src_path, exe, include,
                                   extra_flags=opt, timeout=300)
            if rc != 0:
                return m, False, "编译失败：\n" + out[:1200], 0
            warns = warning_count(out)
            rc2, out2 = run([exe], timeout=120)
            return m, (rc2 == 0 and warns == 0), out2[:800], warns

        rows = parallel_map(job, jobs, args.jobs)
        for m, ok, detail, warns in sorted(rows):
            note = "" if ok else (detail or "运行失败")
            if warns:
                note = (note + " | " if note else "") + "警告 %d 行" % warns
            result.add("模块烟测", m, ok, note)
    finally:
        shutil.rmtree(outdir, ignore_errors=True)
    result.print()
    return result.exit_code()


if __name__ == "__main__":
    main_guard(main)
