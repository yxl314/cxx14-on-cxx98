# atomic 覆盖率缺口（结构性不可达锚点，task-64 实测当前源码行号）
# 口径：_cov（Debug + CXX14_ENABLE_COVERAGE=ON），模块 chrono/atomic/smart_ptr 测试全跑后
# 说明：以下均为 gcov「签名行 / 内联克隆分支臂」伪影，函数体相邻行已真实执行（计数见理由）；
#       旧 docs/test-contract/atomic.coverage-exceptions 行号已漂移，lead 按本清单迁移锚点。

cxx14/atomic/atomic.hpp:1445 [C] atomic_flag::test_and_set 签名行 gcov 伪影（行计数 0；紧邻函数体行 1447 实测 151260 次，语义由 atomic_flag 用例断言；基线例外条目 1446 的行号因头部演进 -1）
cxx14/atomic/atomic.hpp:1452 [C] atomic_flag::clear 签名行 gcov 伪影（行计数 0；函数体行 1454 实测 15980 次；基线条目 1453 -1）
cxx14/atomic/atomic.hpp:1587 [C] 整型基类 store 签名行 gcov 伪影（行计数 0；体行 1590 实测 79950 次；基线 1589 -2）
cxx14/atomic/atomic.hpp:1595 [C] 整型基类 load 签名行 gcov 伪影（行计数 0；体行 1598 实测 81182 次；基线 1597 -2）
cxx14/atomic/atomic.hpp:1603 [C] 整型基类 exchange 签名行 gcov 伪影（行计数 0；体行 1605 实测 79915 次；基线 1605 -2）
cxx14/atomic/atomic.hpp:1611 [C] 整型基类 compare_exchange_weak 签名行 gcov 伪影（行计数 0；体行 1614 实测 84178 次；基线 1613 -2）
cxx14/atomic/atomic.hpp:1621 [C] 整型基类 compare_exchange_strong 签名行 gcov 伪影（行计数 0；体行 1624 实测 38 次；基线 1623 -2）
cxx14/atomic/atomic.hpp:1631 [C] 整型基类 fetch_add 签名行 gcov 伪影（行计数 0；体行 1632 实测 110193 次；基线 1633 -2）
cxx14/atomic/atomic.hpp:1636 [C] 整型基类 fetch_sub 签名行 gcov 伪影（行计数 0；体行 1637 实测 15 次；基线 1638 -2）
cxx14/atomic/atomic.hpp:1641 [C] 整型基类 fetch_and 签名行 gcov 伪影（行计数 0；体行 1642 实测 9 次；基线 1643 -2）
cxx14/atomic/atomic.hpp:1646 [C] 整型基类 fetch_or 签名行 gcov 伪影（行计数 0；体行 1647 实测 9 次；基线 1648 -2）
cxx14/atomic/atomic.hpp:1651 [C] 整型基类 fetch_xor 签名行 gcov 伪影（行计数 0；体行 1652 实测 9 次；基线 1653 -2）
cxx14/atomic/atomic.hpp:1769 [C] 指针基类 load 签名行 gcov 伪影（行计数 0；体行 1771 实测 79 次；基线 1766 +3）
cxx14/atomic/atomic.hpp:1784 [C] 指针基类 compare_exchange_strong 签名行 gcov 伪影（行计数 0；体行 1786 实测 14 次；基线 1781 +3）
cxx14/atomic/atomic.hpp:1791 [C] 指针基类 fetch_add 签名行 gcov 伪影（行计数 0；体行 1792 实测 313128 次；基线 1788 +3）
cxx14/atomic/atomic.hpp:1796 [C] 指针基类 fetch_sub 签名行 gcov 伪影（行计数 0；体行 1797 实测 313396 次；基线 1793 +3）

# v8.3 收口补充：契约探针实例化分支臂锚点
cxx14/atomic/atomic.hpp:2480 [C] v8.3 契约探针实例化出的决策点臂/分支未在运行时用例中触发（编译期签名一致性校验，见 docs/test-spec.md §5.1.2）

cxx14/atomic/atomic.hpp:682 [C] SYNC 后端 store 的 CAS 重试臂：gcc __atomic builtins 可用时该后端不执行（契约探针仅实例化）；TSan/竞争用例覆盖原子语义

cxx14/atomic/atomic.hpp:692 [C] SYNC 后端 exchange 的 CAS 重试臂：gcc __atomic builtins 可用时该后端不执行（契约探针仅实例化）；TSan/竞争用例覆盖原子语义

cxx14/atomic/atomic.hpp:1258 [C] SYNC/LOCK 指针原子后端 fetch_add 重试循环：gcc __atomic builtins 可用时该后端不执行（契约探针仅实例化）

cxx14/atomic/atomic.hpp:1269 [C] SYNC/LOCK 指针原子后端 fetch_add 重试循环：gcc __atomic builtins 可用时该后端不执行（契约探针仅实例化）

cxx14/atomic/atomic.hpp:1280 [C] SYNC/LOCK 指针原子后端 fetch_add 重试循环：gcc __atomic builtins 可用时该后端不执行（契约探针仅实例化）

cxx14/atomic/atomic.hpp:1288 [C] SYNC/LOCK 指针原子后端 fetch_add 重试循环：gcc __atomic builtins 可用时该后端不执行（契约探针仅实例化）

cxx14/atomic/atomic.hpp:1291 [C] SYNC/LOCK 指针原子后端 fetch_add 重试循环：gcc __atomic builtins 可用时该后端不执行（契约探针仅实例化）
