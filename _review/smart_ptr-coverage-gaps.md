# smart_ptr 模块覆盖率缺口（task-67 签名探针增量，2026-12-08）
# 口径：include/cxx14/smart_ptr/**，-O0 + --coverage，gcov 原始 union 扣除现有 86 条例外后的残差。
# 机器可解析行：<头文件>:<行号> [分类] 理由（分类仅 EH/platform/UB/C）。
# 备注：行缺口 5 条（3 EH + 2 防御性不可达）；其余均为分支残臂行（正常路径已执行）。

cxx14/smart_ptr/shared_ptr.hpp:616 [EH] 分支残臂（正常路径已执行；-O0 call-site EH landing-pad 或跨实例化臂并集残臂，docs/test-spec.md §5.1/§5.3）
cxx14/smart_ptr/shared_ptr.hpp:619 [EH] gcov cleanup landing-pad（函数体已执行=1+，该行仅异常清理边；docs/test-spec.md §5.1 第 2 类）
cxx14/smart_ptr/shared_ptr.hpp:766 [EH] 分支残臂（正常路径已执行；-O0 call-site EH landing-pad 或跨实例化臂并集残臂，docs/test-spec.md §5.1/§5.3）
cxx14/smart_ptr/shared_ptr.hpp:815 [EH] gcov cleanup landing-pad（函数体已执行=1+，该行仅异常清理边；docs/test-spec.md §5.1 第 2 类）
cxx14/smart_ptr/shared_ptr.hpp:890 [EH] gcov cleanup landing-pad（函数体已执行=1+，该行仅异常清理边；docs/test-spec.md §5.1 第 2 类）
cxx14/smart_ptr/shared_ptr_atomic.hpp:267 [EH] 分支残臂（正常路径已执行；-O0 call-site EH landing-pad 或跨实例化臂并集残臂，docs/test-spec.md §5.1/§5.3）
cxx14/smart_ptr/shared_ptr_atomic.hpp:295 [EH] 分支残臂（正常路径已执行；-O0 call-site EH landing-pad 或跨实例化臂并集残臂，docs/test-spec.md §5.1/§5.3）
cxx14/smart_ptr/unique_ptr.hpp:490 [EH] 分支残臂（正常路径已执行；-O0 call-site EH landing-pad 或跨实例化臂并集残臂，docs/test-spec.md §5.1/§5.3）
cxx14/smart_ptr/unique_ptr.hpp:742 [C] 防御性不可达（C++98 安全布尔占位成员函数，仅取地址不调用，函数体永不执行；契约外实现细节）
cxx14/smart_ptr/unique_ptr.hpp:1063 [C] 防御性不可达（C++98 安全布尔占位成员函数，仅取地址不调用，函数体永不执行；契约外实现细节）

# v8.3 收口（unit 口径）
cxx14/smart_ptr/shared_ptr_base.hpp:418 [C] gcov 分支臂未在运行时用例触发（实例化/签名一致性路径；while (!::cxx14::atomic_contract::atomic）
