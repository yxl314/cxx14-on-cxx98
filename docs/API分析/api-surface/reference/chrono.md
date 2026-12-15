# reference 公开面：chrono

> 自动生成，勿手工编辑；完整字段见同目录 CSV/JSONL。

| kind | qualname | signature | template/constraints | 多态 | include | source |
|---|---|---|---|---|---|---|
| class_partial_specialization | std::common_type |  | template<typename _Rep1, typename _Period1, typename _Rep2, typename _Period2> |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:94 |
| class_partial_specialization | std::common_type |  | template<typename _Clock, typename _Duration1, typename _Duration2> |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:114 |
| class_template | std::chrono::duration |  | template<typename _Rep, typename _Period> |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:241 |
| class_template | std::chrono::duration_values |  | template<typename _Rep> |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:214 |
| class_template | std::chrono::time_point |  | template<typename _Clock, typename _Dur> |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:546 |
| class_template | std::chrono::treat_as_floating_point |  | template<typename _Rep> |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:208 |
| class_template | std::ratio |  | template<intmax_t _Num, intmax_t _Den = 1> |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/ratio:263 |
| class_template | std::ratio_equal |  | template<typename _R1, typename _R2> |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/ratio:340 |
| class_template | std::ratio_greater |  | template<typename _R1, typename _R2> |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/ratio:394 |
| class_template | std::ratio_greater_equal |  | template<typename _R1, typename _R2> |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/ratio:400 |
| class_template | std::ratio_less |  | template<typename _R1, typename _R2> |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/ratio:382 |
| class_template | std::ratio_less_equal |  | template<typename _R1, typename _R2> |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/ratio:388 |
| class_template | std::ratio_not_equal |  | template<typename _R1, typename _R2> |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/ratio:346 |
| constructor | std::chrono::duration::duration<_Rep, _Period> | duration() |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:252 |
| constructor | std::chrono::duration::duration<_Rep, _Period> | duration(const duration&) |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:257 |
| constructor | std::chrono::time_point::time_point<_Clock, _Dur> | time_point() |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:553 |
| constructor | std::chrono::time_point::time_point<_Clock, _Dur> | time_point(const duration& __dur) |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:556 |
| destructor | std::chrono::duration::~duration<_Rep, _Period> | ~duration() |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:273 |
| function | std::literals::chrono_literals::operator""h | chrono::duration<long double, ratio<3600, 1>> (long double) |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:815 |
| function | std::literals::chrono_literals::operator""min | chrono::duration<long double, ratio<60, 1>> (long double) |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:824 |
| function | std::literals::chrono_literals::operator""ms | chrono::duration<long double, milli> (long double) |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:842 |
| function | std::literals::chrono_literals::operator""ns | chrono::duration<long double, nano> (long double) |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:860 |
| function | std::literals::chrono_literals::operator""s | chrono::duration<long double> (long double) |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:833 |
| function | std::literals::chrono_literals::operator""us | chrono::duration<long double, micro> (long double) |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:851 |
| function_template | std::chrono::duration::duration<_Rep, _Period> | void (const _Rep2 &) | template<typename _Rep2, typename = typename enable_if<is_convertible<_Rep2, rep>::value && (treat_as_floating_point<rep>::value \|\| !treat_as_floating_point<_Rep2>::value)>::typ… |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:263 |
| function_template | std::chrono::duration::duration<_Rep, _Period> | void (const duration<_Rep2, _Period2> &) | template<typename _Rep2, typename _Period2, typename = typename enable_if<treat_as_floating_point<rep>::value \|\| (ratio_divide<_Period2, period>::den == 1 && !treat_as_floating_… |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:270 |
| function_template | std::chrono::duration::operator%= | typename enable_if<!treat_as_floating_point<_Rep2>::value, duration<_Rep, _Period> &>::type (const duration<_Rep, _Period> &) | template<typename _Rep2 = rep>; enable_if<!treat_as_floating_point<_Rep2>::value, duration&> |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:353 |
| function_template | std::chrono::duration::operator%= | typename enable_if<!treat_as_floating_point<_Rep2>::value, duration<_Rep, _Period> &>::type (const rep &) | template<typename _Rep2 = rep>; enable_if<!treat_as_floating_point<_Rep2>::value, duration&> |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:344 |
| function_template | std::chrono::duration_cast | typename enable_if<__is_duration<_ToDur>::value, _ToDur>::type (const duration<_Rep, _Period> &) | template<typename _ToDur, typename _Rep, typename _Period>; enable_if<__is_duration<_ToDur>::value, _ToDur> |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:194 |
| function_template | std::chrono::operator!= | bool (const duration<_Rep1, _Period1> &, const duration<_Rep2, _Period2> &) | template<typename _Rep1, typename _Period1, typename _Rep2, typename _Period2> |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:501 |
| function_template | std::chrono::operator!= | bool (const time_point<_Clock, _Dur1> &, const time_point<_Clock, _Dur2> &) | template<typename _Clock, typename _Dur1, typename _Dur2> |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:663 |
| function_template | std::chrono::operator% | duration<typename __common_rep_type<_Rep1, typename enable_if<!__is_duration<_Rep2>::value, _Rep2>::type>::type, _Period> (const duration<_Rep1, _Period> &, const _Rep2 &) | template<typename _Rep1, typename _Period, typename _Rep2>; enable_if<!__is_duration<_Rep2>::value, _Rep2> |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:453 |
| function_template | std::chrono::operator% | typename common_type<duration<_Rep1, _Period1>, duration<_Rep2, _Period2>>::type (const duration<_Rep1, _Period1> &, const duration<_Rep2, _Period2> &) | template<typename _Rep1, typename _Period1, typename _Rep2, typename _Period2> |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:464 |
| function_template | std::chrono::operator* | duration<typename __common_rep_type<_Rep1, _Rep2>::type, _Period> (const duration<_Rep1, _Period> &, const _Rep2 &) | template<typename _Rep1, typename _Period, typename _Rep2> |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:414 |
| function_template | std::chrono::operator* | duration<typename __common_rep_type<_Rep2, _Rep1>::type, _Period> (const _Rep1 &, const duration<_Rep2, _Period> &) | template<typename _Rep1, typename _Rep2, typename _Period> |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:424 |
| function_template | std::chrono::operator+ | time_point<_Clock, typename common_type<_Dur1, duration<_Rep2, _Period2>>::type> (const time_point<_Clock, _Dur1> &, const duration<_Rep2, _Period2> &) | template<typename _Clock, typename _Dur1, typename _Rep2, typename _Period2> |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:614 |
| function_template | std::chrono::operator+ | time_point<_Clock, typename common_type<duration<_Rep1, _Period1>, _Dur2>::type> (const duration<_Rep1, _Period1> &, const time_point<_Clock, _Dur2> &) | template<typename _Rep1, typename _Period1, typename _Clock, typename _Dur2> |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:627 |
| function_template | std::chrono::operator+ | typename common_type<duration<_Rep1, _Period1>, duration<_Rep2, _Period2>>::type (const duration<_Rep1, _Period1> &, const duration<_Rep2, _Period2> &) | template<typename _Rep1, typename _Period1, typename _Rep2, typename _Period2> |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:380 |
| function_template | std::chrono::operator- | time_point<_Clock, typename common_type<_Dur1, duration<_Rep2, _Period2>>::type> (const time_point<_Clock, _Dur1> &, const duration<_Rep2, _Period2> &) | template<typename _Clock, typename _Dur1, typename _Rep2, typename _Period2> |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:640 |
| function_template | std::chrono::operator- | typename common_type<_Dur1, _Dur2>::type (const time_point<_Clock, _Dur1> &, const time_point<_Clock, _Dur2> &) | template<typename _Clock, typename _Dur1, typename _Dur2> |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:651 |
| function_template | std::chrono::operator- | typename common_type<duration<_Rep1, _Period1>, duration<_Rep2, _Period2>>::type (const duration<_Rep1, _Period1> &, const duration<_Rep2, _Period2> &) | template<typename _Rep1, typename _Period1, typename _Rep2, typename _Period2> |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:393 |
| function_template | std::chrono::operator/ | duration<typename __common_rep_type<_Rep1, typename enable_if<!__is_duration<_Rep2>::value, _Rep2>::type>::type, _Period> (const duration<_Rep1, _Period> &, const _Rep2 &) | template<typename _Rep1, typename _Period, typename _Rep2>; enable_if<!__is_duration<_Rep2>::value, _Rep2> |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:430 |
| function_template | std::chrono::operator/ | typename common_type<_Rep1, _Rep2>::type (const duration<_Rep1, _Period1> &, const duration<_Rep2, _Period2> &) | template<typename _Rep1, typename _Period1, typename _Rep2, typename _Period2> |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:440 |
| function_template | std::chrono::operator< | bool (const duration<_Rep1, _Period1> &, const duration<_Rep2, _Period2> &) | template<typename _Rep1, typename _Period1, typename _Rep2, typename _Period2> |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:489 |
| function_template | std::chrono::operator< | bool (const time_point<_Clock, _Dur1> &, const time_point<_Clock, _Dur2> &) | template<typename _Clock, typename _Dur1, typename _Dur2> |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:669 |
| function_template | std::chrono::operator<= | bool (const duration<_Rep1, _Period1> &, const duration<_Rep2, _Period2> &) | template<typename _Rep1, typename _Period1, typename _Rep2, typename _Period2> |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:508 |
| function_template | std::chrono::operator<= | bool (const time_point<_Clock, _Dur1> &, const time_point<_Clock, _Dur2> &) | template<typename _Clock, typename _Dur1, typename _Dur2> |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:675 |
| function_template | std::chrono::operator== | bool (const duration<_Rep1, _Period1> &, const duration<_Rep2, _Period2> &) | template<typename _Rep1, typename _Period1, typename _Rep2, typename _Period2> |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:477 |
| function_template | std::chrono::operator== | bool (const time_point<_Clock, _Dur1> &, const time_point<_Clock, _Dur2> &) | template<typename _Clock, typename _Dur1, typename _Dur2> |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:657 |
| function_template | std::chrono::operator> | bool (const duration<_Rep1, _Period1> &, const duration<_Rep2, _Period2> &) | template<typename _Rep1, typename _Period1, typename _Rep2, typename _Period2> |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:515 |
| function_template | std::chrono::operator> | bool (const time_point<_Clock, _Dur1> &, const time_point<_Clock, _Dur2> &) | template<typename _Clock, typename _Dur1, typename _Dur2> |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:681 |
| function_template | std::chrono::operator>= | bool (const duration<_Rep1, _Period1> &, const duration<_Rep2, _Period2> &) | template<typename _Rep1, typename _Period1, typename _Rep2, typename _Period2> |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:522 |
| function_template | std::chrono::operator>= | bool (const time_point<_Clock, _Dur1> &, const time_point<_Clock, _Dur2> &) | template<typename _Clock, typename _Dur1, typename _Dur2> |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:687 |
| function_template | std::chrono::time_point::time_point<_Clock, _Dur> | void (const time_point<clock, _Dur2> &) | template<typename _Dur2, typename = _Require<is_convertible<_Dur2, _Dur>>> |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:563 |
| function_template | std::chrono::time_point_cast | typename enable_if<__is_duration<_ToDur>::value, time_point<_Clock, _ToDur>>::type (const time_point<_Clock, _Dur> &) | template<typename _ToDur, typename _Clock, typename _Dur>; enable_if<__is_duration<_ToDur>::value, time_point<_Clock, _ToDur>> |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:604 |
| function_template | std::literals::chrono_literals::operator""h | chrono::hours () | template<char... _Digits> |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:820 |
| function_template | std::literals::chrono_literals::operator""min | chrono::minutes () | template<char... _Digits> |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:829 |
| function_template | std::literals::chrono_literals::operator""ms | chrono::milliseconds () | template<char... _Digits> |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:847 |
| function_template | std::literals::chrono_literals::operator""ns | chrono::nanoseconds () | template<char... _Digits> |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:865 |
| function_template | std::literals::chrono_literals::operator""s | chrono::seconds () | template<char... _Digits> |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:838 |
| function_template | std::literals::chrono_literals::operator""us | chrono::microseconds () | template<char... _Digits> |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:856 |
| macro | __cpp_lib_chrono_udls | 201304 |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:786 |
| member_function | std::chrono::duration::count | rep () const |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:278 |
| member_function | std::chrono::duration::max | duration<_Rep, _Period> () |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:369 |
| member_function | std::chrono::duration::min | duration<_Rep, _Period> () |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:365 |
| member_function | std::chrono::duration::operator*= | duration<_Rep, _Period> &(const rep &) |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:327 |
| member_function | std::chrono::duration::operator+ | duration<_Rep, _Period> () const |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:283 |
| member_function | std::chrono::duration::operator++ | duration<_Rep, _Period> &() |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:291 |
| member_function | std::chrono::duration::operator++ | duration<_Rep, _Period> (int) |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:298 |
| member_function | std::chrono::duration::operator+= | duration<_Rep, _Period> &(const duration<_Rep, _Period> &) |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:313 |
| member_function | std::chrono::duration::operator- | duration<_Rep, _Period> () const |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:287 |
| member_function | std::chrono::duration::operator-- | duration<_Rep, _Period> &() |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:302 |
| member_function | std::chrono::duration::operator-- | duration<_Rep, _Period> (int) |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:309 |
| member_function | std::chrono::duration::operator-= | duration<_Rep, _Period> &(const duration<_Rep, _Period> &) |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:320 |
| member_function | std::chrono::duration::operator/= | duration<_Rep, _Period> &(const rep &) |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:334 |
| member_function | std::chrono::duration::operator= | duration<_Rep, _Period> &(const duration<_Rep, _Period> &) |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:274 |
| member_function | std::chrono::duration::zero | duration<_Rep, _Period> () |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:361 |
| member_function | std::chrono::duration_values::max | _Rep () |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:221 |
| member_function | std::chrono::duration_values::min | _Rep () |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:225 |
| member_function | std::chrono::duration_values::zero | _Rep () |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:217 |
| member_function | std::chrono::steady_clock::now | time_point () noexcept |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:766 |
| member_function | std::chrono::system_clock::from_time_t | time_point (std::time_t) noexcept |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:742 |
| member_function | std::chrono::system_clock::now | time_point () noexcept |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:731 |
| member_function | std::chrono::system_clock::to_time_t | std::time_t (const time_point &) noexcept |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:735 |
| member_function | std::chrono::time_point::max | time_point<_Clock, _Dur> () |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:593 |
| member_function | std::chrono::time_point::min | time_point<_Clock, _Dur> () |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:589 |
| member_function | std::chrono::time_point::operator+= | time_point<_Clock, _Dur> &(const duration &) |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:574 |
| member_function | std::chrono::time_point::operator-= | time_point<_Clock, _Dur> &(const duration &) |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:581 |
| member_function | std::chrono::time_point::time_since_epoch | duration () const |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:569 |
| namespace | std::chrono |  |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:872 |
| namespace | std::literals |  |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:788 |
| namespace | std::literals::chrono_literals |  |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:790 |
| struct | std::chrono::steady_clock |  |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:756 |
| struct | std::chrono::system_clock |  |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:717 |
| type_alias | std::atto |  |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/ratio:513 |
| type_alias | std::centi |  |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/ratio:519 |
| type_alias | std::chrono::duration::period |  |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:244 |
| type_alias | std::chrono::duration::rep |  |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:243 |
| type_alias | std::chrono::high_resolution_clock |  |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:777 |
| type_alias | std::chrono::hours |  |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:542 |
| type_alias | std::chrono::microseconds |  |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:530 |
| type_alias | std::chrono::milliseconds |  |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:533 |
| type_alias | std::chrono::minutes |  |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:539 |
| type_alias | std::chrono::nanoseconds |  |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:527 |
| type_alias | std::chrono::seconds |  |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:536 |
| type_alias | std::chrono::steady_clock::duration |  |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:758 |
| type_alias | std::chrono::steady_clock::period |  |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:760 |
| type_alias | std::chrono::steady_clock::rep |  |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:759 |
| type_alias | std::chrono::steady_clock::time_point |  |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:761 |
| type_alias | std::chrono::system_clock::duration |  |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:719 |
| type_alias | std::chrono::system_clock::period |  |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:721 |
| type_alias | std::chrono::system_clock::rep |  |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:720 |
| type_alias | std::chrono::system_clock::time_point |  |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:722 |
| type_alias | std::chrono::time_point::clock |  |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:548 |
| type_alias | std::chrono::time_point::duration |  |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:549 |
| type_alias | std::chrono::time_point::period |  |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:551 |
| type_alias | std::chrono::time_point::rep |  |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:550 |
| type_alias | std::deca |  |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/ratio:521 |
| type_alias | std::deci |  |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/ratio:520 |
| type_alias | std::exa |  |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/ratio:528 |
| type_alias | std::femto |  |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/ratio:514 |
| type_alias | std::giga |  |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/ratio:525 |
| type_alias | std::hecto |  |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/ratio:522 |
| type_alias | std::kilo |  |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/ratio:523 |
| type_alias | std::mega |  |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/ratio:524 |
| type_alias | std::micro |  |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/ratio:517 |
| type_alias | std::milli |  |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/ratio:518 |
| type_alias | std::nano |  |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/ratio:516 |
| type_alias | std::peta |  |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/ratio:527 |
| type_alias | std::pico |  |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/ratio:515 |
| type_alias | std::ratio::type |  |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/ratio:276 |
| type_alias | std::ratio_add |  |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/ratio:489 |
| type_alias | std::ratio_divide |  |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/ratio:336 |
| type_alias | std::ratio_multiply |  |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/ratio:313 |
| type_alias | std::ratio_subtract |  |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/ratio:510 |
| type_alias | std::tera |  |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/ratio:526 |
| variable | std::chrono::steady_clock::is_steady |  |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:763 |
| variable | std::chrono::system_clock::is_steady |  |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/chrono:728 |
| variable | std::ratio::den |  |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/ratio:283 |
| variable | std::ratio::den |  |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/ratio:283 |
| variable | std::ratio::den |  |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/ratio:283 |
| variable | std::ratio::den |  |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/ratio:283 |
| variable | std::ratio::den |  |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/ratio:283 |
| variable | std::ratio::den |  |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/ratio:283 |
| variable | std::ratio::den |  |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/ratio:283 |
| variable | std::ratio::den |  |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/ratio:283 |
| variable | std::ratio::den |  |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/ratio:283 |
| variable | std::ratio::den |  |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/ratio:283 |
| variable | std::ratio::den |  |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/ratio:283 |
| variable | std::ratio::den |  |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/ratio:283 |
| variable | std::ratio::num |  |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/ratio:280 |
| variable | std::ratio::num |  |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/ratio:280 |
| variable | std::ratio::num |  |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/ratio:280 |
| variable | std::ratio::num |  |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/ratio:280 |
| variable | std::ratio::num |  |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/ratio:280 |
| variable | std::ratio::num |  |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/ratio:280 |
| variable | std::ratio::num |  |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/ratio:280 |
| variable | std::ratio::num |  |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/ratio:280 |
| variable | std::ratio::num |  |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/ratio:280 |
| variable | std::ratio::num |  |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/ratio:280 |
| variable | std::ratio::num |  |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/ratio:280 |
| variable | std::ratio::num |  |  |  | chrono, ratio | third_party/gcc-6.4/include/c++/6/ratio:280 |
