# =============================================================================
# example/CMakeLists.txt —— 示例工程聚合层
#
# 顶层 CMakeLists.txt 只在 -DCXX14_BUILD_EXAMPLES=ON（默认 OFF）时
# add_subdirectory(example)；每个示例一个子目录，均可独立配置（见各示例
# README 的「独立构建」章节）。示例消费本仓库的 cxx14 库目标
# （cxx14_smart_ptr），测试统一打标签 cxx14_examples。
#
# 保持 CMake 2.8.12 兼容：本文件只用 add_subdirectory 级别语法。
# =============================================================================
add_subdirectory(taskforge)
