# chrono 覆盖率缺口（task-64）：无结构性不可达行/分支。
# 实测 _cov（Debug + CXX14_ENABLE_COVERAGE=ON，模块 chrono 测试 14/14 PASS）：
# line 146/146 = 100%，branch 24/24 = 100%（已剔除 docs/test-contract/chrono.coverage-exceptions 3 条例外）。

# v8.3 收口（unit 口径）
cxx14/chrono/chrono.hpp:955 [C] gcov 签名行/内联克隆伪影（体行已执行；to_time_t(const time_point& __t) noexcep）
cxx14/chrono/chrono.hpp:962 [C] gcov 签名行/内联克隆伪影（体行已执行；from_time_t(::std::time_t __t) noexcept）
cxx14/chrono/chrono.hpp:1046 [C] gcov 签名行/内联克隆伪影（体行已执行；steady_clock::now() noexcept）
