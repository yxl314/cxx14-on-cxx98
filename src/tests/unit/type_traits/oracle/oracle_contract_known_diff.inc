/* B 类已知方言差异（双向写死 std/cxx98 期望）。 */
  TT_ORACLE_KNOWN_DIFF_ENTRY(add_rvalue_reference_int_is_lref, (TT_ORACLE_NS::is_same<TT_ORACLE_NS::add_rvalue_reference<int>::type, int &>::value), 0, 1, "C++98 无右值引用；本库 add_rvalue_reference 与 add_lvalue_reference 同值（文档化语言边界，cxx14兼容说明.md §5）")
  TT_ORACLE_KNOWN_DIFF_ENTRY(is_copy_assignable_const_member, (TT_ORACLE_NS::is_copy_assignable<tt_oracle_types::const_member>::value), 0, 1, "C++14 隐式赋值被 deleted（const 成员）vs C++98 语言模式合法拷贝赋值；BUG-TT-003 文档化语言范围差异")
  TT_ORACLE_KNOWN_DIFF_ENTRY(is_copy_assignable_ref_member, (TT_ORACLE_NS::is_copy_assignable<tt_oracle_types::ref_member>::value), 0, 1, "C++14 隐式赋值被 deleted（引用成员）vs C++98 语言模式合法；BUG-TT-003 文档化语言范围差异")
  TT_ORACLE_KNOWN_DIFF_ENTRY(is_assignable_const_member_ref, (TT_ORACLE_NS::is_assignable<tt_oracle_types::const_member &, tt_oracle_types::const_member>::value), 0, 1, "同上：is_assignable 的 C++14 deleted 语义在 C++98 语言范围不可检测（BUG-TT-003）")
