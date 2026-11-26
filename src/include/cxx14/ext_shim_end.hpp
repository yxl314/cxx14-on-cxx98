// ===========================================================================
// cxx14/ext_shim_end.hpp —— 与 <cxx14/ext_shim.hpp> 成对使用：恢复宏状态
//
// ext_shim.hpp 会 push + 临时定义/改写一批宏（nullptr、final、_GLIBCXX_*、
// __glibcxx_assert 等），本头把它们 pop 回 include 之前的定义（未定义则恢复
// 为未定义）。公开头文件在“拥有” shim 时于末尾 include 本头，因此
// #include 我们的库头之后，下游 TU 的宏状态完全不受影响。
//
// 故意没有 include guard：每次拥有者包含都要成对执行一次 push/pop。
// ===========================================================================
#ifdef CXX14_EXT_SHIM_ACTIVE
# undef CXX14_EXT_SHIM_ACTIVE
#if defined(__GNUC__)
# pragma GCC diagnostic push
# pragma GCC diagnostic ignored "-Wvariadic-macros"
# pragma pop_macro("CXX14_HAS_RTTI")
# pragma pop_macro("__GTHREADS")
# pragma pop_macro("__throw_exception_again")
# pragma pop_macro("__catch")
# pragma pop_macro("__try")
# pragma pop_macro("__glibcxx_function_requires")
# pragma pop_macro("__glibcxx_assert")
# pragma pop_macro("_GLIBCXX_DEBUG_PEDASSERT")
# pragma pop_macro("_GLIBCXX_SYNCHRONIZATION_HAPPENS_AFTER")
# pragma pop_macro("_GLIBCXX_SYNCHRONIZATION_HAPPENS_BEFORE")
# pragma pop_macro("_GLIBCXX_THROW_OR_ABORT")
# pragma pop_macro("_GLIBCXX_END_NAMESPACE_VERSION")
# pragma pop_macro("_GLIBCXX_BEGIN_NAMESPACE_VERSION")
# pragma pop_macro("final")
# pragma pop_macro("nullptr")
# pragma GCC diagnostic pop
#endif
#endif // CXX14_EXT_SHIM_ACTIVE
