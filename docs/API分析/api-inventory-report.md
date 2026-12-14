# API 清单对账报告（reference vs target）

> 由 `tools/api_inventory.py` + `tools/api_diff.py` 生成；reference = 宿主 libstdc++ C++14，target = `cxx14` C++98 公开头。
> 缺失=可能漏模拟（C/D 需在配置中登记豁免）；多余=扩展或内部名泄漏；签名偏差=同名不同签名。
> **v1 口径**：门禁只判**顶层**（命名空间级）符号；类成员级（含继承/using 展开）仅报告、暂不判失败；`move`/`variadic` 为本库扩展，无参考面。

| 模块 | 参考符号 | 目标符号 | 缺失(顶层) | 缺失(成员) | 多余(顶层) | 多余(成员) | 签名偏差(顶层) |
|---|---:|---:|---:|---:|---:|---:|---:|
| algorithm | 87 | 137 | 6 | 0 | 46 | 10 | 8 |
| atomic | 132 | 126 | 35 | 6 | 20 | 15 | 4 |
| bitset | 40 | 113 | 0 | 0 | 63 | 10 | 2 |
| chrono | 103 | 121 | 0 | 9 | 6 | 21 | 0 |
| concurrency | 192 | 291 | 14 | 23 | 73 | 63 | 10 |
| container | 637 | 809 | 0 | 6 | 58 | 120 | 10 |
| cstddef | 1 | 3 | 0 | 0 | 2 | 0 | 0 |
| cstdint | 28 | 28 | 0 | 0 | 0 | 0 | 0 |
| error | 61 | 143 | 7 | 20 | 13 | 96 | 3 |
| functional | 32 | 109 | 2 | 3 | 60 | 22 | 7 |
| iterator | 109 | 175 | 1 | 10 | 16 | 61 | 4 |
| memory | 97 | 99 | 32 | 35 | 49 | 21 | 5 |
| move（扩展） | - | 109 | - | - | - | - | - |
| smart_ptr | 98 | 161 | 7 | 21 | 65 | 27 | 4 |
| tuple | 37 | 90 | 3 | 0 | 55 | 1 | 13 |
| type_traits | 149 | 210 | 30 | 14 | 6 | 99 | 1 |
| typeindex | 14 | 84 | 0 | 0 | 61 | 9 | 0 |
| utility | 42 | 91 | 11 | 1 | 53 | 8 | 4 |
| variadic（扩展） | - | 28 | - | - | - | - | - |

## algorithm

### 未豁免缺失（顶层）（6）

- `char_traits`（class）
- `get_temporary_buffer`（function）
- `istreambuf_iterator`（class）
- `ostreambuf_iterator`（class）
- `random_shuffle`（function）
- `return_temporary_buffer`（function）

### 未登记多余（顶层）（46）

- `addressof`（function）
- `argument_type`（alias）
- `bit_and`（alias）
- `bit_or`（alias）
- `bit_xor`（alias）
- `destroy`（function）
- `destroy_n`（function）
- `divides`（alias）
- `equal_to`（alias）
- `greater`（alias）
- `greater_equal`（alias）
- `hash`（class）
- `identity`（alias）
- `is_heap`（function）
- `is_heap_until`（function）
- `less_equal`（alias）
- `logical_and`（alias）
- `logical_not`（alias）
- `logical_or`（alias）
- `make_heap`（function）
- `make_pair`（function）
- `minus`（alias）
- `modulus`（alias）
- `multiplies`（alias）
- `negate`（alias）
- `not_equal_to`（alias）
- `operator!=`（function）
- `operator<`（function）
- `operator<=`（function）
- `operator==`（function）
- `operator>`（function）
- `operator>=`（function）
- `pair`（class）
- `plus`（alias）
- `pop_heap`（function）
- `push_heap`（function）
- `reference_wrapper`（class）
- `result_type`（alias）
- `rotate`（function）
- `sort_heap`（function）
- `type`（alias）
- `uninitialized_copy`（function）
- `uninitialized_copy_n`（function）
- `uninitialized_default_n`（function）
- `uninitialized_fill`（function）
- `uninitialized_fill_n`（function）

### 成员级差异（v1 仅报告，未纳入门禁）

- 缺失 0、多余 10、签名偏差 0（类继承/using 展开的完整比对见后续阶段）

### 签名偏差（8）

- `copy`（function）：reference=['_OI()'] target=['_OutputIterator()']
- `copy_backward`（function）：reference=['_BI2()'] target=['_BidirectionalIterator2()']
- `fill_n`（function）：reference=['_OI()'] target=['_OutputIterator()']
- `max`（function）：reference=['_Tp()', 'const _Tp &()'] target=['const _Tp &()']
- `min`（function）：reference=['_Tp()', 'const _Tp &()'] target=['const _Tp &()']
- `minmax`（function）：reference=['pair<_Tp, _Tp>()', 'pair<const _Tp &, const _Tp &>()'] target=['pair<_Tp, _Tp>()']
- `move`（function）：reference=['_OI()'] target=['_OutputIterator()']
- `move_backward`（function）：reference=['_BI2()'] target=['_BidirectionalIterator2()']

## atomic

### 未豁免缺失（顶层）（35）

- `atomic_char16_t`（alias）
- `atomic_char32_t`（alias）
- `atomic_compare_exchange_strong_explicit`（function）
- `atomic_compare_exchange_weak_explicit`（function）
- `atomic_exchange_explicit`（function）
- `atomic_fetch_add_explicit`（function）
- `atomic_fetch_and_explicit`（function）
- `atomic_fetch_or_explicit`（function）
- `atomic_fetch_sub_explicit`（function）
- `atomic_fetch_xor_explicit`（function）
- `atomic_flag_clear_explicit`（function）
- `atomic_flag_test_and_set_explicit`（function）
- `atomic_init`（function）
- `atomic_int16_t`（alias）
- `atomic_int32_t`（alias）
- `atomic_int64_t`（alias）
- `atomic_int8_t`（alias）
- `atomic_load_explicit`（function）
- `atomic_signal_fence`（function）
- `atomic_store_explicit`（function）
- `atomic_thread_fence`（function）
- `atomic_uint16_t`（alias）
- `atomic_uint32_t`（alias）
- `atomic_uint64_t`（alias）
- `atomic_uint8_t`（alias）
- `kill_dependency`（function）
- `memory_order`（enum）
- `memory_order_acq_rel`（enumerator）
- `memory_order_acquire`（enumerator）
- `memory_order_consume`（enumerator）
- `memory_order_relaxed`（enumerator）
- `memory_order_release`（enumerator）
- `memory_order_seq_cst`（enumerator）
- `operator&`（function）
- `operator|`（function）

### 未登记多余（顶层）（20）

- `atomic_pointer_ops`（class）
- `int_fast16_t`（alias）
- `int_fast32_t`（alias）
- `int_fast64_t`（alias）
- `int_fast8_t`（alias）
- `int_least16_t`（alias）
- `int_least32_t`（alias）
- `int_least64_t`（alias）
- `int_least8_t`（alias）
- `intptr_t`（alias）
- `spinlock`（class）
- `uint_fast16_t`（alias）
- `uint_fast32_t`（alias）
- `uint_fast64_t`（alias）
- `uint_fast8_t`（alias）
- `uint_least16_t`（alias）
- `uint_least32_t`（alias）
- `uint_least64_t`（alias）
- `uint_least8_t`（alias）
- `uintptr_t`（alias）

### 成员级差异（v1 仅报告，未纳入门禁）

- 缺失 6、多余 15、签名偏差 16（类继承/using 展开的完整比对见后续阶段）

### 签名偏差（20）

- `atomic::atomic`（member）：reference=['void()', 'void(_Tp)', 'void(__integral_type)'] target=['void()', 'void(__integral_type)', 'void(bool)']
- `atomic::compare_exchange_strong`（member）：reference=['bool(_Tp &,_Tp,memory_order)', 'bool(_Tp &,_Tp,memory_order,memory_order)', 'bool(__int_type &,__int_type,memory_order)'] target=['bool(__int_type &,__int_type)', 'bool(bool &,bool)']
- `atomic::compare_exchange_weak`（member）：reference=['bool(_Tp &,_Tp,memory_order)', 'bool(_Tp &,_Tp,memory_order,memory_order)', 'bool(__int_type &,__int_type,memory_order)'] target=['bool(__int_type &,__int_type)', 'bool(bool &,bool)']
- `atomic::exchange`（member）：reference=['_Tp(_Tp,memory_order)', '__int_type(__int_type,memory_order)', 'bool(bool,memory_order)'] target=['__int_type(__int_type)', 'bool(bool)']
- `atomic::fetch_add`（member）：reference=['__int_type(__int_type,memory_order)'] target=['__int_type(__int_type)']
- `atomic::fetch_and`（member）：reference=['__int_type(__int_type,memory_order)'] target=['__int_type(__int_type)']
- `atomic::fetch_or`（member）：reference=['__int_type(__int_type,memory_order)'] target=['__int_type(__int_type)']
- `atomic::fetch_sub`（member）：reference=['__int_type(__int_type,memory_order)'] target=['__int_type(__int_type)']
- `atomic::fetch_xor`（member）：reference=['__int_type(__int_type,memory_order)'] target=['__int_type(__int_type)']
- `atomic::load`（member）：reference=['_Tp(memory_order)', '__int_type(memory_order)', 'bool(memory_order)'] target=['__int_type()', 'bool()']
- `atomic::operator type-parameter-0-0`（member）：reference=['_Tp()', '__int_type()'] target=['__int_type()']
- `atomic::operator=`（member）：reference=['_Tp(_Tp)', '__atomic_base<_ITp> &(const __atomic_base<_ITp> &)', '__int_type(__int_type)'] target=['__int_type(__int_type)', 'bool(bool)']
- `atomic::store`（member）：reference=['void(_Tp,memory_order)', 'void(__int_type,memory_order)', 'void(bool,memory_order)'] target=['void(__int_type)', 'void(bool)']
- `atomic_fetch_add`（function）：reference=['_ITp()'] target=['_ITp *()', '_ITp()']
- `atomic_fetch_sub`（function）：reference=['_ITp()'] target=['_ITp *()', '_ITp()']
- `atomic_flag::atomic_flag`（member）：reference=['void()', 'void(bool)', 'void(const atomic_flag &)'] target=['void()']
- `atomic_flag::clear`（member）：reference=['void(memory_order)'] target=['void()']
- `atomic_flag::test_and_set`（member）：reference=['bool(memory_order)'] target=['bool()']
- `atomic_flag_clear`（function）：reference=['void(atomic_flag *)', 'void(volatile atomic_flag *)'] target=['void(atomic_flag *)']
- `atomic_flag_test_and_set`（function）：reference=['bool(atomic_flag *)', 'bool(volatile atomic_flag *)'] target=['bool(atomic_flag *)']

## bitset

### 未豁免缺失（顶层）（0）

（无）

### 未登记多余（顶层）（63）

- `addressof`（function）
- `argument_type`（alias）
- `binary_search`（function）
- `bit_and`（alias）
- `bit_or`（alias）
- `bit_xor`（alias）
- `copy`（function）
- `copy_backward`（function）
- `copy_n`（function）
- `count`（function）
- `count_if`（function）
- `destroy`（function）
- `destroy_n`（function）
- `divides`（alias）
- `equal`（function）
- `equal_range`（function）
- `equal_to`（alias）
- `fill`（function）
- `fill_n`（function）
- `find`（function）
- `find_if`（function）
- `greater`（alias）
- `greater_equal`（alias）
- `identity`（alias）
- `iter_swap`（function）
- `less_equal`（alias）
- `lexicographical_compare`（function）
- `logical_and`（alias）
- `logical_not`（alias）
- `logical_or`（alias）
- `lower_bound`（function）
- `make_heap`（function）
- `make_pair`（function）
- `max`（function）
- `min`（function）
- `minus`（alias）
- `modulus`（alias）
- `multiplies`（alias）
- `negate`（alias）
- `not_equal_to`（alias）
- `operator!=`（function）
- `operator<`（function）
- `operator<=`（function）
- `operator==`（function）
- `operator>`（function）
- `operator>=`（function）
- `pair`（class）
- `plus`（alias）
- `pop_heap`（function）
- `ptrdiff_t`（alias）
- `push_heap`（function）
- `reference_wrapper`（class）
- `result_type`（alias）
- `size_t`（alias）
- `sort_heap`（function）
- `swap_ranges`（function）
- `type`（alias）
- `uninitialized_copy`（function）
- `uninitialized_copy_n`（function）
- `uninitialized_default_n`（function）
- `uninitialized_fill`（function）
- `uninitialized_fill_n`（function）
- `upper_bound`（function）

### 成员级差异（v1 仅报告，未纳入门禁）

- 缺失 0、多余 10、签名偏差 5（类继承/using 展开的完整比对见后续阶段）

### 签名偏差（7）

- `bitset::bitset`（member）：reference=['void()', 'void(unsigned long long)'] target=['void()', 'void(detail::uint64_t)']
- `bitset::reference::reference`（member）：reference=['void(const reference &)'] target=['void(bitset<_Nb> &,size_t)']
- `bitset::to_string`（function）：reference=['std::basic_string<_CharT, _Traits, _Alloc>()', 'std::basic_string<_CharT, _Traits, std::allocator<_CharT>>()', 'std::basic_string<_CharT, std::char_traits<_CharT>, std::allocator<_CharT>>()'] target=['::std::basic_string<_CharT, ::std::char_traits<_CharT>, ::std::allocator<_CharT> >()', '::std::basic_string<_CharT, _Traits, ::std::allocator<_CharT> >()', '::std::basic_string<_CharT, _Traits, _Alloc>()']
- `bitset::to_string`（member）：reference=['std::basic_string<char, std::char_traits<char>, std::allocator<char>>()', 'std::basic_string<char, std::char_traits<char>, std::allocator<char>>(char,char)'] target=['::std::basic_string<char, ::std::char_traits<char>, ::std::allocator<char> >()', '::std::basic_string<char, ::std::char_traits<char>, ::std::allocator<char> >(char,char)']
- `bitset::to_ullong`（member）：reference=['unsigned long long()'] target=['detail::uint64_t()']
- `operator<<`（function）：reference=['std::basic_ostream<_CharT, _Traits> &()'] target=['::std::basic_ostream<_CharT, _Traits> &()']
- `operator>>`（function）：reference=['std::basic_istream<_CharT, _Traits> &()'] target=['::std::basic_istream<_CharT, _Traits> &()']

## chrono

### 未豁免缺失（顶层）（0）

（无）

### 未登记多余（顶层）（6）

- `int64_t`（alias）
- `intmax_t`（alias）
- `numeric_limits`（alias）
- `uint64_t`（alias）
- `uintmax_t`（alias）
- `value`（variable）

### 成员级差异（v1 仅报告，未纳入门禁）

- 缺失 9、多余 21、签名偏差 10（类继承/using 展开的完整比对见后续阶段）

### 签名偏差（10）

- `chrono::duration::duration`（member）：reference=['void()', 'void(const duration<_Rep, _Period> &)'] target=['void()']
- `chrono::duration::operator+`（member）：reference=['duration<typename common_type<rep>::type, period>()'] target=['duration<_Rep, _Period>()']
- `chrono::duration::operator-`（member）：reference=['duration<typename common_type<rep>::type, period>()'] target=['duration<_Rep, _Period>()']
- `chrono::duration_cast`（function）：reference=['__enable_if_is_duration<_ToDur>()'] target=['typename enable_if<__is_duration<_ToDur>::value, _ToDur>::type()']
- `chrono::operator%`（function）：reference=['duration<__common_rep_t<_Rep1, __disable_if_is_duration<_Rep2>>, _Period>()', 'typename common_type<duration<_Rep1, _Period1>, duration<_Rep2, _Period2>>::type()'] target=['duration<typename __common_rep_type<_Rep1, typename enable_if<!__is_duration<_Rep2>::value, _Rep2>::type>::type, _Period>()', 'typename __duration_common_type<duration<_Rep1, _Period1>, duration<_Rep2, _Period2> >::type()']
- `chrono::operator*`（function）：reference=['duration<__common_rep_t<_Rep1, _Rep2>, _Period>()', 'duration<__common_rep_t<_Rep2, _Rep1>, _Period>()'] target=['duration<typename __common_rep_type<_Rep1, _Rep2>::type, _Period>()', 'duration<typename __common_rep_type<_Rep2, _Rep1>::type, _Period>()']
- `chrono::operator+`（function）：reference=['time_point<_Clock, typename common_type<_Dur1, duration<_Rep2, _Period2>>::type>()', 'time_point<_Clock, typename common_type<duration<_Rep1, _Period1>, _Dur2>::type>()', 'typename common_type<duration<_Rep1, _Period1>, duration<_Rep2, _Period2>>::type()'] target=['time_point<_Clock, typename __duration_common_type<_Dur1, duration<_Rep2, _Period2> >::type>()', 'time_point<_Clock, typename __duration_common_type<duration<_Rep1, _Period1>, _Dur2>::type>()', 'typename __duration_common_type<duration<_Rep1, _Period1>, duration<_Rep2, _Period2> >::type()']
- `chrono::operator-`（function）：reference=['time_point<_Clock, typename common_type<_Dur1, duration<_Rep2, _Period2>>::type>()', 'typename common_type<_Dur1, _Dur2>::type()', 'typename common_type<duration<_Rep1, _Period1>, duration<_Rep2, _Period2>>::type()'] target=['time_point<_Clock, typename __duration_common_type<_Dur1, duration<_Rep2, _Period2> >::type>()', 'typename __duration_common_type<_Dur1, _Dur2>::type()', 'typename __duration_common_type<duration<_Rep1, _Period1>, duration<_Rep2, _Period2> >::type()']
- `chrono::operator/`（function）：reference=['duration<__common_rep_t<_Rep1, __disable_if_is_duration<_Rep2>>, _Period>()', 'typename common_type<_Rep1, _Rep2>::type()'] target=['duration<typename __common_rep_type<_Rep1, typename enable_if<!__is_duration<_Rep2>::value, _Rep2>::type>::type, _Period>()', 'typename __rep_common_type<_Rep1, _Rep2>::type()']
- `chrono::time_point_cast`（function）：reference=['__enable_if_t<__is_duration<_ToDur>::value, time_point<_Clock, _ToDur>>()'] target=['typename enable_if<__is_duration<_ToDur>::value, time_point<_Clock, _ToDur> >::type()']

## concurrency

### 未豁免缺失（顶层）（14）

- `async`（enumerator）
- `broken_promise`（enumerator）
- `deferred`（enumerator）
- `future_already_retrieved`（enumerator）
- `future_errc`（enum）
- `future_status`（enum）
- `launch`（enum）
- `no_state`（enumerator）
- `no_timeout`（enumerator）
- `operator<<`（function）
- `promise`（function）
- `promise_already_satisfied`（enumerator）
- `ready`（enumerator）
- `timeout`（enumerator）

### 未登记多余（顶层）（73）

- `addressof`（function）
- `allocator_traits`（alias）
- `argument_type`（alias）
- `binary_search`（function）
- `bit_and`（alias）
- `bit_or`（alias）
- `bit_xor`（alias）
- `condition_variable_any`（class）
- `copy`（function）
- `copy_backward`（function）
- `copy_n`（function）
- `count`（function）
- `count_if`（function）
- `destroy`（function）
- `destroy_n`（function）
- `divides`（alias）
- `equal`（function）
- `equal_range`（function）
- `equal_to`（alias）
- `execute_native_thread_routine`（function）
- `fill`（function）
- `fill_n`（function）
- `find`（function）
- `find_if`（function）
- `future_errc`（class）
- `future_status`（class）
- `greater`（alias）
- `greater_equal`（alias）
- `hash`（class）
- `identity`（alias）
- `iter_swap`（function）
- `launch`（class）
- `less_equal`（alias）
- `lexicographical_compare`（function）
- `logical_and`（alias）
- `logical_not`（alias）
- `logical_or`（alias）
- `lower_bound`（function）
- `make_heap`（function）
- `make_pair`（function）
- `max`（function）
- `min`（function）
- `minus`（alias）
- `modulus`（alias）
- `multiplies`（alias）
- `native_create`（alias）
- `native_detach`（alias）
- `native_join`（alias）
- `native_self`（alias）
- `native_t`（alias）
- `native_time_t`（alias）
- `native_yield`（alias）
- `negate`（alias）
- `not_equal_to`（alias）
- `operator=`（alias）
- `operator==`（function）
- `pair`（class）
- `plus`（alias）
- `pointer_traits`（alias）
- `pop_heap`（function）
- `push_heap`（function）
- `reference_wrapper`（class）
- `result_type`（alias）
- `sort_heap`（function）
- `swap_ranges`（function）
- `thread`（class）
- `type`（alias）
- `uninitialized_copy`（function）
- `uninitialized_copy_n`（function）
- `uninitialized_default_n`（function）
- `uninitialized_fill`（function）
- `uninitialized_fill_n`（function）
- `upper_bound`（function）

### 成员级差异（v1 仅报告，未纳入门禁）

- 缺失 23、多余 63、签名偏差 25（类继承/using 展开的完整比对见后续阶段）

### 签名偏差（35）

- `async`（function）：reference=['future<__async_result_of<_Fn, _Args...>>()'] target=['future<typename __async_res_2<_Fn, _A0>::type>()', 'future<typename __async_result_of<_Fn, null_type>::type>()', 'future<typename __async_result_of<_Fn, typelist<_A0, null_type> >::type>()']
- `condition_variable::condition_variable`（member）：reference=['void()', 'void(const condition_variable &)'] target=['void()']
- `future::future`（member）：reference=['void()', 'void(const future<_Res> &)', 'void(const future<void> &)'] target=['void()', 'void(const __state_type &)', 'void(const future<_Res> &)']
- `future::get`（member）：reference=['_Res()', 'void()'] target=['typename detail::_Future_get_result<_Res>::type()']
- `future::operator=`（member）：reference=['__basic_future<_Res> &(const __basic_future<_Res> &)', 'future<_Res> &(const future<_Res> &)', 'future<_Res> &(future<_Res> &&)'] target=['future<_Res> &(const future<_Res> &)', 'future<_Res> &(const tag<future<_Res> > &)']
- `future::share`（member）：reference=['shared_future<_Res>()', 'shared_future<void>()'] target=['shared_future<_Res>()']
- `future_error::future_error`（member）：reference=['void(future_errc)'] target=['void(error_code)']
- `lock_guard::lock_guard`（member）：reference=['void(const lock_guard<_Mutex> &)', 'void(mutex_type &)', 'void(mutex_type &,adopt_lock_t)'] target=['void(mutex_type &)', 'void(mutex_type &,adopt_lock_t)']
- `mutex::mutex`（member）：reference=['void()', 'void(const mutex &)'] target=['void()']
- `notify_all_at_thread_exit`（function）：reference=['void(condition_variable &,unique_lock<mutex>)'] target=['void(condition_variable &,const cxx14::tag<unique_lock<mutex> > &)', 'void(condition_variable &,unique_lock<mutex>)']
- `once_flag::once_flag`（member）：reference=['void()', 'void(const once_flag &)'] target=['void()']
- `operator!=`（function）：reference=['bool(thread::id,thread::id)'] target=['bool()', 'bool(thread::id,thread::id)']
- `operator&`（function）：reference=['launch(launch,launch)'] target=['launch(launch,launch)', 'launch(launch,launch::_enum)', 'launch(launch::_enum,launch::_enum)']
- `operator<`（function）：reference=['bool(thread::id,thread::id)'] target=['bool()', 'bool(thread::id,thread::id)']
- `operator<=`（function）：reference=['bool(thread::id,thread::id)'] target=['bool()', 'bool(thread::id,thread::id)']
- `operator>`（function）：reference=['bool(thread::id,thread::id)'] target=['bool()', 'bool(thread::id,thread::id)']
- `operator>=`（function）：reference=['bool(thread::id,thread::id)'] target=['bool()', 'bool(thread::id,thread::id)']
- `operator|`（function）：reference=['launch(launch,launch)'] target=['launch(launch,launch)', 'launch(launch,launch::_enum)', 'launch(launch::_enum,launch::_enum)']
- `promise::operator=`（member）：reference=['promise<_Res> &(const promise<_Res> &)', 'promise<_Res> &(promise<_Res> &&)', 'promise<void> &(const promise<void> &)'] target=['_Derived &(const tag<_Derived> &)']
- `promise::promise`（member）：reference=['void()', 'void(const promise<_Res> &)', 'void(const promise<void> &)'] target=['void()', 'void(const tag<promise<_Res> > &)', 'void(const tag<promise<void> > &)']
- `promise::set_value`（member）：reference=['void()', 'void(_Res &&)', 'void(const _Res &)'] target=['void()', 'void(const _Res &)', 'void(const tag<_Res> &)']
- `promise::swap`（member）：reference=['void(promise<_Res> &)', 'void(promise<void> &)'] target=['void(_Derived &)']
- `recursive_mutex::recursive_mutex`（member）：reference=['void()', 'void(const recursive_mutex &)'] target=['void()']
- `recursive_timed_mutex::recursive_timed_mutex`（member）：reference=['void()', 'void(const recursive_timed_mutex &)'] target=['void()']
- `shared_future::get`（member）：reference=['const _Res &()', 'void()'] target=['typename detail::_Shared_future_get_result<_Res>::type()']
- `shared_future::operator()`（member）：reference=['_Ptr_type()'] target=['_PtrTp()']
- `shared_future::operator=`（member）：reference=['__basic_future<_Res> &(const __basic_future<_Res> &)', 'shared_future<_Res> &(const shared_future<_Res> &)', 'shared_future<_Res> &(shared_future<_Res> &&)'] target=['shared_future<_Res> &(const tag<shared_future<_Res> > &)']
- `shared_future::shared_future`（member）：reference=['void()', 'void(const shared_future<_Res> &)', 'void(const shared_future<void> &)'] target=['void()', 'void(const shared_future<_Res> &)', 'void(const tag<future<_Res> > &)']
- `shared_lock::operator=`（member）：reference=['shared_lock<_Mutex> &(const shared_lock<_Mutex> &)', 'shared_lock<_Mutex> &(shared_lock<_Mutex> &&)'] target=['shared_lock<_Mutex> &(const cxx14::tag<shared_lock<_Mutex> > &)', 'shared_lock<_Mutex> &(cxx14::rvalue<shared_lock<_Mutex> >)']
- `shared_lock::shared_lock`（member）：reference=['void()', 'void(const shared_lock<_Mutex> &)', 'void(mutex_type &)'] target=['void()', 'void(const cxx14::tag<shared_lock<_Mutex> > &)', 'void(mutex_type &)']
- `shared_timed_mutex::shared_timed_mutex`（member）：reference=['void()', 'void(const shared_timed_mutex &)'] target=['void()']
- `swap`（function）：reference=['void()'] target=['void()', 'void(promise<void> &,promise<void> &)', 'void(thread &,thread &)']
- `timed_mutex::timed_mutex`（member）：reference=['void()', 'void(const timed_mutex &)'] target=['void()']
- `unique_lock::operator=`（member）：reference=['unique_lock<_Mutex> &(const unique_lock<_Mutex> &)', 'unique_lock<_Mutex> &(unique_lock<_Mutex> &&)'] target=['unique_lock<_Mutex> &(const cxx14::tag<unique_lock<_Mutex> > &)', 'unique_lock<_Mutex> &(cxx14::rvalue<unique_lock<_Mutex> >)']
- `unique_lock::unique_lock`（member）：reference=['void()', 'void(const unique_lock<_Mutex> &)', 'void(mutex_type &)'] target=['void()', 'void(const cxx14::tag<unique_lock<_Mutex> > &)', 'void(mutex_type &)']

## container

### 未豁免缺失（顶层）（0）

（无）

### 未登记多余（顶层）（58）

- `addressof`（function）
- `argument_type`（alias）
- `binary_search`（function）
- `bit_and`（alias）
- `bit_or`（alias）
- `bit_xor`（alias）
- `copy`（function）
- `copy_backward`（function）
- `copy_n`（function）
- `count`（function）
- `count_if`（function）
- `destroy`（function）
- `destroy_n`（function）
- `divides`（alias）
- `equal`（function）
- `equal_range`（function）
- `equal_to`（alias）
- `fill`（function）
- `fill_n`（function）
- `find`（function）
- `find_if`（function）
- `greater`（alias）
- `greater_equal`（alias）
- `hash`（class）
- `identity`（alias）
- `iter_swap`（function）
- `less_equal`（alias）
- `lexicographical_compare`（function）
- `logical_and`（alias）
- `logical_not`（alias）
- `logical_or`（alias）
- `lower_bound`（function）
- `make_heap`（function）
- `make_pair`（function）
- `max`（function）
- `min`（function）
- `minus`（alias）
- `modulus`（alias）
- `multiplies`（alias）
- `negate`（alias）
- `not_equal_to`（alias）
- `pair`（class）
- `plus`（alias）
- `pop_heap`（function）
- `ptrdiff_t`（alias）
- `push_heap`（function）
- `reference_wrapper`（class）
- `result_type`（alias）
- `size_t`（alias）
- `sort_heap`（function）
- `swap_ranges`（function）
- `tuple_element_index_out_of_bounds_369`（alias）
- `uninitialized_copy`（function）
- `uninitialized_copy_n`（function）
- `uninitialized_default_n`（function）
- `uninitialized_fill`（function）
- `uninitialized_fill_n`（function）
- `upper_bound`（function）

### 成员级差异（v1 仅报告，未纳入门禁）

- 缺失 6、多余 120、签名偏差 100（类继承/using 展开的完整比对见后续阶段）

### 签名偏差（110）

- `deque::assign`（member）：reference=['void(initializer_list<value_type>)', 'void(size_type,const value_type &)'] target=['void(size_type,const value_type &)']
- `deque::deque`（member）：reference=['void()', 'void(const allocator_type &)', 'void(const deque<_Tp, _Alloc> &)'] target=['void()', 'void(const allocator_type &)', 'void(const cxx14::tag<deque<_Tp, _Alloc> > &)']
- `deque::erase`（member）：reference=['iterator(const_iterator)', 'iterator(const_iterator,const_iterator)'] target=['iterator(const_iterator)', 'iterator(const_iterator,const_iterator)', 'iterator(iterator)']
- `deque::insert`（member）：reference=['iterator(const_iterator,const value_type &)', 'iterator(const_iterator,initializer_list<value_type>)', 'iterator(const_iterator,size_type,const value_type &)'] target=['iterator(const_iterator,const cxx14::tag<value_type> &)', 'iterator(const_iterator,const value_type &)', 'iterator(const_iterator,size_type,const value_type &)']
- `deque::operator=`（member）：reference=['deque<_Tp, _Alloc> &(const deque<_Tp, _Alloc> &)', 'deque<_Tp, _Alloc> &(deque<_Tp, _Alloc> &&)', 'deque<_Tp, _Alloc> &(initializer_list<value_type>)'] target=['deque<_Tp, _Alloc> &(const cxx14::tag<deque<_Tp, _Alloc> > &)', 'deque<_Tp, _Alloc> &(const deque<_Tp, _Alloc> &)']
- `deque::push_back`（member）：reference=['void(const value_type &)', 'void(value_type &&)'] target=['void(const cxx14::tag<value_type> &)', 'void(const value_type &)']
- `deque::push_front`（member）：reference=['void(const value_type &)', 'void(value_type &&)'] target=['void(const cxx14::tag<value_type> &)', 'void(const value_type &)']
- `forward_list::assign`（member）：reference=['void(size_type,const _Tp &)', 'void(std::initializer_list<_Tp>)'] target=['void(size_type,const _Tp &)']
- `forward_list::forward_list`（member）：reference=['void()', 'void(const _Alloc &)', 'void(const forward_list<_Tp, _Alloc> &)'] target=['void()', 'void(const _Alloc &)', 'void(const cxx14::tag<forward_list<_Tp, _Alloc> > &)']
- `forward_list::insert_after`（function）：reference=['iterator()'] target=['iterator()', 'typename forward_list<_Tp, _Alloc>::iterator()']
- `forward_list::insert_after`（member）：reference=['iterator(const_iterator,_Tp &&)', 'iterator(const_iterator,const _Tp &)', 'iterator(const_iterator,size_type,const _Tp &)'] target=['iterator(const_iterator,const _Tp &)', 'iterator(const_iterator,const cxx14::tag<_Tp> &)', 'iterator(const_iterator,size_type,const _Tp &)']
- `forward_list::merge`（member）：reference=['void(forward_list<_Tp, _Alloc> &&)', 'void(forward_list<_Tp, _Alloc> &)'] target=['void(const cxx14::tag<forward_list<_Tp, _Alloc> > &)', 'void(forward_list<_Tp, _Alloc> &)']
- `forward_list::operator=`（member）：reference=['forward_list<_Tp, _Alloc> &(const forward_list<_Tp, _Alloc> &)', 'forward_list<_Tp, _Alloc> &(forward_list<_Tp, _Alloc> &&)', 'forward_list<_Tp, _Alloc> &(std::initializer_list<_Tp>)'] target=['forward_list<_Tp, _Alloc> &(const cxx14::tag<forward_list<_Tp, _Alloc> > &)', 'forward_list<_Tp, _Alloc> &(const forward_list<_Tp, _Alloc> &)']
- `forward_list::push_front`（member）：reference=['void(_Tp &&)', 'void(const _Tp &)'] target=['void(const _Tp &)', 'void(const cxx14::tag<_Tp> &)']
- `forward_list::remove`（member）：reference=['__remove_return_type(const _Tp &)'] target=['void(const _Tp &)']
- `forward_list::remove_if`（function）：reference=['__remove_return_type()'] target=['void()']
- `forward_list::splice_after`（member）：reference=['void(const_iterator,forward_list<_Tp, _Alloc> &&)', 'void(const_iterator,forward_list<_Tp, _Alloc> &&,const_iterator)', 'void(const_iterator,forward_list<_Tp, _Alloc> &&,const_iterator,const_iterator)'] target=['void(const_iterator,const cxx14::tag<forward_list<_Tp, _Alloc> > &)', 'void(const_iterator,const cxx14::tag<forward_list<_Tp, _Alloc> > &,const_iterator)', 'void(const_iterator,const cxx14::tag<forward_list<_Tp, _Alloc> > &,const_iterator,const_iterator)']
- `forward_list::unique`（function）：reference=['__remove_return_type()'] target=['void()']
- `forward_list::unique`（member）：reference=['__remove_return_type()'] target=['void()']
- `get`（function）：reference=['_Tp &&()', '_Tp &()', 'const _Tp &&()'] target=['_Tp &()', 'const _Tp &()']
- `map::count`（function）：reference=['decltype(this->_M_t._M_count_tr(__x))()'] target=['typename ::cxx14::enable_if< ::cxx14::detail::container::__assoc_is_transparent<_Compare, _Kt>::value, size_type>::type()']
- `map::emplace`（function）：reference=['std::pair<iterator, bool>()'] target=['pair<iterator, bool>()']
- `map::equal_range`（function）：reference=['decltype(pair<const_iterator, const_iterator>(this->_M_t._M_equal_range_tr(__x)))()', 'decltype(pair<iterator, iterator>(this->_M_t._M_equal_range_tr(__x)))()'] target=['typename ::cxx14::enable_if< ::cxx14::detail::container::__assoc_is_transparent<_Compare, _Kt>::value, pair<const_iterator, const_iterator> >::type()', 'typename ::cxx14::enable_if< ::cxx14::detail::container::__assoc_is_transparent<_Compare, _Kt>::value, pair<iterator, iterator> >::type()']
- `map::equal_range`（member）：reference=['std::pair<const_iterator, const_iterator>(const key_type &)', 'std::pair<iterator, iterator>(const key_type &)'] target=['pair<const_iterator, const_iterator>(const key_type &)', 'pair<iterator, iterator>(const key_type &)']
- `map::erase`（member）：reference=['iterator(const_iterator)', 'iterator(const_iterator,const_iterator)', 'iterator(iterator)'] target=['iterator(const_iterator)', 'iterator(const_iterator,const_iterator)', 'iterator(iterator)']
- `map::find`（function）：reference=['decltype(this->_M_t._M_find_tr(__x))()'] target=['typename ::cxx14::enable_if< ::cxx14::detail::container::__assoc_is_transparent<_Compare, _Kt>::value, const_iterator>::type()', 'typename ::cxx14::enable_if< ::cxx14::detail::container::__assoc_is_transparent<_Compare, _Kt>::value, iterator>::type()']
- `map::insert`（function）：reference=['__enable_if_t<is_constructible<value_type, _Pair>::value, iterator>()', '__enable_if_t<is_constructible<value_type, _Pair>::value, pair<iterator, bool>>()', 'void()'] target=['pair<iterator, bool>()', 'void()']
- `map::insert`（member）：reference=['iterator(const_iterator,const value_type &)', 'iterator(const_iterator,value_type &&)', 'std::pair<iterator, bool>(const value_type &)'] target=['iterator(const_iterator,const cxx14::tag<value_type> &)', 'iterator(const_iterator,const value_type &)', 'iterator(iterator,const value_type &)']
- `map::lower_bound`（function）：reference=['decltype(const_iterator(this->_M_t._M_lower_bound_tr(__x)))()', 'decltype(iterator(this->_M_t._M_lower_bound_tr(__x)))()'] target=['typename ::cxx14::enable_if< ::cxx14::detail::container::__assoc_is_transparent<_Compare, _Kt>::value, const_iterator>::type()', 'typename ::cxx14::enable_if< ::cxx14::detail::container::__assoc_is_transparent<_Compare, _Kt>::value, iterator>::type()']
- `map::map`（member）：reference=['void()', 'void(const _Compare &,const allocator_type &)', 'void(const allocator_type &)'] target=['void()', 'void(const _Compare &,const allocator_type &)', 'void(const allocator_type &)']
- `map::operator=`（member）：reference=['map<_Key, _Tp, _Compare, _Alloc> &(const map<_Key, _Tp, _Compare, _Alloc> &)', 'map<_Key, _Tp, _Compare, _Alloc> &(initializer_list<value_type>)', 'map<_Key, _Tp, _Compare, _Alloc> &(map<_Key, _Tp, _Compare, _Alloc> &&)'] target=['map<_Key, _Tp, _Compare, _Alloc> &(const cxx14::tag<map<_Key, _Tp, _Compare, _Alloc> > &)', 'map<_Key, _Tp, _Compare, _Alloc> &(const map<_Key, _Tp, _Compare, _Alloc> &)']
- `map::operator[]`（member）：reference=['mapped_type &(const key_type &)', 'mapped_type &(key_type &&)'] target=['mapped_type &(const cxx14::tag<key_type> &)', 'mapped_type &(const key_type &)']
- `map::upper_bound`（function）：reference=['decltype(const_iterator(this->_M_t._M_upper_bound_tr(__x)))()', 'decltype(iterator(this->_M_t._M_upper_bound_tr(__x)))()'] target=['typename ::cxx14::enable_if< ::cxx14::detail::container::__assoc_is_transparent<_Compare, _Kt>::value, const_iterator>::type()', 'typename ::cxx14::enable_if< ::cxx14::detail::container::__assoc_is_transparent<_Compare, _Kt>::value, iterator>::type()']
- `multimap::count`（function）：reference=['decltype(this->_M_t._M_count_tr(__x))()'] target=['typename ::cxx14::enable_if< ::cxx14::detail::container::__assoc_is_transparent<_Compare, _Kt>::value, size_type>::type()']
- `multimap::equal_range`（function）：reference=['decltype(pair<const_iterator, const_iterator>(this->_M_t._M_equal_range_tr(__x)))()', 'decltype(pair<iterator, iterator>(this->_M_t._M_equal_range_tr(__x)))()'] target=['typename ::cxx14::enable_if< ::cxx14::detail::container::__assoc_is_transparent<_Compare, _Kt>::value, pair<const_iterator, const_iterator> >::type()', 'typename ::cxx14::enable_if< ::cxx14::detail::container::__assoc_is_transparent<_Compare, _Kt>::value, pair<iterator, iterator> >::type()']
- `multimap::equal_range`（member）：reference=['std::pair<const_iterator, const_iterator>(const key_type &)', 'std::pair<iterator, iterator>(const key_type &)'] target=['pair<const_iterator, const_iterator>(const key_type &)', 'pair<iterator, iterator>(const key_type &)']
- `multimap::erase`（member）：reference=['iterator(const_iterator)', 'iterator(const_iterator,const_iterator)', 'iterator(iterator)'] target=['iterator(const_iterator)', 'iterator(const_iterator,const_iterator)', 'iterator(iterator)']
- `multimap::find`（function）：reference=['decltype(this->_M_t._M_find_tr(__x))()'] target=['typename ::cxx14::enable_if< ::cxx14::detail::container::__assoc_is_transparent<_Compare, _Kt>::value, const_iterator>::type()', 'typename ::cxx14::enable_if< ::cxx14::detail::container::__assoc_is_transparent<_Compare, _Kt>::value, iterator>::type()']
- `multimap::insert`（function）：reference=['__enable_if_t<is_constructible<value_type, _Pair &&>::value, iterator>()', '__enable_if_t<is_constructible<value_type, _Pair>::value, iterator>()', 'void()'] target=['iterator()', 'void()']
- `multimap::insert`（member）：reference=['iterator(const value_type &)', 'iterator(const_iterator,const value_type &)', 'iterator(const_iterator,value_type &&)'] target=['iterator(const cxx14::tag<value_type> &)', 'iterator(const value_type &)', 'iterator(const_iterator,const cxx14::tag<value_type> &)']
- `multimap::lower_bound`（function）：reference=['decltype(const_iterator(this->_M_t._M_lower_bound_tr(__x)))()', 'decltype(iterator(this->_M_t._M_lower_bound_tr(__x)))()'] target=['typename ::cxx14::enable_if< ::cxx14::detail::container::__assoc_is_transparent<_Compare, _Kt>::value, const_iterator>::type()', 'typename ::cxx14::enable_if< ::cxx14::detail::container::__assoc_is_transparent<_Compare, _Kt>::value, iterator>::type()']
- `multimap::multimap`（member）：reference=['void()', 'void(const _Compare &,const allocator_type &)', 'void(const allocator_type &)'] target=['void()', 'void(const _Compare &,const allocator_type &)', 'void(const allocator_type &)']
- `multimap::operator=`（member）：reference=['multimap<_Key, _Tp, _Compare, _Alloc> &(const multimap<_Key, _Tp, _Compare, _Alloc> &)', 'multimap<_Key, _Tp, _Compare, _Alloc> &(initializer_list<value_type>)', 'multimap<_Key, _Tp, _Compare, _Alloc> &(multimap<_Key, _Tp, _Compare, _Alloc> &&)'] target=['multimap<_Key, _Tp, _Compare, _Alloc> &(const cxx14::tag<multimap<_Key, _Tp, _Compare, _Alloc> > &)', 'multimap<_Key, _Tp, _Compare, _Alloc> &(const multimap<_Key, _Tp, _Compare, _Alloc> &)']
- `multimap::upper_bound`（function）：reference=['decltype(const_iterator(this->_M_t._M_upper_bound_tr(__x)))()', 'decltype(iterator(this->_M_t._M_upper_bound_tr(__x)))()'] target=['typename ::cxx14::enable_if< ::cxx14::detail::container::__assoc_is_transparent<_Compare, _Kt>::value, const_iterator>::type()', 'typename ::cxx14::enable_if< ::cxx14::detail::container::__assoc_is_transparent<_Compare, _Kt>::value, iterator>::type()']
- `multiset::count`（function）：reference=['decltype(this->_M_t._M_count_tr(__x))()'] target=['typename ::cxx14::enable_if< ::cxx14::detail::container::__assoc_is_transparent<_Compare, _Kt>::value, size_type>::type()']
- `multiset::equal_range`（function）：reference=['decltype(pair<iterator, iterator>(this->_M_t._M_equal_range_tr(__x)))()'] target=['typename ::cxx14::enable_if< ::cxx14::detail::container::__assoc_is_transparent<_Compare, _Kt>::value, cxx14::pair<const_iterator, const_iterator> >::type()', 'typename ::cxx14::enable_if< ::cxx14::detail::container::__assoc_is_transparent<_Compare, _Kt>::value, cxx14::pair<iterator, iterator> >::type()']
- `multiset::equal_range`（member）：reference=['std::pair<const_iterator, const_iterator>(const key_type &)', 'std::pair<iterator, iterator>(const key_type &)'] target=['cxx14::pair<const_iterator, const_iterator>(const key_type &)', 'cxx14::pair<iterator, iterator>(const key_type &)']
- `multiset::find`（function）：reference=['decltype(const_iterator{this->_M_t._M_find_tr(__x)})()', 'decltype(iterator{this->_M_t._M_find_tr(__x)})()'] target=['typename ::cxx14::enable_if< ::cxx14::detail::container::__assoc_is_transparent<_Compare, _Kt>::value, const_iterator>::type()', 'typename ::cxx14::enable_if< ::cxx14::detail::container::__assoc_is_transparent<_Compare, _Kt>::value, iterator>::type()']
- `multiset::insert`（member）：reference=['iterator(const value_type &)', 'iterator(const_iterator,const value_type &)', 'iterator(const_iterator,value_type &&)'] target=['iterator(const cxx14::tag<value_type> &)', 'iterator(const value_type &)', 'iterator(const_iterator,const cxx14::tag<value_type> &)']
- `multiset::lower_bound`（function）：reference=['decltype(iterator(this->_M_t._M_lower_bound_tr(__x)))()'] target=['typename ::cxx14::enable_if< ::cxx14::detail::container::__assoc_is_transparent<_Compare, _Kt>::value, const_iterator>::type()', 'typename ::cxx14::enable_if< ::cxx14::detail::container::__assoc_is_transparent<_Compare, _Kt>::value, iterator>::type()']
- `multiset::multiset`（member）：reference=['void()', 'void(const _Compare &,const allocator_type &)', 'void(const allocator_type &)'] target=['void()', 'void(const _Compare &,const allocator_type &)', 'void(const allocator_type &)']
- `multiset::operator=`（member）：reference=['multiset<_Key, _Compare, _Alloc> &(const multiset<_Key, _Compare, _Alloc> &)', 'multiset<_Key, _Compare, _Alloc> &(initializer_list<value_type>)', 'multiset<_Key, _Compare, _Alloc> &(multiset<_Key, _Compare, _Alloc> &&)'] target=['multiset<_Key, _Compare, _Alloc> &(const cxx14::tag<multiset<_Key, _Compare, _Alloc> > &)', 'multiset<_Key, _Compare, _Alloc> &(const multiset<_Key, _Compare, _Alloc> &)']
- `multiset::upper_bound`（function）：reference=['decltype(iterator(this->_M_t._M_upper_bound_tr(__x)))()'] target=['typename ::cxx14::enable_if< ::cxx14::detail::container::__assoc_is_transparent<_Compare, _Kt>::value, const_iterator>::type()', 'typename ::cxx14::enable_if< ::cxx14::detail::container::__assoc_is_transparent<_Compare, _Kt>::value, iterator>::type()']
- `operator!=`（function）：reference=['bool()', 'bool(const _Bit_iterator_base &,const _Bit_iterator_base &)', 'bool(const _List_const_iterator<_Tp> &,const _List_const_iterator<_Tp> &)'] target=['bool()']
- `operator+`（function）：reference=['_Self(const _Self &,difference_type)', '_Self(difference_type,const _Self &)', 'const_iterator(const const_iterator &,difference_type)'] target=['_Bit_const_iterator(::std::ptrdiff_t,const _Bit_const_iterator &)', '_Bit_iterator(::std::ptrdiff_t,const _Bit_iterator &)', '_Deque_iterator<_Tp, _Ref, _Ptr>()']
- `operator-`（function）：reference=['_Self(const _Self &,difference_type)', 'const_iterator(const const_iterator &,difference_type)', 'difference_type()'] target=['::std::ptrdiff_t(const _Bit_iterator_base &,const _Bit_iterator_base &)', 'typename _Deque_iterator<_Tp, _Ref, _Ptr>::difference_type()', 'typename _Deque_iterator<_Tp, _RefL, _PtrL>::difference_type()']
- `operator<`（function）：reference=['bool()', 'bool(const _Bit_iterator_base &,const _Bit_iterator_base &)', 'bool(const _Rb_tree<_Key, _Val, _KeyOfValue, _Compare, _Alloc> &,const _Rb_tree<_Key, _Val, _KeyOfValue, _Compare, _Alloc> &)'] target=['bool()']
- `operator<=`（function）：reference=['bool()', 'bool(const _Bit_iterator_base &,const _Bit_iterator_base &)', 'bool(const _Self &,const _Self &)'] target=['bool()']
- `operator==`（function）：reference=['bool()', 'bool(const _Bit_iterator_base &,const _Bit_iterator_base &)', 'bool(const _List_const_iterator<_Tp> &,const _List_const_iterator<_Tp> &)'] target=['bool()']
- `operator>`（function）：reference=['bool()', 'bool(const _Bit_iterator_base &,const _Bit_iterator_base &)', 'bool(const _Self &,const _Self &)'] target=['bool()']
- `operator>=`（function）：reference=['bool()', 'bool(const _Bit_iterator_base &,const _Bit_iterator_base &)', 'bool(const _Self &,const _Self &)'] target=['bool()']
- `priority_queue::operator=`（member）：reference=['priority_queue<_Tp, _Sequence, _Compare> &(const priority_queue<_Tp, _Sequence, _Compare> &)', 'priority_queue<_Tp, _Sequence, _Compare> &(priority_queue<_Tp, _Sequence, _Compare> &&)'] target=['priority_queue<_Tp, _Sequence, _Compare> &(const cxx14::tag<priority_queue<_Tp, _Sequence, _Compare> > &)']
- `priority_queue::priority_queue`（member）：reference=['void(const _Compare &,_Sequence &&)', 'void(const _Compare &,const _Sequence &)', 'void(const priority_queue<_Tp, _Sequence, _Compare> &)'] target=['void()', 'void(const _Compare &)', 'void(const _Compare &,const _Sequence &)']
- `priority_queue::push`（member）：reference=['void(const value_type &)', 'void(value_type &&)'] target=['void(const cxx14::tag<value_type> &)', 'void(const value_type &)']
- `queue::push`（member）：reference=['void(const value_type &)', 'void(value_type &&)'] target=['void(const cxx14::tag<value_type> &)', 'void(const value_type &)']
- `queue::queue`（member）：reference=['void(_Sequence &&)', 'void(const _Sequence &)'] target=['void()', 'void(const _Sequence &)', 'void(const cxx14::tag<queue<_Tp, _Sequence> > &)']
- `set::count`（function）：reference=['decltype(this->_M_t._M_count_tr(__x))()'] target=['typename ::cxx14::enable_if< ::cxx14::detail::container::__assoc_is_transparent<_Compare, _Kt>::value, size_type>::type()']
- `set::emplace`（function）：reference=['std::pair<iterator, bool>()'] target=['cxx14::pair<iterator, bool>()']
- `set::equal_range`（function）：reference=['decltype(pair<iterator, iterator>(this->_M_t._M_equal_range_tr(__x)))()'] target=['typename ::cxx14::enable_if< ::cxx14::detail::container::__assoc_is_transparent<_Compare, _Kt>::value, cxx14::pair<const_iterator, const_iterator> >::type()', 'typename ::cxx14::enable_if< ::cxx14::detail::container::__assoc_is_transparent<_Compare, _Kt>::value, cxx14::pair<iterator, iterator> >::type()']
- `set::equal_range`（member）：reference=['std::pair<const_iterator, const_iterator>(const key_type &)', 'std::pair<iterator, iterator>(const key_type &)'] target=['cxx14::pair<const_iterator, const_iterator>(const key_type &)', 'cxx14::pair<iterator, iterator>(const key_type &)']
- `set::find`（function）：reference=['decltype(const_iterator{this->_M_t._M_find_tr(__x)})()', 'decltype(iterator{this->_M_t._M_find_tr(__x)})()'] target=['typename ::cxx14::enable_if< ::cxx14::detail::container::__assoc_is_transparent<_Compare, _Kt>::value, const_iterator>::type()', 'typename ::cxx14::enable_if< ::cxx14::detail::container::__assoc_is_transparent<_Compare, _Kt>::value, iterator>::type()']
- `set::insert`（member）：reference=['iterator(const_iterator,const value_type &)', 'iterator(const_iterator,value_type &&)', 'std::pair<iterator, bool>(const value_type &)'] target=['cxx14::pair<iterator, bool>(const cxx14::tag<value_type> &)', 'cxx14::pair<iterator, bool>(const value_type &)', 'iterator(const_iterator,const cxx14::tag<value_type> &)']
- `set::lower_bound`（function）：reference=['decltype(const_iterator(this->_M_t._M_lower_bound_tr(__x)))()', 'decltype(iterator(this->_M_t._M_lower_bound_tr(__x)))()'] target=['typename ::cxx14::enable_if< ::cxx14::detail::container::__assoc_is_transparent<_Compare, _Kt>::value, const_iterator>::type()', 'typename ::cxx14::enable_if< ::cxx14::detail::container::__assoc_is_transparent<_Compare, _Kt>::value, iterator>::type()']
- `set::operator=`（member）：reference=['set<_Key, _Compare, _Alloc> &(const set<_Key, _Compare, _Alloc> &)', 'set<_Key, _Compare, _Alloc> &(initializer_list<value_type>)', 'set<_Key, _Compare, _Alloc> &(set<_Key, _Compare, _Alloc> &&)'] target=['set<_Key, _Compare, _Alloc> &(const cxx14::tag<set<_Key, _Compare, _Alloc> > &)', 'set<_Key, _Compare, _Alloc> &(const set<_Key, _Compare, _Alloc> &)']
- `set::set`（member）：reference=['void()', 'void(const _Compare &,const allocator_type &)', 'void(const allocator_type &)'] target=['void()', 'void(const _Compare &,const allocator_type &)', 'void(const allocator_type &)']
- `set::upper_bound`（function）：reference=['decltype(const_iterator(this->_M_t._M_upper_bound_tr(__x)))()', 'decltype(iterator(this->_M_t._M_upper_bound_tr(__x)))()'] target=['typename ::cxx14::enable_if< ::cxx14::detail::container::__assoc_is_transparent<_Compare, _Kt>::value, const_iterator>::type()', 'typename ::cxx14::enable_if< ::cxx14::detail::container::__assoc_is_transparent<_Compare, _Kt>::value, iterator>::type()']
- `stack::push`（member）：reference=['void(const value_type &)', 'void(value_type &&)'] target=['void(const cxx14::tag<value_type> &)', 'void(const value_type &)']
- `stack::stack`（member）：reference=['void(_Sequence &&)', 'void(const _Sequence &)'] target=['void()', 'void(const _Sequence &)', 'void(const cxx14::tag<stack<_Tp, _Sequence> > &)']
- `swap`（function）：reference=['void()', 'void(_Bit_reference,_Bit_reference)', 'void(_Bit_reference,bool &)'] target=['void()']
- `unordered_map::emplace`（function）：reference=['std::pair<iterator, bool>()'] target=['pair<iterator, bool>()']
- `unordered_map::equal_range`（member）：reference=['std::pair<const_iterator, const_iterator>(const key_type &)', 'std::pair<iterator, iterator>(const key_type &)'] target=['pair<const_iterator, const_iterator>(const key_type &)', 'pair<iterator, iterator>(const key_type &)']
- `unordered_map::erase`（member）：reference=['iterator(const_iterator)', 'iterator(const_iterator,const_iterator)', 'iterator(iterator)'] target=['iterator(const_iterator)', 'iterator(const_iterator,const_iterator)', 'iterator(iterator)']
- `unordered_map::insert`（function）：reference=['__enable_if_t<is_constructible<value_type, _Pair &&>::value, iterator>()', '__enable_if_t<is_constructible<value_type, _Pair &&>::value, pair<iterator, bool>>()', 'void()'] target=['pair<iterator, bool>()', 'void()']
- `unordered_map::insert`（member）：reference=['iterator(const_iterator,const value_type &)', 'iterator(const_iterator,value_type &&)', 'std::pair<iterator, bool>(const value_type &)'] target=['iterator(const_iterator,const cxx14::tag<value_type> &)', 'iterator(const_iterator,const value_type &)', 'iterator(iterator,const value_type &)']
- `unordered_map::operator=`（member）：reference=['unordered_map<_Key, _Tp, _Hash, _Pred, _Alloc> &(const unordered_map<_Key, _Tp, _Hash, _Pred, _Alloc> &)', 'unordered_map<_Key, _Tp, _Hash, _Pred, _Alloc> &(initializer_list<value_type>)', 'unordered_map<_Key, _Tp, _Hash, _Pred, _Alloc> &(unordered_map<_Key, _Tp, _Hash, _Pred, _Alloc> &&)'] target=['unordered_map<_Key, _Tp, _Hash, _Pred, _Alloc> &(const cxx14::tag<unordered_map<_Key, _Tp, _Hash, _Pred, _Alloc> > &)', 'unordered_map<_Key, _Tp, _Hash, _Pred, _Alloc> &(const unordered_map<_Key, _Tp, _Hash, _Pred, _Alloc> &)']
- `unordered_map::operator[]`（member）：reference=['mapped_type &(const key_type &)', 'mapped_type &(key_type &&)'] target=['mapped_type &(const cxx14::tag<key_type> &)', 'mapped_type &(const key_type &)']
- `unordered_map::unordered_map`（member）：reference=['void()', 'void(const allocator_type &)', 'void(const unordered_map<_Key, _Tp, _Hash, _Pred, _Alloc> &)'] target=['void()', 'void(const allocator_type &)', 'void(const cxx14::tag<unordered_map<_Key, _Tp, _Hash, _Pred, _Alloc> > &)']
- `unordered_multimap::equal_range`（member）：reference=['std::pair<const_iterator, const_iterator>(const key_type &)', 'std::pair<iterator, iterator>(const key_type &)'] target=['pair<const_iterator, const_iterator>(const key_type &)', 'pair<iterator, iterator>(const key_type &)']
- `unordered_multimap::erase`（member）：reference=['iterator(const_iterator)', 'iterator(const_iterator,const_iterator)', 'iterator(iterator)'] target=['iterator(const_iterator)', 'iterator(const_iterator,const_iterator)', 'iterator(iterator)']
- `unordered_multimap::insert`（function）：reference=['__enable_if_t<is_constructible<value_type, _Pair &&>::value, iterator>()', 'void()'] target=['void()']
- `unordered_multimap::insert`（member）：reference=['iterator(const value_type &)', 'iterator(const_iterator,const value_type &)', 'iterator(const_iterator,value_type &&)'] target=['iterator(const cxx14::tag<value_type> &)', 'iterator(const value_type &)', 'iterator(const_iterator,const cxx14::tag<value_type> &)']
- `unordered_multimap::operator=`（member）：reference=['unordered_multimap<_Key, _Tp, _Hash, _Pred, _Alloc> &(const unordered_multimap<_Key, _Tp, _Hash, _Pred, _Alloc> &)', 'unordered_multimap<_Key, _Tp, _Hash, _Pred, _Alloc> &(initializer_list<value_type>)', 'unordered_multimap<_Key, _Tp, _Hash, _Pred, _Alloc> &(unordered_multimap<_Key, _Tp, _Hash, _Pred, _Alloc> &&)'] target=['unordered_multimap<_Key, _Tp, _Hash, _Pred, _Alloc> &(const cxx14::tag<unordered_multimap<_Key, _Tp, _Hash, _Pred, _Alloc> > &)', 'unordered_multimap<_Key, _Tp, _Hash, _Pred, _Alloc> &(const unordered_multimap<_Key, _Tp, _Hash, _Pred, _Alloc> &)']
- `unordered_multimap::unordered_multimap`（member）：reference=['void()', 'void(const allocator_type &)', 'void(const unordered_multimap<_Key, _Tp, _Hash, _Pred, _Alloc> &)'] target=['void()', 'void(const allocator_type &)', 'void(const cxx14::tag<unordered_multimap<_Key, _Tp, _Hash, _Pred, _Alloc> > &)']
- `unordered_multiset::equal_range`（member）：reference=['std::pair<const_iterator, const_iterator>(const key_type &)', 'std::pair<iterator, iterator>(const key_type &)'] target=['cxx14::pair<const_iterator, const_iterator>(const key_type &)', 'cxx14::pair<iterator, iterator>(const key_type &)']
- `unordered_multiset::insert`（member）：reference=['iterator(const value_type &)', 'iterator(const_iterator,const value_type &)', 'iterator(const_iterator,value_type &&)'] target=['iterator(const cxx14::tag<value_type> &)', 'iterator(const value_type &)', 'iterator(const_iterator,const cxx14::tag<value_type> &)']
- `unordered_multiset::operator=`（member）：reference=['unordered_multiset<_Value, _Hash, _Pred, _Alloc> &(const unordered_multiset<_Value, _Hash, _Pred, _Alloc> &)', 'unordered_multiset<_Value, _Hash, _Pred, _Alloc> &(initializer_list<value_type>)', 'unordered_multiset<_Value, _Hash, _Pred, _Alloc> &(unordered_multiset<_Value, _Hash, _Pred, _Alloc> &&)'] target=['unordered_multiset<_Value, _Hash, _Pred, _Alloc> &(const cxx14::tag<unordered_multiset<_Value, _Hash, _Pred, _Alloc> > &)', 'unordered_multiset<_Value, _Hash, _Pred, _Alloc> &(const unordered_multiset<_Value, _Hash, _Pred, _Alloc> &)']
- `unordered_multiset::unordered_multiset`（member）：reference=['void()', 'void(const allocator_type &)', 'void(const unordered_multiset<_Value, _Hash, _Pred, _Alloc> &)'] target=['void()', 'void(const allocator_type &)', 'void(const cxx14::tag<unordered_multiset<_Value, _Hash, _Pred, _Alloc> > &)']
- `unordered_set::emplace`（function）：reference=['std::pair<iterator, bool>()'] target=['cxx14::pair<iterator, bool>()']
- `unordered_set::equal_range`（member）：reference=['std::pair<const_iterator, const_iterator>(const key_type &)', 'std::pair<iterator, iterator>(const key_type &)'] target=['cxx14::pair<const_iterator, const_iterator>(const key_type &)', 'cxx14::pair<iterator, iterator>(const key_type &)']
- `unordered_set::insert`（member）：reference=['iterator(const_iterator,const value_type &)', 'iterator(const_iterator,value_type &&)', 'std::pair<iterator, bool>(const value_type &)'] target=['cxx14::pair<iterator, bool>(const cxx14::tag<value_type> &)', 'cxx14::pair<iterator, bool>(const value_type &)', 'iterator(const_iterator,const cxx14::tag<value_type> &)']

## cstddef

### 未豁免缺失（顶层）（0）

（无）

### 未登记多余（顶层）（2）

- `ptrdiff_t`（alias）
- `size_t`（alias）

### 成员级差异（v1 仅报告，未纳入门禁）

- 缺失 0、多余 0、签名偏差 0（类继承/using 展开的完整比对见后续阶段）

## cstdint

### 未豁免缺失（顶层）（0）

（无）

### 未登记多余（顶层）（0）

（无）

### 成员级差异（v1 仅报告，未纳入门禁）

- 缺失 0、多余 0、签名偏差 0（类继承/using 展开的完整比对见后续阶段）

## error

### 未豁免缺失（顶层）（7）

- `get_terminate`（function）
- `get_unexpected`（function）
- `hash`（class）
- `set_unexpected`（function）
- `uncaught_exception`（function）
- `unexpected`（function）
- `unexpected_handler`（alias）

### 未登记多余（顶层）（13）

- `addressof`（function）
- `current_exception`（function）
- `errc`（class）
- `error_category`（class）
- `exception_ptr`（alias）
- `generic_category`（function）
- `make_exception_ptr`（function）
- `nested_exception`（class）
- `rethrow_exception`（function）
- `rethrow_if_nested`（function）
- `string`（alias）
- `system_category`（function）
- `throw_with_nested`（function）

### 成员级差异（v1 仅报告，未纳入门禁）

- 缺失 20、多余 96、签名偏差 3（类继承/using 展开的完整比对见后续阶段）

### 签名偏差（6）

- `error_code::error_code`（member）：reference=['void()', 'void(const error_code &)', 'void(int,const error_category &)'] target=['void()', 'void(int,const error_category &)']
- `error_condition::error_condition`（member）：reference=['void()', 'void(const error_condition &)', 'void(int,const error_category &)'] target=['void()', 'void(int,const error_category &)']
- `make_error_code`（function）：reference=['error_code(errc)'] target=['error_code(errc::_enum)']
- `make_error_condition`（function）：reference=['error_condition(errc)'] target=['error_condition(errc::_enum)']
- `operator<<`（function）：reference=['basic_ostream<_CharT, _Traits> &()'] target=['::std::basic_ostream<_CharT, _Traits> &()']
- `system_error::system_error`（member）：reference=['void(const system_error &)', 'void(error_code)', 'void(error_code,const char *)'] target=['void(error_code)', 'void(error_code,const char *)', 'void(error_code,const string &)']

## functional

### 未豁免缺失（顶层）（2）

- `first_argument_type`（alias）
- `second_argument_type`（alias）

### 未登记多余（顶层）（60）

- `addressof`（function）
- `binary_search`（function）
- `bit_and`（alias）
- `bit_or`（alias）
- `bit_xor`（alias）
- `copy`（function）
- `copy_backward`（function）
- `copy_n`（function）
- `count`（function）
- `count_if`（function）
- `destroy`（function）
- `destroy_n`（function）
- `divides`（alias）
- `equal`（function）
- `equal_range`（function）
- `equal_to`（alias）
- `fill`（function）
- `fill_n`（function）
- `find`（function）
- `find_if`（function）
- `greater`（alias）
- `greater_equal`（alias）
- `identity`（alias）
- `invoke`（alias）
- `is_reference_wrapper`（class）
- `iter_swap`（function）
- `less`（class）
- `less_equal`（alias）
- `lexicographical_compare`（function）
- `logical_and`（alias）
- `logical_not`（alias）
- `logical_or`（alias）
- `lower_bound`（function）
- `make_heap`（function）
- `make_pair`（function）
- `max`（function）
- `min`（function）
- `minus`（alias）
- `modulus`（alias）
- `multiplies`（alias）
- `negate`（alias）
- `not_equal_to`（alias）
- `operator<`（function）
- `operator<=`（function）
- `operator>`（function）
- `operator>=`（function）
- `pair`（class）
- `plus`（alias）
- `pop_heap`（function）
- `push_heap`（function）
- `result_of`（alias）
- `sort_heap`（function）
- `swap_ranges`（function）
- `type`（alias）
- `uninitialized_copy`（function）
- `uninitialized_copy_n`（function）
- `uninitialized_default_n`（function）
- `uninitialized_fill`（function）
- `uninitialized_fill_n`（function）
- `upper_bound`（function）

### 成员级差异（v1 仅报告，未纳入门禁）

- 缺失 3、多余 22、签名偏差 2（类继承/using 展开的完整比对见后续阶段）

### 签名偏差（9）

- `bind`（function）：reference=['typename _Bind_helper<__is_socketlike<_Func>::value, _Func, _BoundArgs...>::type()', 'typename _Bindres_helper<_Result, _Func, _BoundArgs...>::type()'] target=['_Bind<typename _Maybe_wrap_member_pointer<typename decay<_Func>::type>::type ()>()', '_Bind<typename _Maybe_wrap_member_pointer<typename decay<_Func>::type>::type (typename decay<const _B0 &>::type)>()', '_Bind<typename _Maybe_wrap_member_pointer<typename decay<_Func>::type>::type (typename decay<const _B0 &>::type, typename decay<const _B1 &>::type)>()']
- `cref`（function）：reference=['reference_wrapper<const _Tp>()', 'void()'] target=['reference_wrapper<const _Tp>()']
- `hash::operator()`（member）：reference=['size_t(bool)', 'size_t(char)', 'size_t(char16_t)'] target=['::std::size_t(_Tp)', '::std::size_t(bool)', '::std::size_t(char)']
- `mem_fn`（function）：reference=['_Mem_fn<_Tp _Class::*>()'] target=['detail::functional::_Mem_fn<_Tp _Class::*>()']
- `operator()`（function）：reference=['_CVArg &&()', '_Result()', '_Safe_tuple_element_t<(is_placeholder<_Arg>::value - 1), _Tuple> &&()'] target=['_Result()', 'typename _Bind_result_of<_Functor, _B0, typelist<_A1, null_type> >::type()', 'typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, null_type> > >::type()']
- `operator=`（function）：reference=['_Requires<_Callable<_Functor>, function<_Res (_ArgTypes...)> &>()', 'function<_Res (_ArgTypes...)> &()'] target=['typename enable_if<detail::functional::__is_lvalue_callable_0<_Functor, _Res>::value, function<_Res ()> &>::type()', 'typename enable_if<detail::functional::__is_lvalue_callable_1<_Functor, _Res, _A1>::value, function<_Res (_A1)> &>::type()', 'typename enable_if<detail::functional::__is_lvalue_callable_2<_Functor, _Res, _A1, _A2>::value, function<_Res (_A1, _A2)> &>::type()']
- `ref`（function）：reference=['reference_wrapper<_Tp>()', 'void()'] target=['reference_wrapper<_Tp>()']
- `reference_wrapper::operator()`（function）：reference=['typename __invoke_result<_Tp &, _Args...>::type()'] target=['typename detail::functional::_Refwrap_result<typename remove_cv<_Tp>::type, _A1>::type()']
- `target`（function）：reference=['_Functor *()', 'const _Functor *()'] target=['_Tp *()', 'const _Tp *()']

## iterator

### 未豁免缺失（顶层）（1）

- `iterator`（class）

### 未登记多余（顶层）（16）

- `addressof`（function）
- `begin`（function）
- `cbegin`（function）
- `cend`（function）
- `crbegin`（function）
- `crend`（function）
- `end`（function）
- `istreambuf_iterator`（class）
- `iterator_category_t`（class）
- `normalize_iterator_category`（function）
- `normalize_iterator_tag`（class）
- `ostreambuf_iterator`（class）
- `ptrdiff_t`（alias）
- `rbegin`（function）
- `rend`（function）
- `size_t`（alias）

### 成员级差异（v1 仅报告，未纳入门禁）

- 缺失 10、多余 61、签名偏差 5（类继承/using 展开的完整比对见后续阶段）

### 签名偏差（9）

- `back_insert_iterator::operator=`（member）：reference=['back_insert_iterator<_Container> &(const typename _Container::value_type &)', 'back_insert_iterator<_Container> &(typename _Container::value_type &&)'] target=['back_insert_iterator<_Container> &(const cxx14::tag<typename _Container::value_type> &)', 'back_insert_iterator<_Container> &(const typename _Container::value_type &)']
- `front_insert_iterator::operator=`（member）：reference=['front_insert_iterator<_Container> &(const typename _Container::value_type &)', 'front_insert_iterator<_Container> &(typename _Container::value_type &&)'] target=['front_insert_iterator<_Container> &(const cxx14::tag<typename _Container::value_type> &)', 'front_insert_iterator<_Container> &(const typename _Container::value_type &)']
- `insert_iterator::insert_iterator`（member）：reference=['void(_Container &,_Iter)'] target=['void(_Container &,typename _Container::iterator)']
- `insert_iterator::operator=`（member）：reference=['insert_iterator<_Container> &(const typename _Container::value_type &)', 'insert_iterator<_Container> &(typename _Container::value_type &&)'] target=['insert_iterator<_Container> &(const cxx14::tag<typename _Container::value_type> &)', 'insert_iterator<_Container> &(const typename _Container::value_type &)']
- `next`（function）：reference=['_InputIterator()'] target=['_ForwardIterator()']
- `operator!=`（function）：reference=['bool()', 'bool(const istream_iterator<_Tp, _CharT, _Traits, _Dist> &,const istream_iterator<_Tp, _CharT, _Traits, _Dist> &)'] target=['bool()']
- `operator-`（function）：reference=['decltype(__x.base() - __y.base())()', 'decltype(__y.base() - __x.base())()'] target=['typename move_iterator<_Iterator>::difference_type()', 'typename move_iterator<_IteratorL>::difference_type()', 'typename reverse_iterator<_Iterator>::difference_type()']
- `operator==`（function）：reference=['bool()', 'bool(const istream_iterator<_Tp, _CharT, _Traits, _Dist> &,const istream_iterator<_Tp, _CharT, _Traits, _Dist> &)'] target=['bool()']
- `ostream_iterator::operator=`（member）：reference=['ostream_iterator<_Tp, _CharT, _Traits> &(const _Tp &)', 'ostream_iterator<_Tp, _CharT, _Traits> &(const ostream_iterator<_Tp, _CharT, _Traits> &)'] target=['ostream_iterator<_Tp, _CharT, _Traits> &(const _Tp &)']

## memory

### 未豁免缺失（顶层）（32）

- `allocator_type`（alias）
- `char_traits`（class）
- `const_pointer`（alias）
- `const_void_pointer`（alias）
- `construct`（function）
- `difference_type`（alias）
- `element_type`（alias）
- `get_temporary_buffer`（function）
- `is_always_equal`（alias）
- `is_permutation`（function）
- `istreambuf_iterator`（class）
- `mismatch`（function）
- `move`（function）
- `move_backward`（function）
- `ostreambuf_iterator`（class）
- `pointer`（alias）
- `preferred`（enumerator）
- `propagate_on_container_copy_assignment`（alias）
- `propagate_on_container_move_assignment`（alias）
- `propagate_on_container_swap`（alias）
- `raw_storage_iterator`（class）
- `rebind`（alias）
- `rebind_alloc`（alias）
- `rebind_traits`（alias）
- `relaxed`（enumerator）
- `return_temporary_buffer`（function）
- `search`（function）
- `size_type`（alias）
- `strict`（enumerator）
- `swap`（alias）
- `value_type`（alias）
- `void_pointer`（alias）

### 未登记多余（顶层）（49）

- `addressof`（function）
- `allocator_arg`（alias）
- `allocator_arg_t`（alias）
- `argument_type`（alias）
- `binary_search`（function）
- `bit_and`（alias）
- `bit_or`（alias）
- `bit_xor`（alias）
- `copy_n`（function）
- `count`（function）
- `count_if`（function）
- `default_delete`（alias）
- `destroy_n`（function）
- `divides`（alias）
- `equal_range`（function）
- `equal_to`（alias）
- `find`（function）
- `find_if`（function）
- `greater`（alias）
- `greater_equal`（alias）
- `hash`（class）
- `identity`（alias）
- `less_equal`（alias）
- `logical_and`（alias）
- `logical_not`（alias）
- `logical_or`（alias）
- `make_heap`（function）
- `make_pair`（function）
- `make_unique`（alias）
- `minus`（alias）
- `modulus`（alias）
- `multiplies`（alias）
- `negate`（alias）
- `new_allocator`（alias）
- `not_equal_to`（alias）
- `operator<`（function）
- `operator<=`（function）
- `operator>`（function）
- `operator>=`（function）
- `pair`（class）
- `plus`（alias）
- `pop_heap`（function）
- `push_heap`（function）
- `reference_wrapper`（class）
- `result_type`（alias）
- `sort_heap`（function）
- `uninitialized_default_n`（function）
- `upper_bound`（function）
- `uses_allocator`（alias）

### 成员级差异（v1 仅报告，未纳入门禁）

- 缺失 35、多余 21、签名偏差 0（类继承/using 展开的完整比对见后续阶段）

### 签名偏差（5）

- `copy`（function）：reference=['_OI()'] target=['_OutputIterator()']
- `copy_backward`（function）：reference=['_BI2()'] target=['_BidirectionalIterator2()']
- `fill_n`（function）：reference=['_OI()'] target=['_OutputIterator()']
- `operator!=`（function）：reference=['bool()', 'bool(const allocator<_Tp> &,const allocator<_Tp> &)'] target=['bool()']
- `operator==`（function）：reference=['bool()', 'bool(const allocator<_Tp> &,const allocator<_Tp> &)'] target=['bool()']

## move

### 未豁免缺失（顶层）（0）

（无）

### 未登记多余（顶层）（0）

（无）

### 成员级差异（v1 仅报告，未纳入门禁）

- 缺失 0、多余 0、签名偏差 0（类继承/using 展开的完整比对见后续阶段）

## smart_ptr

### 未豁免缺失（顶层）（7）

- `atomic_compare_exchange_strong_explicit`（function）
- `atomic_compare_exchange_weak_explicit`（function）
- `atomic_exchange_explicit`（function）
- `atomic_load_explicit`（function）
- `atomic_store_explicit`（function）
- `auto_ptr`（class）
- `operator()`（function）

### 未登记多余（顶层）（65）

- `addressof`（function）
- `allocator`（alias）
- `allocator_traits`（alias）
- `argument_type`（alias）
- `binary_function`（class）
- `binary_search`（function）
- `bit_and`（alias）
- `bit_or`（alias）
- `bit_xor`（alias）
- `copy`（function）
- `copy_backward`（function）
- `copy_n`（function）
- `count`（function）
- `count_if`（function）
- `destroy`（function）
- `destroy_n`（function）
- `divides`（alias）
- `equal`（function）
- `equal_range`（function）
- `equal_to`（alias）
- `fill`（function）
- `fill_n`（function）
- `find`（function）
- `find_if`（function）
- `get`（function）
- `greater`（alias）
- `greater_equal`（alias）
- `hash`（class）
- `identity`（alias）
- `iter_swap`（function）
- `less`（class）
- `less_equal`（alias）
- `lexicographical_compare`（function）
- `logical_and`（alias）
- `logical_not`（alias）
- `logical_or`（alias）
- `lower_bound`（function）
- `make_heap`（function）
- `make_pair`（function）
- `max`（function）
- `min`（function）
- `minus`（alias）
- `modulus`（alias）
- `multiplies`（alias）
- `negate`（alias）
- `not_equal_to`（alias）
- `nullptr_t`（alias）
- `pair`（class）
- `plus`（alias）
- `pointer_traits`（alias）
- `pop_heap`（function）
- `push_heap`（function）
- `reference_wrapper`（class）
- `result_type`（alias）
- `size_t`（alias）
- `sort_heap`（function）
- `swap_ranges`（function）
- `type`（alias）
- `uninitialized_copy`（function）
- `uninitialized_copy_n`（function）
- `uninitialized_default_n`（function）
- `uninitialized_fill`（function）
- `uninitialized_fill_n`（function）
- `upper_bound`（function）
- `value`（enumerator）

### 成员级差异（v1 仅报告，未纳入门禁）

- 缺失 21、多余 27、签名偏差 10（类继承/using 展开的完整比对见后续阶段）

### 签名偏差（14）

- `allocate_shared`（function）：reference=['shared_ptr<_NonArray<_Tp>>()', 'shared_ptr<_NonArray<_Yp>>()'] target=['shared_ptr<_Tp1>()', 'shared_ptr<_Tp>()', 'typename cxx14::enable_if<cxx14::detail::smart_ptr::_Hunt_is_ref_wrapper<_A1>::value == false && !cxx14::is_function<_A1>::value && !cxx14::is_array<_A1>::value && !cxx14::is_constructible<_Tp, const _A1 &>::value, shared_ptr<_Tp> >::type()']
- `make_shared`（function）：reference=['shared_ptr<_NonArray<_Tp>>()', 'shared_ptr<_NonArray<_Yp>>()'] target=['shared_ptr<_Tp>()', 'typename cxx14::enable_if<cxx14::detail::smart_ptr::_Hunt_is_ref_wrapper<_A1>::value == false && !cxx14::is_function<_A1>::value && !cxx14::is_array<_A1>::value && !cxx14::is_constructible<_Tp, const _A1 &>::value, shared_ptr<_Tp> >::type()']
- `make_unique`（function）：reference=['__detail::__invalid_make_unique_t<_Tp>()', '__detail::__unique_ptr_array_t<_Tp>()', '__detail::__unique_ptr_t<_Tp>()'] target=['cxx14::rvalue<typename _MakeUniq<_Tp>::__array>()', 'cxx14::rvalue<typename _MakeUniq<_Tp>::__single_object>()', 'typename _MakeUniq<_Tp>::__invalid_type()']
- `operator=`（function）：reference=['typename enable_if<__and_<__safe_conversion_up<_Up, _Ep>, is_assignable<deleter_type &, _Ep &&>>::value, unique_ptr<_Tp[], _Dp> &>::type()'] target=['typename enable_if<__and_<__safe_conversion_up<_Up, _Ep>, is_convertible<_Ep, deleter_type> >::value, unique_ptr<_Tp[], _Dp> &>::type()']
- `shared_ptr::operator=`（function）：reference=['_Assignable<auto_ptr<_Yp>>()', '_Assignable<const shared_ptr<_Yp> &>()', '_Assignable<shared_ptr<_Yp>>()'] target=['shared_ptr<_Tp> &()']
- `shared_ptr::operator=`（member）：reference=['__shared_ptr<_Tp, _Lp> &(__shared_ptr<_Tp, _Lp> &&)', '__shared_ptr<_Tp, _Lp> &(const __shared_ptr<_Tp, _Lp> &)', 'shared_ptr<_Tp> &(const shared_ptr<_Tp> &)'] target=['__shared_ptr<_Tp, _Lp> &(const cxx14::tag<__shared_ptr<_Tp, _Lp> > &)', 'shared_ptr<_Tp> &(const cxx14::tag<shared_ptr<_Tp> > &)']
- `shared_ptr::shared_ptr`（member）：reference=['void()', 'void(const shared_ptr<_Tp> &)', 'void(nullptr_t)'] target=['void()', 'void(const cxx14::tag<shared_ptr<_Tp> > &)', 'void(nullptr_t)']
- `unique_ptr::get_deleter`（member）：reference=['const deleter_type &()', 'deleter_type &()'] target=['typename add_lvalue_reference<deleter_type>::type()', 'typename unique_ptr_detail::_Const_deleter_ref<deleter_type>::type()']
- `unique_ptr::operator=`（function）：reference=['typename enable_if<__and_<__safe_conversion_up<_Up, _Ep>, is_assignable<deleter_type &, _Ep &&>>::value, unique_ptr<_Tp, _Dp> &>::type()'] target=['typename enable_if<__and_<__safe_conversion_up<_Up, _Ep>, is_convertible<_Ep, deleter_type> >::value, unique_ptr<_Tp, _Dp> &>::type()']
- `unique_ptr::operator=`（member）：reference=['unique_ptr<_Tp, _Dp> &(const unique_ptr<_Tp, _Dp> &)', 'unique_ptr<_Tp, _Dp> &(nullptr_t)', 'unique_ptr<_Tp, _Dp> &(unique_ptr<_Tp, _Dp> &&)'] target=['unique_ptr<_Tp, _Dp> &(const cxx14::tag<unique_ptr<_Tp, _Dp> > &)', 'unique_ptr<_Tp, _Dp> &(nullptr_t)']
- `unique_ptr::unique_ptr`（member）：reference=['void(const unique_ptr<_Tp, _Dp> &)', 'void(unique_ptr<_Tp, _Dp> &&)'] target=['void()', 'void(const cxx14::tag<unique_ptr<_Tp, _Dp> > &)', 'void(pointer)']
- `weak_ptr::operator=`（function）：reference=['_Assignable<const shared_ptr<_Yp> &>()', '_Assignable<const weak_ptr<_Yp> &>()', '_Assignable<weak_ptr<_Yp>>()'] target=['weak_ptr<_Tp> &()']
- `weak_ptr::operator=`（member）：reference=['__weak_ptr<_Tp, _Lp> &(__weak_ptr<_Tp, _Lp> &&)', '__weak_ptr<_Tp, _Lp> &(const __weak_ptr<_Tp, _Lp> &)', 'weak_ptr<_Tp> &(const weak_ptr<_Tp> &)'] target=['__weak_ptr<_Tp, _Lp> &(const cxx14::tag<__weak_ptr<_Tp, _Lp> > &)', 'weak_ptr<_Tp> &(const cxx14::tag<weak_ptr<_Tp> > &)']
- `weak_ptr::weak_ptr`（member）：reference=['void()', 'void(const weak_ptr<_Tp> &)', 'void(weak_ptr<_Tp> &&)'] target=['void()', 'void(const cxx14::tag<weak_ptr<_Tp> > &)']

## tuple

### 未豁免缺失（顶层）（3）

- `array`（class）
- `complex`（class）
- `tuple`（function）

### 未登记多余（顶层）（55）

- `addressof`（function）
- `argument_type`（alias）
- `binary_search`（function）
- `bit_and`（alias）
- `bit_or`（alias）
- `bit_xor`（alias）
- `copy`（function）
- `copy_backward`（function）
- `copy_n`（function）
- `count`（function）
- `count_if`（function）
- `destroy`（function）
- `destroy_n`（function）
- `divides`（alias）
- `equal`（function）
- `equal_range`（function）
- `equal_to`（alias）
- `fill`（function）
- `fill_n`（function）
- `find`（function）
- `find_if`（function）
- `greater`（alias）
- `greater_equal`（alias）
- `hash`（class）
- `identity`（alias）
- `ignore`（variable）
- `iter_swap`（function）
- `less_equal`（alias）
- `lexicographical_compare`（function）
- `logical_and`（alias）
- `logical_not`（alias）
- `logical_or`（alias）
- `lower_bound`（function）
- `make_heap`（function）
- `max`（function）
- `min`（function）
- `minus`（alias）
- `modulus`（alias）
- `multiplies`（alias）
- `negate`（alias）
- `not_equal_to`（alias）
- `plus`（alias）
- `pop_heap`（function）
- `push_heap`（function）
- `reference_wrapper`（class）
- `result_type`（alias）
- `sort_heap`（function）
- `swap_ranges`（function）
- `tuple_element_index_out_of_bounds_1575`（alias）
- `uninitialized_copy`（function）
- `uninitialized_copy_n`（function）
- `uninitialized_default_n`（function）
- `uninitialized_fill`（function）
- `uninitialized_fill_n`（function）
- `upper_bound`（function）

### 成员级差异（v1 仅报告，未纳入门禁）

- 缺失 0、多余 1、签名偏差 7（类继承/using 展开的完整比对见后续阶段）

### 签名偏差（20）

- `forward_as_tuple`（function）：reference=['tuple<_Elements &&...>()'] target=['tuple<>()', 'tuple<_T0 &, _T1 &, _T2 &, _T3 &, _T4 &, _T5 &, _T6 &, _T7 &>()', 'tuple<_T0 &, _T1 &, _T2 &, _T3 &, _T4 &, _T5 &, _T6 &>()']
- `get`（function）：reference=['_Tp &&()', '_Tp &()', '__enable_if_t<(__i >= sizeof...(_Elements))>()'] target=['typename detail::__tuple_get_enable<typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type, _Tp, typename detail::tuple_cref<_Tp>::type>::type()', 'typename detail::__tuple_get_enable<typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type, _Tp, typename detail::tuple_ref<_Tp>::type>::type()', 'typename detail::tuple_cref<typename tuple_element<__i, tuple<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7> >::type>::type()']
- `make_pair`（function）：reference=['pair<typename __decay_and_strip<_T1>::__type, typename __decay_and_strip<_T2>::__type>()'] target=['pair<typename detail::__pair_decay_and_strip<_T1>::__type, typename detail::__pair_decay_and_strip<_T2>::__type>()']
- `make_tuple`（function）：reference=['tuple<typename __decay_and_strip<_Elements>::__type...>()'] target=['tuple<>()', 'tuple<typename detail::__decay_and_strip<_M0>::__type, typename detail::__decay_and_strip<_M1>::__type, typename detail::__decay_and_strip<_M2>::__type, typename detail::__decay_and_strip<_M3>::__type, typename detail::__decay_and_strip<_M4>::__type, typename detail::__decay_and_strip<_M5>::__type, typename detail::__decay_and_strip<_M6>::__type, typename detail::__decay_and_strip<_M7>::__type>()', 'tuple<typename detail::__decay_and_strip<_M0>::__type, typename detail::__decay_and_strip<_M1>::__type, typename detail::__decay_and_strip<_M2>::__type, typename detail::__decay_and_strip<_M3>::__type, typename detail::__decay_and_strip<_M4>::__type, typename detail::__decay_and_strip<_M5>::__type, typename detail::__decay_and_strip<_M6>::__type>()']
- `operator!=`（function）：reference=['bool()'] target=['bool()', 'typename cxx14::enable_if<detail::__tuple_compare_arity<_Tp0, _Tp1, _Tp2, _Tp3, _Tp4, _Tp5, _Tp6, _Tp7, _Up0, _Up1, _Up2, _Up3, _Up4, _Up5, _Up6, _Up7>::value, bool>::type()']
- `operator<`（function）：reference=['bool()'] target=['bool()', 'typename cxx14::enable_if<detail::__tuple_compare_arity<_Tp0, _Tp1, _Tp2, _Tp3, _Tp4, _Tp5, _Tp6, _Tp7, _Up0, _Up1, _Up2, _Up3, _Up4, _Up5, _Up6, _Up7>::value, bool>::type()']
- `operator<=`（function）：reference=['bool()'] target=['bool()', 'typename cxx14::enable_if<detail::__tuple_compare_arity<_Tp0, _Tp1, _Tp2, _Tp3, _Tp4, _Tp5, _Tp6, _Tp7, _Up0, _Up1, _Up2, _Up3, _Up4, _Up5, _Up6, _Up7>::value, bool>::type()']
- `operator=`（function）：reference=['__enable_if_t<__assignable<_U1, _U2>(), tuple<_T1, _T2> &>()', '__enable_if_t<__assignable<const _U1 &, const _U2 &>(), tuple<_T1, _T2> &>()'] target=['_Tuple_impl<_Idx, typelist<_T0, null_type> > &()', '_Tuple_impl<_Idx, typelist<_T0, typelist<_T1, null_type> > > &()', '_Tuple_impl<_Idx, typelist<_T0, typelist<_T1, typelist<_T2, null_type> > > > &()']
- `operator==`（function）：reference=['bool()'] target=['bool()', 'typename cxx14::enable_if<detail::__tuple_compare_arity<_Tp0, _Tp1, _Tp2, _Tp3, _Tp4, _Tp5, _Tp6, _Tp7, _Up0, _Up1, _Up2, _Up3, _Up4, _Up5, _Up6, _Up7>::value, bool>::type()']
- `operator>`（function）：reference=['bool()'] target=['bool()', 'typename cxx14::enable_if<detail::__tuple_compare_arity<_Tp0, _Tp1, _Tp2, _Tp3, _Tp4, _Tp5, _Tp6, _Tp7, _Up0, _Up1, _Up2, _Up3, _Up4, _Up5, _Up6, _Up7>::value, bool>::type()']
- `operator>=`（function）：reference=['bool()'] target=['bool()', 'typename cxx14::enable_if<detail::__tuple_compare_arity<_Tp0, _Tp1, _Tp2, _Tp3, _Tp4, _Tp5, _Tp6, _Tp7, _Up0, _Up1, _Up2, _Up3, _Up4, _Up5, _Up6, _Up7>::value, bool>::type()']
- `pair::operator=`（function）：reference=['typename enable_if<__and_<is_assignable<_T1 &, _U1 &&>, is_assignable<_T2 &, _U2 &&>>::value, pair<_T1, _T2> &>::type()', 'typename enable_if<__and_<is_assignable<_T1 &, const _U1 &>, is_assignable<_T2 &, const _U2 &>>::value, pair<_T1, _T2> &>::type()'] target=['typename enable_if<detail::__pair_assignable_from<_T1, _U1>::value && detail::__pair_assignable_from<_T2, _U2>::value, pair<_T1, _T2> &>::type()']
- `pair::operator=`（member）：reference=['pair<_T1, _T2> &(__conditional_t<__and_<is_copy_assignable<_T1>, is_copy_assignable<_T2>>::value, const pair<_T1, _T2> &, const __nonesuch &>)', 'pair<_T1, _T2> &(__conditional_t<__and_<is_move_assignable<_T1>, is_move_assignable<_T2>>::value, pair<_T1, _T2> &&, __nonesuch &&>)'] target=['pair<_T1, _T2> &(typename conditional<detail::__pair_assignable<_T1>::value && detail::__pair_assignable<_T2>::value, const pair<_T1, _T2> &, pair<_T1, _T2> &>::type)', 'pair<_T1, _T2> &(typename conditional<detail::__pair_tag_assign_ok<_T1>::value && detail::__pair_tag_assign_ok<_T2>::value, const tag<pair<_T1, _T2> > &, detail::__pair_unusable &>::type)']
- `pair::pair`（member）：reference=['void(const pair<_T1, _T2> &)', 'void(pair<_T1, _T2> &&)'] target=['void()', 'void(typename conditional<detail::__pair_constructible<_T1>::value && detail::__pair_constructible<_T2>::value, const pair<_T1, _T2> &, pair<_T1, _T2> &>::type)', 'void(typename conditional<detail::__pair_tag_ctor_ok<_T1>::value && detail::__pair_tag_ctor_ok<_T2>::value, const tag<pair<_T1, _T2> > &, detail::__pair_unusable &>::type)']
- `tie`（function）：reference=['tuple<_Elements &...>()'] target=['tuple<>()', 'tuple<_T0 &, _T1 &, _T2 &, _T3 &, _T4 &, _T5 &, _T6 &, _T7 &>()', 'tuple<_T0 &, _T1 &, _T2 &, _T3 &, _T4 &, _T5 &, _T6 &>()']
- `tuple::operator=`（function）：reference=['__enable_if_t<__assignable<_UElements...>(), tuple<_Elements...> &>()', '__enable_if_t<__assignable<const _UElements &...>(), tuple<_Elements...> &>()'] target=['typename cxx14::enable_if<detail::tuple_arity<_T0, _T1>::value == 2 && detail::tuple_arity<_U1, _U2>::value == 2 && detail::__tuple_assignable_list<typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type, typename detail::tuple_types<_U1, _U2>::type>::value, tuple<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7> &>::type()', 'typename cxx14::enable_if<detail::tuple_arity<_T0, _T1>::value == 2 && detail::tuple_arity<_U1, _U2>::value == 2 && detail::__tuple_tag_assignable_list<typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type, typename detail::tuple_types<_U1, _U2>::type>::value, tuple<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7> &>::type()', 'typename cxx14::enable_if<detail::tuple_arity<_U0, _U1, _U2, _U3, _U4, _U5, _U6, _U7>::value == detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value && detail::__tuple_assignable_list<typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type, typename detail::tuple_types<_U0, _U1, _U2, _U3, _U4, _U5, _U6, _U7>::type>::value, tuple<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7> &>::type()']
- `tuple::operator=`（member）：reference=['tuple<_Elements...> &(__conditional_t<__assignable<_Elements...>(), tuple<_Elements...> &&, __nonesuch &&>)', 'tuple<_Elements...> &(__conditional_t<__assignable<const _Elements &...>(), const tuple<_Elements...> &, const __nonesuch &>)'] target=['tuple<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7> &(const tag<tuple<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7> > &)', 'tuple<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7> &(const tuple<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7> &)']
- `tuple::swap`（member）：reference=['void(tuple<> &)', 'void(tuple<_Elements...> &)'] target=['void(tuple<> &)', 'void(tuple<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7> &)']
- `tuple::tuple`（member）：reference=['void()', 'void(const tuple<_Elements...> &)', 'void(tuple<_Elements...> &&)'] target=['void()', 'void(const tag<tuple<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7> > &)', 'void(typename detail::tuple_param<_T0>::type)']
- `tuple_cat`（function）：reference=['typename __tuple_cat_result<_Tpls...>::__type()'] target=['tuple<>()', 'tuple<>(const tuple<> &)', 'tuple<>(const tuple<> &,const tuple<> &)']

## type_traits

### 未豁免缺失（顶层）（30）

- `add_const_t`（alias）
- `add_cv_t`（alias）
- `add_lvalue_reference_t`（alias）
- `add_pointer_t`（alias）
- `add_rvalue_reference_t`（alias）
- `add_volatile_t`（alias）
- `aligned_storage_t`（alias）
- `aligned_union_t`（alias）
- `common_type_t`（alias）
- `conditional_t`（alias）
- `decay_t`（alias）
- `enable_if_t`（alias）
- `is_final`（class）
- `is_literal_type`（class）
- `is_null_pointer`（class）
- `is_pod`（class）
- `make_signed_t`（alias）
- `make_unsigned_t`（alias）
- `reference_wrapper`（class）
- `remove_all_extents_t`（alias）
- `remove_const_t`（alias）
- `remove_cv_t`（alias）
- `remove_extent_t`（alias）
- `remove_pointer_t`（alias）
- `remove_reference_t`（alias）
- `remove_volatile_t`（alias）
- `result_of`（class）
- `result_of_t`（alias）
- `swap`（function）
- `underlying_type_t`（alias）

### 未登记多余（顶层）（6）

- `constructible1_expr_id`（class）
- `constructible1_same_source`（class）
- `constructible_ref_probe`（class）
- `copy_construct_probe`（class）
- `is_base_of_access_agnostic`（class）
- `none`（alias）

### 成员级差异（v1 仅报告，未纳入门禁）

- 缺失 14、多余 99、签名偏差 0（类继承/using 展开的完整比对见后续阶段）

### 签名偏差（1）

- `declval`（function）：reference=['decltype(__declval<_Tp>(0))()'] target=['typename detail::declval_result<T>::type()']

## typeindex

### 未豁免缺失（顶层）（0）

（无）

### 未登记多余（顶层）（61）

- `addressof`（function）
- `argument_type`（alias）
- `binary_search`（function）
- `bit_and`（alias）
- `bit_or`（alias）
- `bit_xor`（alias）
- `copy`（function）
- `copy_backward`（function）
- `copy_n`（function）
- `count`（function）
- `count_if`（function）
- `destroy`（function）
- `destroy_n`（function）
- `divides`（alias）
- `equal`（function）
- `equal_range`（function）
- `equal_to`（alias）
- `fill`（function）
- `fill_n`（function）
- `find`（function）
- `find_if`（function）
- `greater`（alias）
- `greater_equal`（alias）
- `identity`（alias）
- `iter_swap`（function）
- `less_equal`（alias）
- `lexicographical_compare`（function）
- `logical_and`（alias）
- `logical_not`（alias）
- `logical_or`（alias）
- `lower_bound`（function）
- `make_heap`（function）
- `make_pair`（function）
- `max`（function）
- `min`（function）
- `minus`（alias）
- `modulus`（alias）
- `multiplies`（alias）
- `negate`（alias）
- `not_equal_to`（alias）
- `operator!=`（function）
- `operator<`（function）
- `operator<=`（function）
- `operator==`（function）
- `operator>`（function）
- `operator>=`（function）
- `pair`（class）
- `plus`（alias）
- `pop_heap`（function）
- `push_heap`（function）
- `reference_wrapper`（class）
- `result_type`（alias）
- `sort_heap`（function）
- `swap_ranges`（function）
- `type`（alias）
- `uninitialized_copy`（function）
- `uninitialized_copy_n`（function）
- `uninitialized_default_n`（function）
- `uninitialized_fill`（function）
- `uninitialized_fill_n`（function）
- `upper_bound`（function）

### 成员级差异（v1 仅报告，未纳入门禁）

- 缺失 0、多余 9、签名偏差 3（类继承/using 展开的完整比对见后续阶段）

### 签名偏差（3）

- `hash::operator()`（member）：reference=['size_t(const type_index &)'] target=['::std::size_t(_Tp)', '::std::size_t(bool)', '::std::size_t(char)']
- `type_index::hash_code`（member）：reference=['size_t()'] target=['::std::size_t()']
- `type_index::type_index`（member）：reference=['void(const type_info &)'] target=['void(const ::std::type_info &)']

## utility

### 未豁免缺失（顶层）（11）

- `array`（class）
- `complex`（class）
- `exchange`（function）
- `forward`（function）
- `ignore`（variable）
- `move`（function）
- `move_if_noexcept`（function）
- `tuple`（class）
- `tuple_element`（class）
- `tuple_element_t`（alias）
- `tuple_size`（class）

### 未登记多余（顶层）（53）

- `argument_type`（alias）
- `binary_search`（function）
- `bit_and`（alias）
- `bit_or`（alias）
- `bit_xor`（alias）
- `copy`（function）
- `copy_backward`（function）
- `copy_n`（function）
- `count`（function）
- `count_if`（function）
- `destroy`（function）
- `destroy_n`（function）
- `divides`（alias）
- `equal`（function）
- `equal_range`（function）
- `equal_to`（alias）
- `fill`（function）
- `fill_n`（function）
- `find`（function）
- `find_if`（function）
- `greater`（alias）
- `greater_equal`（alias）
- `hash`（class）
- `identity`（alias）
- `iter_swap`（function）
- `less_equal`（alias）
- `lexicographical_compare`（function）
- `logical_and`（alias）
- `logical_not`（alias）
- `logical_or`（alias）
- `lower_bound`（function）
- `make_heap`（function）
- `max`（function）
- `min`（function）
- `minus`（alias）
- `modulus`（alias）
- `multiplies`（alias）
- `negate`（alias）
- `not_equal_to`（alias）
- `plus`（alias）
- `pop_heap`（function）
- `push_heap`（function）
- `reference_wrapper`（class）
- `result_type`（alias）
- `seq_at`（class）
- `sort_heap`（function）
- `swap_ranges`（function）
- `uninitialized_copy`（function）
- `uninitialized_copy_n`（function）
- `uninitialized_default_n`（function）
- `uninitialized_fill`（function）
- `uninitialized_fill_n`（function）
- `upper_bound`（function）

### 成员级差异（v1 仅报告，未纳入门禁）

- 缺失 1、多余 8、签名偏差 3（类继承/using 展开的完整比对见后续阶段）

### 签名偏差（7）

- `addressof`（function）：reference=['_Tp *()', 'const _Tp *()'] target=['_Tp *()']
- `get`（function）：reference=['_Tp &&()', '_Tp &()', '__tuple_element_t<__i, tuple<_Elements...>> &&()'] target=['tag<typename tuple_element<_Int, pair<_Tp1, _Tp2> >::type>()', 'typename detail::__pair_lref<typename tuple_element<_Int, pair<_Tp1, _Tp2> >::type>::type()', 'typename detail::__pair_param<typename tuple_element<_Int, pair<_Tp1, _Tp2> >::type>::type()']
- `make_pair`（function）：reference=['pair<typename __decay_and_strip<_T1>::__type, typename __decay_and_strip<_T2>::__type>()'] target=['pair<typename detail::__pair_decay_and_strip<_T1>::__type, typename detail::__pair_decay_and_strip<_T2>::__type>()']
- `pair::operator=`（function）：reference=['typename enable_if<__and_<is_assignable<_T1 &, _U1 &&>, is_assignable<_T2 &, _U2 &&>>::value, pair<_T1, _T2> &>::type()', 'typename enable_if<__and_<is_assignable<_T1 &, const _U1 &>, is_assignable<_T2 &, const _U2 &>>::value, pair<_T1, _T2> &>::type()'] target=['typename enable_if<detail::__pair_assignable_from<_T1, _U1>::value && detail::__pair_assignable_from<_T2, _U2>::value, pair<_T1, _T2> &>::type()']
- `pair::operator=`（member）：reference=['pair<_T1, _T2> &(__conditional_t<__and_<is_copy_assignable<_T1>, is_copy_assignable<_T2>>::value, const pair<_T1, _T2> &, const __nonesuch &>)', 'pair<_T1, _T2> &(__conditional_t<__and_<is_move_assignable<_T1>, is_move_assignable<_T2>>::value, pair<_T1, _T2> &&, __nonesuch &&>)'] target=['pair<_T1, _T2> &(typename conditional<detail::__pair_assignable<_T1>::value && detail::__pair_assignable<_T2>::value, const pair<_T1, _T2> &, pair<_T1, _T2> &>::type)', 'pair<_T1, _T2> &(typename conditional<detail::__pair_tag_assign_ok<_T1>::value && detail::__pair_tag_assign_ok<_T2>::value, const tag<pair<_T1, _T2> > &, detail::__pair_unusable &>::type)']
- `pair::pair`（member）：reference=['void(const pair<_T1, _T2> &)', 'void(pair<_T1, _T2> &&)'] target=['void()', 'void(typename conditional<detail::__pair_constructible<_T1>::value && detail::__pair_constructible<_T2>::value, const pair<_T1, _T2> &, pair<_T1, _T2> &>::type)', 'void(typename conditional<detail::__pair_tag_ctor_ok<_T1>::value && detail::__pair_tag_ctor_ok<_T2>::value, const tag<pair<_T1, _T2> > &, detail::__pair_unusable &>::type)']
- `swap`（function）：reference=['typename enable_if<__and_<__not_<__is_tuple_like<_Tp>>, is_move_constructible<_Tp>, is_move_assignable<_Tp>>::value>::type()', 'typename enable_if<__is_swappable<_Tp>::value>::type()', 'void()'] target=['void()']

## variadic

### 未豁免缺失（顶层）（0）

（无）

### 未登记多余（顶层）（0）

（无）

### 成员级差异（v1 仅报告，未纳入门禁）

- 缺失 0、多余 0、签名偏差 0（类继承/using 展开的完整比对见后续阶段）

