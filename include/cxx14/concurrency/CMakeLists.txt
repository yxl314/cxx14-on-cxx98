# =============================================================================
# cxx14 模块：concurrency —— 并发套件（thread / mutex / condition_variable / future / shared_mutex）
#
# 标准模块化：模块目录自带构建描述，实体见 cmake/cxx14_module.cmake 的
# cxx14_add_header_module()（定义接口目标 cxx14::concurrency，含 include 目录与
# 库本体依赖；CMake < 3.1 时只登记头文件清单后返回，构建口径不变）。
#
# 公开入口：<cxx14/concurrency/concurrency.hpp>（模块聚合头；细头/detail 头由模块内部包含）。
# =============================================================================
cxx14_add_header_module(concurrency)
