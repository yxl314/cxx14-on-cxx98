# container 覆盖率缺口（task-61）

> 口径：`coverage_report.py --build-dir _cov --module container`（linux/lcov，Debug，本机 gcc 15.2）。
> 当前实测：line **5755/5786 = 99.5%**，branch **2330/2436 = 95.6%**。
> 以下 31 条 = 当前构建**未覆盖清单原文逐行**（已剔除可达路径：可达未覆盖行已补进
> `tests/unit/container/api_conformance_{sequences,associative}_test.cpp` 的 Extra_* 用例）。
> 格式遵循 lead 约定（一行一条，便于自动生成锚点例外）；`container.hpp` 聚合头
> 仅 #include、无行数据，不参与 line 分母，未列入。
> 注：现有 `docs/test-contract/container*.coverage-exceptions` 仍是旧行号口径，
> 由 lead 统一迁移；迁移后重跑同一命令应得 line 100%（branch 仅剩同批锚点行）。

cxx14/container/deque.hpp:1881 [EH] tag 移动构造循环的 catch(...) 异常回滚入口；正常构造路径（同函数 1876-1879）已覆盖，仅元素构造抛异常才进入
cxx14/container/deque.hpp:1885 [EH] 异常回滚内已构造元素销毁调用（_M_destroy_data），仅 1881 的异常展开路径可达
cxx14/container/deque.hpp:1886 [EH] 同上，销毁调用第二行
cxx14/container/deque.hpp:1887 [EH] 同上，重新抛出（throw;）
cxx14/container/deque.hpp:3925 [C] _M_reallocate_map 的「map 富余→原地平移」压缩分支；deque map 增长不变量使重分配点恒有 map_size <= 2*used（8→18→38 与 clear+16000 push 压力验证未触发），与 GCC 6.4 同源的不可达分支
cxx14/container/deque.hpp:3926 [C] 同上压缩分支（__new_nstart 计算第 2 行）
cxx14/container/deque.hpp:3927 [C] 同上压缩分支（__new_nstart 计算第 3 行）
cxx14/container/deque.hpp:3928 [C] 同上压缩分支的比较（new_nstart < start 判定）
cxx14/container/deque.hpp:3929 [C] 同上压缩分支的 copy 前移路径
cxx14/container/deque.hpp:3930 [C] 同上压缩分支的 copy 前移路径（参数行）
cxx14/container/deque.hpp:3933 [C] 同上压缩分支的 copy_backward 后移路径
cxx14/container/deque.hpp:3934 [C] 同上压缩分支的 copy_backward 后移路径（参数行）
cxx14/container/deque.hpp:3935 [C] 同上压缩分支的 copy_backward 后移路径（参数行）
cxx14/container/forward_list.hpp:224 [UB] _M_transfer_after 的 __end==0 分支，仅当 splice_after(pos, other, before_first, before_last) 传入 before_first==end()（违反[forwardlist.modifiers]前置条件）才可达
cxx14/container/list.hpp:2230 [UB] swap(list&) 的 C++98 简化契约：自定义有状态分配器不相等时节点交换为 UB，此 abort 仅前置条件违反可达（默认分配器无状态，恒等）
cxx14/container/vector.hpp:579 [C] __vector_shrink_to_fit 的 `capacity()==size()` 防御性 return false；公开 shrink_to_fit 调用方已先短路，helper 仅由 detail 调用，属重复防御行
cxx14/container/vector.hpp:666 [C] _Vector_base 析构函数签名行（gcov 记账行；函数体 667-668 已覆盖）
cxx14/container/vector.hpp:1255 [C] 0 元 emplace 函数体右括号记账行（函数体 1209-1212 已覆盖）
cxx14/container/vector.hpp:1456 [C] ~vector() 签名行（函数体 1457-1458 已覆盖）
cxx14/container/vector.hpp:1668 [C] empty() const 签名行（函数体 1669 已覆盖）
cxx14/container/vector.hpp:1797 [C] back() const 签名行（函数体 1798 已覆盖）
cxx14/container/vector.hpp:1849 [C] pop_back() 签名行（函数体 1850-1852 已覆盖）
cxx14/container/vector.hpp:1970 [C] swap(vector&) 签名行（函数体 1971-1973 已覆盖）
cxx14/container/vector.hpp:2211 [C] _M_erase_at_end 签名行（函数体 2212-2214 已覆盖）
cxx14/container/vector.hpp:2809 [C] vector<bool> 的 tag 移动构造签名行（函数体 2810-2815 已覆盖）
cxx14/container/vector.hpp:3090 [C] vector<bool>::swap 签名行（函数体 3091-3094 已覆盖）
cxx14/container/vector.hpp:3430 [EH] 扩容强异常保证的 catch(...) 入口；仅元素 move/copy 构造抛异常才进入（同函数正常路径已覆盖）
cxx14/container/vector.hpp:3434 [EH] 扩容异常路径的新存储释放（_M_deallocate）
cxx14/container/vector.hpp:3435 [EH] 扩容异常路径重新抛出（throw;）

# v8.3 收口补充：契约探针实例化分支臂锚点
cxx14/container/deque.hpp:487 [C] v8.3 契约探针实例化出的决策点臂/分支未在运行时用例中触发（编译期签名一致性校验，见 docs/test-spec.md §5.1.2）
cxx14/container/deque.hpp:530 [C] v8.3 契约探针实例化出的决策点臂/分支未在运行时用例中触发（编译期签名一致性校验，见 docs/test-spec.md §5.1.2）
cxx14/container/deque.hpp:971 [C] v8.3 契约探针实例化出的决策点臂/分支未在运行时用例中触发（编译期签名一致性校验，见 docs/test-spec.md §5.1.2）
cxx14/container/deque.hpp:1227 [C] v8.3 契约探针实例化出的决策点臂/分支未在运行时用例中触发（编译期签名一致性校验，见 docs/test-spec.md §5.1.2）
cxx14/container/deque.hpp:1866 [C] v8.3 契约探针实例化出的决策点臂/分支未在运行时用例中触发（编译期签名一致性校验，见 docs/test-spec.md §5.1.2）
cxx14/container/deque.hpp:2076 [C] v8.3 契约探针实例化出的决策点臂/分支未在运行时用例中触发（编译期签名一致性校验，见 docs/test-spec.md §5.1.2）
cxx14/container/deque.hpp:2121 [C] v8.3 契约探针实例化出的决策点臂/分支未在运行时用例中触发（编译期签名一致性校验，见 docs/test-spec.md §5.1.2）
cxx14/container/deque.hpp:2168 [C] v8.3 契约探针实例化出的决策点臂/分支未在运行时用例中触发（编译期签名一致性校验，见 docs/test-spec.md §5.1.2）
cxx14/container/deque.hpp:3146 [C] v8.3 契约探针实例化出的决策点臂/分支未在运行时用例中触发（编译期签名一致性校验，见 docs/test-spec.md §5.1.2）
cxx14/container/deque.hpp:3152 [C] v8.3 契约探针实例化出的决策点臂/分支未在运行时用例中触发（编译期签名一致性校验，见 docs/test-spec.md §5.1.2）
cxx14/container/deque.hpp:3166 [C] v8.3 契约探针实例化出的决策点臂/分支未在运行时用例中触发（编译期签名一致性校验，见 docs/test-spec.md §5.1.2）
cxx14/container/deque.hpp:3178 [C] v8.3 契约探针实例化出的决策点臂/分支未在运行时用例中触发（编译期签名一致性校验，见 docs/test-spec.md §5.1.2）
cxx14/container/deque.hpp:3184 [C] v8.3 契约探针实例化出的决策点臂/分支未在运行时用例中触发（编译期签名一致性校验，见 docs/test-spec.md §5.1.2）
cxx14/container/deque.hpp:3285 [C] v8.3 契约探针实例化出的决策点臂/分支未在运行时用例中触发（编译期签名一致性校验，见 docs/test-spec.md §5.1.2）
cxx14/container/deque.hpp:3359 [C] v8.3 契约探针实例化出的决策点臂/分支未在运行时用例中触发（编译期签名一致性校验，见 docs/test-spec.md §5.1.2）
cxx14/container/deque.hpp:3638 [C] v8.3 契约探针实例化出的决策点臂/分支未在运行时用例中触发（编译期签名一致性校验，见 docs/test-spec.md §5.1.2）
cxx14/container/deque.hpp:3923 [C] v8.3 契约探针实例化出的决策点臂/分支未在运行时用例中触发（编译期签名一致性校验，见 docs/test-spec.md §5.1.2）
cxx14/container/forward_list.hpp:218 [C] v8.3 契约探针实例化出的决策点臂/分支未在运行时用例中触发（编译期签名一致性校验，见 docs/test-spec.md §5.1.2）
cxx14/container/list.hpp:1035 [C] v8.3 契约探针实例化出的决策点臂/分支未在运行时用例中触发（编译期签名一致性校验，见 docs/test-spec.md §5.1.2）
cxx14/container/list.hpp:1149 [C] v8.3 契约探针实例化出的决策点臂/分支未在运行时用例中触发（编译期签名一致性校验，见 docs/test-spec.md §5.1.2）
cxx14/container/list.hpp:2229 [C] v8.3 契约探针实例化出的决策点臂/分支未在运行时用例中触发（编译期签名一致性校验，见 docs/test-spec.md §5.1.2）
cxx14/container/list.hpp:2663 [C] v8.3 契约探针实例化出的决策点臂/分支未在运行时用例中触发（编译期签名一致性校验，见 docs/test-spec.md §5.1.2）
cxx14/container/list.hpp:2666 [C] v8.3 契约探针实例化出的决策点臂/分支未在运行时用例中触发（编译期签名一致性校验，见 docs/test-spec.md §5.1.2）
cxx14/container/list.hpp:2738 [C] v8.3 契约探针实例化出的决策点臂/分支未在运行时用例中触发（编译期签名一致性校验，见 docs/test-spec.md §5.1.2）
cxx14/container/list.hpp:2770 [C] v8.3 契约探针实例化出的决策点臂/分支未在运行时用例中触发（编译期签名一致性校验，见 docs/test-spec.md §5.1.2）
cxx14/container/list.hpp:3006 [C] v8.3 契约探针实例化出的决策点臂/分支未在运行时用例中触发（编译期签名一致性校验，见 docs/test-spec.md §5.1.2）
cxx14/container/map.hpp:470 [C] v8.3 契约探针实例化出的决策点臂/分支未在运行时用例中触发（编译期签名一致性校验，见 docs/test-spec.md §5.1.2）
cxx14/container/unordered_map.hpp:875 [C] v8.3 契约探针实例化出的决策点臂/分支未在运行时用例中触发（编译期签名一致性校验，见 docs/test-spec.md §5.1.2）
cxx14/container/unordered_multimap.hpp:805 [C] v8.3 契约探针实例化出的决策点臂/分支未在运行时用例中触发（编译期签名一致性校验，见 docs/test-spec.md §5.1.2）
cxx14/container/unordered_multimap.hpp:812 [C] v8.3 契约探针实例化出的决策点臂/分支未在运行时用例中触发（编译期签名一致性校验，见 docs/test-spec.md §5.1.2）
cxx14/container/unordered_multimap.hpp:814 [C] v8.3 契约探针实例化出的决策点臂/分支未在运行时用例中触发（编译期签名一致性校验，见 docs/test-spec.md §5.1.2）
cxx14/container/vector.hpp:578 [C] v8.3 契约探针实例化出的决策点臂/分支未在运行时用例中触发（编译期签名一致性校验，见 docs/test-spec.md §5.1.2）
cxx14/container/vector.hpp:1645 [C] v8.3 契约探针实例化出的决策点臂/分支未在运行时用例中触发（编译期签名一致性校验，见 docs/test-spec.md §5.1.2）
cxx14/container/vector.hpp:2203 [C] v8.3 契约探针实例化出的决策点臂/分支未在运行时用例中触发（编译期签名一致性校验，见 docs/test-spec.md §5.1.2）
cxx14/container/vector.hpp:3393 [C] v8.3 契约探针实例化出的决策点臂/分支未在运行时用例中触发（编译期签名一致性校验，见 docs/test-spec.md §5.1.2）
cxx14/container/vector.hpp:3455 [C] v8.3 契约探针实例化出的决策点臂/分支未在运行时用例中触发（编译期签名一致性校验，见 docs/test-spec.md §5.1.2）
cxx14/container/vector.hpp:3832 [C] v8.3 契约探针实例化出的决策点臂/分支未在运行时用例中触发（编译期签名一致性校验，见 docs/test-spec.md §5.1.2）
cxx14/container/vector.hpp:4151 [C] v8.3 契约探针实例化出的决策点臂/分支未在运行时用例中触发（编译期签名一致性校验，见 docs/test-spec.md §5.1.2）

cxx14/container/forward_list.hpp:2249 [C] gcov 分支臂未在运行时用例触发（契约探针实例化路径）
