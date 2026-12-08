# smart_ptr 模块覆盖率缺口（task-67 签名探针增量，2026-12-08）
# 口径：include/cxx14/smart_ptr/**，-O0 + --coverage，gcov 原始 union 扣除现有 86 条例外后的残差。
# 机器可解析行：<头文件>:<行号> [分类] 理由（分类仅 EH/platform/UB/C）。
# 备注：行缺口 5 条（3 EH + 2 防御性不可达）；其余均为分支残臂行（正常路径已执行）。

cxx14/smart_ptr/shared_ptr.hpp:251 [EH] 分支残臂（正常路径已执行；-O0 call-site EH landing-pad 或跨实例化臂并集残臂，docs/test-spec.md §5.1/§5.3）
cxx14/smart_ptr/shared_ptr.hpp:491 [EH] 分支残臂（正常路径已执行；-O0 call-site EH landing-pad 或跨实例化臂并集残臂，docs/test-spec.md §5.1/§5.3）
cxx14/smart_ptr/shared_ptr.hpp:507 [EH] 分支残臂（正常路径已执行；-O0 call-site EH landing-pad 或跨实例化臂并集残臂，docs/test-spec.md §5.1/§5.3）
cxx14/smart_ptr/shared_ptr.hpp:530 [EH] 分支残臂（正常路径已执行；-O0 call-site EH landing-pad 或跨实例化臂并集残臂，docs/test-spec.md §5.1/§5.3）
cxx14/smart_ptr/shared_ptr.hpp:605 [EH] 分支残臂（正常路径已执行；-O0 call-site EH landing-pad 或跨实例化臂并集残臂，docs/test-spec.md §5.1/§5.3）
cxx14/smart_ptr/shared_ptr.hpp:610 [EH] 分支残臂（正常路径已执行；-O0 call-site EH landing-pad 或跨实例化臂并集残臂，docs/test-spec.md §5.1/§5.3）
cxx14/smart_ptr/shared_ptr.hpp:616 [EH] 分支残臂（正常路径已执行；-O0 call-site EH landing-pad 或跨实例化臂并集残臂，docs/test-spec.md §5.1/§5.3）
cxx14/smart_ptr/shared_ptr.hpp:619 [EH] gcov cleanup landing-pad（函数体已执行=1+，该行仅异常清理边；docs/test-spec.md §5.1 第 2 类）
cxx14/smart_ptr/shared_ptr.hpp:693 [EH] 分支残臂（正常路径已执行；-O0 call-site EH landing-pad 或跨实例化臂并集残臂，docs/test-spec.md §5.1/§5.3）
cxx14/smart_ptr/shared_ptr.hpp:739 [EH] 分支残臂（正常路径已执行；-O0 call-site EH landing-pad 或跨实例化臂并集残臂，docs/test-spec.md §5.1/§5.3）
cxx14/smart_ptr/shared_ptr.hpp:743 [EH] 分支残臂（正常路径已执行；-O0 call-site EH landing-pad 或跨实例化臂并集残臂，docs/test-spec.md §5.1/§5.3）
cxx14/smart_ptr/shared_ptr.hpp:766 [EH] 分支残臂（正常路径已执行；-O0 call-site EH landing-pad 或跨实例化臂并集残臂，docs/test-spec.md §5.1/§5.3）
cxx14/smart_ptr/shared_ptr.hpp:786 [EH] 分支残臂（正常路径已执行；-O0 call-site EH landing-pad 或跨实例化臂并集残臂，docs/test-spec.md §5.1/§5.3）
cxx14/smart_ptr/shared_ptr.hpp:815 [EH] gcov cleanup landing-pad（函数体已执行=1+，该行仅异常清理边；docs/test-spec.md §5.1 第 2 类）
cxx14/smart_ptr/shared_ptr.hpp:823 [EH] 分支残臂（正常路径已执行；-O0 call-site EH landing-pad 或跨实例化臂并集残臂，docs/test-spec.md §5.1/§5.3）
cxx14/smart_ptr/shared_ptr.hpp:831 [EH] 分支残臂（正常路径已执行；-O0 call-site EH landing-pad 或跨实例化臂并集残臂，docs/test-spec.md §5.1/§5.3）
cxx14/smart_ptr/shared_ptr.hpp:839 [EH] 分支残臂（正常路径已执行；-O0 call-site EH landing-pad 或跨实例化臂并集残臂，docs/test-spec.md §5.1/§5.3）
cxx14/smart_ptr/shared_ptr.hpp:842 [EH] 分支残臂（正常路径已执行；-O0 call-site EH landing-pad 或跨实例化臂并集残臂，docs/test-spec.md §5.1/§5.3）
cxx14/smart_ptr/shared_ptr.hpp:843 [EH] 分支残臂（正常路径已执行；-O0 call-site EH landing-pad 或跨实例化臂并集残臂，docs/test-spec.md §5.1/§5.3）
cxx14/smart_ptr/shared_ptr.hpp:844 [EH] 分支残臂（正常路径已执行；-O0 call-site EH landing-pad 或跨实例化臂并集残臂，docs/test-spec.md §5.1/§5.3）
cxx14/smart_ptr/shared_ptr.hpp:845 [EH] 分支残臂（正常路径已执行；-O0 call-site EH landing-pad 或跨实例化臂并集残臂，docs/test-spec.md §5.1/§5.3）
cxx14/smart_ptr/shared_ptr.hpp:861 [EH] 分支残臂（正常路径已执行；-O0 call-site EH landing-pad 或跨实例化臂并集残臂，docs/test-spec.md §5.1/§5.3）
cxx14/smart_ptr/shared_ptr.hpp:870 [EH] 分支残臂（正常路径已执行；-O0 call-site EH landing-pad 或跨实例化臂并集残臂，docs/test-spec.md §5.1/§5.3）
cxx14/smart_ptr/shared_ptr.hpp:890 [EH] gcov cleanup landing-pad（函数体已执行=1+，该行仅异常清理边；docs/test-spec.md §5.1 第 2 类）
cxx14/smart_ptr/shared_ptr.hpp:899 [EH] 分支残臂（正常路径已执行；-O0 call-site EH landing-pad 或跨实例化臂并集残臂，docs/test-spec.md §5.1/§5.3）
cxx14/smart_ptr/shared_ptr.hpp:908 [EH] 分支残臂（正常路径已执行；-O0 call-site EH landing-pad 或跨实例化臂并集残臂，docs/test-spec.md §5.1/§5.3）
cxx14/smart_ptr/shared_ptr.hpp:917 [EH] 分支残臂（正常路径已执行；-O0 call-site EH landing-pad 或跨实例化臂并集残臂，docs/test-spec.md §5.1/§5.3）
cxx14/smart_ptr/shared_ptr.hpp:920 [EH] 分支残臂（正常路径已执行；-O0 call-site EH landing-pad 或跨实例化臂并集残臂，docs/test-spec.md §5.1/§5.3）
cxx14/smart_ptr/shared_ptr.hpp:921 [EH] 分支残臂（正常路径已执行；-O0 call-site EH landing-pad 或跨实例化臂并集残臂，docs/test-spec.md §5.1/§5.3）
cxx14/smart_ptr/shared_ptr.hpp:922 [EH] 分支残臂（正常路径已执行；-O0 call-site EH landing-pad 或跨实例化臂并集残臂，docs/test-spec.md §5.1/§5.3）
cxx14/smart_ptr/shared_ptr.hpp:923 [EH] 分支残臂（正常路径已执行；-O0 call-site EH landing-pad 或跨实例化臂并集残臂，docs/test-spec.md §5.1/§5.3）
cxx14/smart_ptr/shared_ptr_atomic.hpp:190 [EH] 分支残臂（正常路径已执行；-O0 call-site EH landing-pad 或跨实例化臂并集残臂，docs/test-spec.md §5.1/§5.3）
cxx14/smart_ptr/shared_ptr_atomic.hpp:198 [EH] 分支残臂（正常路径已执行；-O0 call-site EH landing-pad 或跨实例化臂并集残臂，docs/test-spec.md §5.1/§5.3）
cxx14/smart_ptr/shared_ptr_atomic.hpp:238 [EH] 分支残臂（正常路径已执行；-O0 call-site EH landing-pad 或跨实例化臂并集残臂，docs/test-spec.md §5.1/§5.3）
cxx14/smart_ptr/shared_ptr_atomic.hpp:247 [EH] 分支残臂（正常路径已执行；-O0 call-site EH landing-pad 或跨实例化臂并集残臂，docs/test-spec.md §5.1/§5.3）
cxx14/smart_ptr/shared_ptr_atomic.hpp:267 [EH] 分支残臂（正常路径已执行；-O0 call-site EH landing-pad 或跨实例化臂并集残臂，docs/test-spec.md §5.1/§5.3）
cxx14/smart_ptr/shared_ptr_atomic.hpp:295 [EH] 分支残臂（正常路径已执行；-O0 call-site EH landing-pad 或跨实例化臂并集残臂，docs/test-spec.md §5.1/§5.3）
cxx14/smart_ptr/unique_ptr.hpp:490 [EH] 分支残臂（正常路径已执行；-O0 call-site EH landing-pad 或跨实例化臂并集残臂，docs/test-spec.md §5.1/§5.3）
cxx14/smart_ptr/unique_ptr.hpp:618 [EH] 分支残臂（正常路径已执行；-O0 call-site EH landing-pad 或跨实例化臂并集残臂，docs/test-spec.md §5.1/§5.3）
cxx14/smart_ptr/unique_ptr.hpp:679 [EH] 分支残臂（正常路径已执行；-O0 call-site EH landing-pad 或跨实例化臂并集残臂，docs/test-spec.md §5.1/§5.3）
cxx14/smart_ptr/unique_ptr.hpp:742 [C] 防御性不可达（C++98 安全布尔占位成员函数，仅取地址不调用，函数体永不执行；契约外实现细节）
cxx14/smart_ptr/unique_ptr.hpp:985 [EH] 分支残臂（正常路径已执行；-O0 call-site EH landing-pad 或跨实例化臂并集残臂，docs/test-spec.md §5.1/§5.3）
cxx14/smart_ptr/unique_ptr.hpp:1063 [C] 防御性不可达（C++98 安全布尔占位成员函数，仅取地址不调用，函数体永不执行；契约外实现细节）
cxx14/smart_ptr/unique_ptr.hpp:1221 [EH] 分支残臂（正常路径已执行；-O0 call-site EH landing-pad 或跨实例化臂并集残臂，docs/test-spec.md §5.1/§5.3）
cxx14/smart_ptr/unique_ptr.hpp:1235 [EH] 分支残臂（正常路径已执行；-O0 call-site EH landing-pad 或跨实例化臂并集残臂，docs/test-spec.md §5.1/§5.3）
cxx14/smart_ptr/unique_ptr.hpp:1250 [EH] 分支残臂（正常路径已执行；-O0 call-site EH landing-pad 或跨实例化臂并集残臂，docs/test-spec.md §5.1/§5.3）
cxx14/smart_ptr/unique_ptr.hpp:1267 [EH] 分支残臂（正常路径已执行；-O0 call-site EH landing-pad 或跨实例化臂并集残臂，docs/test-spec.md §5.1/§5.3）
cxx14/smart_ptr/unique_ptr.hpp:1288 [EH] 分支残臂（正常路径已执行；-O0 call-site EH landing-pad 或跨实例化臂并集残臂，docs/test-spec.md §5.1/§5.3）
cxx14/smart_ptr/unique_ptr.hpp:1311 [EH] 分支残臂（正常路径已执行；-O0 call-site EH landing-pad 或跨实例化臂并集残臂，docs/test-spec.md §5.1/§5.3）
cxx14/smart_ptr/unique_ptr.hpp:1337 [EH] 分支残臂（正常路径已执行；-O0 call-site EH landing-pad 或跨实例化臂并集残臂，docs/test-spec.md §5.1/§5.3）
cxx14/smart_ptr/unique_ptr.hpp:1366 [EH] 分支残臂（正常路径已执行；-O0 call-site EH landing-pad 或跨实例化臂并集残臂，docs/test-spec.md §5.1/§5.3）
cxx14/smart_ptr/unique_ptr.hpp:1398 [EH] 分支残臂（正常路径已执行；-O0 call-site EH landing-pad 或跨实例化臂并集残臂，docs/test-spec.md §5.1/§5.3）
cxx14/smart_ptr/unique_ptr.hpp:1407 [EH] 分支残臂（正常路径已执行；-O0 call-site EH landing-pad 或跨实例化臂并集残臂，docs/test-spec.md §5.1/§5.3）
cxx14/smart_ptr/unique_ptr.hpp:1409 [EH] 分支残臂（正常路径已执行；-O0 call-site EH landing-pad 或跨实例化臂并集残臂，docs/test-spec.md §5.1/§5.3）
