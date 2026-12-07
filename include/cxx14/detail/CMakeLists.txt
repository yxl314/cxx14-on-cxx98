# =============================================================================
# cxx14 内部实现层：detail/ —— 不承诺兼容（不进公开面）
#
# 标准模块化：内部层与公开模块目录同构，同样自带 CMakeLists.txt；但 INTERNAL
# 模式下不产生导出目标、不单独安装（随 include/cxx14 整树随包分发）。
# 平台层（detail/platform/）按 os / abi / arch / compiler / select / support 分层。
# =============================================================================
cxx14_add_header_module(detail INTERNAL)
