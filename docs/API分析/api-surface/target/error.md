# target 公开面：error

> 自动生成，勿手工编辑；完整字段见同目录 CSV/JSONL。

| kind | qualname | signature | template/constraints | 多态 | include | source |
|---|---|---|---|---|---|---|
| class | cxx14::error_category |  |  | abstract | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:253 |
| class | cxx14::nested_exception |  |  |  | cxx14/error/error.hpp | include/cxx14/error/exception.hpp:463 |
| class | cxx14::system_error |  |  |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:567 |
| class_template | cxx14::is_error_code_enum |  | template<typename _Tp> |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:87 |
| class_template | cxx14::is_error_condition_enum |  | template<typename _Tp> |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:92 |
| constructor | cxx14::error_category::error_category | error_category() |  |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:259 |
| constructor | cxx14::error_code::error_code | error_code() |  |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:355 |
| constructor | cxx14::error_code::error_code | error_code(int __v, const error_category &__cat) |  |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:358 |
| constructor | cxx14::error_condition::error_condition | error_condition() |  |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:443 |
| constructor | cxx14::error_condition::error_condition | error_condition(int __v, const error_category &__cat) |  |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:446 |
| constructor | cxx14::nested_exception::nested_exception | nested_exception() |  |  | cxx14/error/error.hpp | include/cxx14/error/exception.hpp:468 |
| constructor | cxx14::nested_exception::nested_exception | nested_exception(const nested_exception &__o) |  |  | cxx14/error/error.hpp | include/cxx14/error/exception.hpp:470 |
| constructor | cxx14::system_error::system_error | system_error(error_code __ec) | defaults=__ec=error_code() |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:573 |
| constructor | cxx14::system_error::system_error | system_error(error_code __ec, const ::std::string &__what) |  |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:576 |
| constructor | cxx14::system_error::system_error | system_error(error_code __ec, const char *__what) |  |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:579 |
| constructor | cxx14::system_error::system_error | system_error(int __v, const error_category &__ecat) |  |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:586 |
| constructor | cxx14::system_error::system_error | system_error(int __v, const error_category &__ecat, const ::std::string &__what) |  |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:590 |
| constructor | cxx14::system_error::system_error | system_error(int __v, const error_category &__ecat, const char *__what) |  |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:582 |
| conversion_function | cxx14::error_code::operator void (cxx14::error_code::*)() const | _Bool_type () const throw() |  |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:403 |
| conversion_function | cxx14::error_condition::operator void (cxx14::error_condition::*)() const | _Bool_type () const throw() |  |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:489 |
| destructor | cxx14::error_category::~error_category | ~error_category() |  | virtual | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:261 |
| destructor | cxx14::nested_exception::~nested_exception | ~nested_exception() |  | virtual | cxx14/error/error.hpp | include/cxx14/error/exception.hpp:476 |
| destructor | cxx14::system_error::~system_error | ~system_error() |  | virtual | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:594 |
| function | cxx14::current_exception | exception_ptr () throw() |  |  | cxx14/error/error.hpp | include/cxx14/error/exception.hpp:141 |
| function | cxx14::generic_category | const error_category &() throw() |  |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:298 |
| function | cxx14::make_error_code | error_code (errc) throw() |  |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:312 |
| function | cxx14::make_error_code | error_code (errc::_enum) throw() |  |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:300 |
| function | cxx14::make_error_condition | error_condition (errc) throw() |  |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:438 |
| function | cxx14::make_error_condition | error_condition (errc::_enum) throw() |  |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:435 |
| function | cxx14::operator!= | bool (const error_code &, const error_code &) throw() |  |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:546 |
| function | cxx14::operator!= | bool (const error_code &, const error_condition &) throw() |  |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:550 |
| function | cxx14::operator!= | bool (const error_condition &, const error_code &) throw() |  |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:554 |
| function | cxx14::operator!= | bool (const error_condition &, const error_condition &) throw() |  |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:558 |
| function | cxx14::operator< | bool (const error_code &, const error_code &) throw() |  |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:423 |
| function | cxx14::operator< | bool (const error_condition &, const error_condition &) throw() |  |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:509 |
| function | cxx14::operator== | bool (const error_code &, const error_code &) throw() |  |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:519 |
| function | cxx14::operator== | bool (const error_code &, const error_condition &) throw() |  |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:524 |
| function | cxx14::operator== | bool (const error_condition &, const error_code &) throw() |  |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:531 |
| function | cxx14::operator== | bool (const error_condition &, const error_condition &) throw() |  |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:538 |
| function | cxx14::rethrow_exception | void (exception_ptr) __attribute__((noreturn)) |  |  | cxx14/error/error.hpp | include/cxx14/error/exception.hpp:144 |
| function | cxx14::system_category | const error_category &() throw() |  |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:297 |
| function_template | cxx14::error_code::error_code | void (_ErrorCodeEnum, typename cxx14::enable_if<is_error_code_enum<_ErrorCodeEnum>::value, detail::error::__error_ctor_pass>::type) throw() | template<typename _ErrorCodeEnum>; enable_if<is_error_code_enum<_ErrorCodeEnum>::value, detail::error::__error_ctor_pass>; defaults=typename cxx14::enable_if< is_error_code_enum<_… |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:362 |
| function_template | cxx14::error_code::operator= | typename cxx14::enable_if<is_error_code_enum<_ErrorCodeEnum>::value, error_code &>::type (_ErrorCodeEnum) throw() | template<typename _ErrorCodeEnum>; enable_if<is_error_code_enum<_ErrorCodeEnum>::value, error_code &> |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:384 |
| function_template | cxx14::error_condition::error_condition | void (_ErrorConditionEnum, typename cxx14::enable_if<is_error_condition_enum<_ErrorConditionEnum>::value, detail::error::__error_ctor_pass>::type) throw() | template<typename _ErrorConditionEnum>; enable_if<is_error_condition_enum<_ErrorConditionEnum>::value, detail::error::__error_ctor_pass>; defaults=typename cxx14::enable_if< is_er… |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:450 |
| function_template | cxx14::error_condition::operator= | typename cxx14::enable_if<is_error_condition_enum<_ErrorConditionEnum>::value, error_condition &>::type (_ErrorConditionEnum) throw() | template<typename _ErrorConditionEnum>; enable_if<is_error_condition_enum< _ErrorConditionEnum>::value, error_condition &> |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:468 |
| function_template | cxx14::make_exception_ptr | exception_ptr (_Ex) throw() | template<typename _Ex> |  | cxx14/error/error.hpp | include/cxx14/error/exception.hpp:446 |
| function_template | cxx14::operator<< | ::std::basic_ostream<_CharT, _Traits> &(::std::basic_ostream<_CharT, _Traits> &, const error_code &) | template<typename _CharT, typename _Traits> |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:432 |
| function_template | cxx14::rethrow_if_nested | void (const _Ex &) | template<typename _Ex> |  | cxx14/error/error.hpp | include/cxx14/error/exception.hpp:602 |
| function_template | cxx14::throw_with_nested | void (const _Tp &) __attribute__((noreturn)) | template<typename _Tp> |  | cxx14/error/error.hpp | include/cxx14/error/exception.hpp:532 |
| member_function | cxx14::error_category::default_error_condition | error_condition (int) const throw() |  | virtual | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:270 |
| member_function | cxx14::error_category::equivalent | bool (const error_code &, int) const throw() |  | virtual | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:276 |
| member_function | cxx14::error_category::equivalent | bool (int, const error_condition &) const throw() |  | virtual | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:273 |
| member_function | cxx14::error_category::message | ::std::string (int) const |  | virtual, pure | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:267 |
| member_function | cxx14::error_category::name | const char *() const throw() |  | virtual, pure | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:264 |
| member_function | cxx14::error_category::operator!= | bool (const error_category &) const throw() |  |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:287 |
| member_function | cxx14::error_category::operator< | bool (const error_category &) const throw() |  |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:279 |
| member_function | cxx14::error_category::operator== | bool (const error_category &) const throw() |  |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:283 |
| member_function | cxx14::error_code::assign | void (int, const error_category &) throw() |  |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:370 |
| member_function | cxx14::error_code::category | const error_category &() const throw() |  |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:391 |
| member_function | cxx14::error_code::clear | void () throw() |  |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:377 |
| member_function | cxx14::error_code::default_error_condition | error_condition () const throw() |  |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:394 |
| member_function | cxx14::error_code::message | ::std::string () const |  |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:397 |
| member_function | cxx14::error_code::value | int () const throw() |  |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:388 |
| member_function | cxx14::error_condition::assign | void (int, const error_category &) throw() |  |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:458 |
| member_function | cxx14::error_condition::category | const error_category &() const throw() |  |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:480 |
| member_function | cxx14::error_condition::clear | void () throw() |  |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:472 |
| member_function | cxx14::error_condition::message | ::std::string () const |  |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:483 |
| member_function | cxx14::error_condition::value | int () const throw() |  |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:477 |
| member_function | cxx14::nested_exception::nested_ptr | exception_ptr () const throw() |  |  | cxx14/error/error.hpp | include/cxx14/error/exception.hpp:487 |
| member_function | cxx14::nested_exception::operator= | nested_exception &(const nested_exception &) throw() |  |  | cxx14/error/error.hpp | include/cxx14/error/exception.hpp:473 |
| member_function | cxx14::nested_exception::rethrow_nested | void () __attribute__((noreturn)) const |  |  | cxx14/error/error.hpp | include/cxx14/error/exception.hpp:479 |
| member_function | cxx14::system_error::code | const error_code &() const throw() |  |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:597 |
| member_function | cxx14::system_error::what | const char *() const throw() |  | virtual | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:605 |
| struct | cxx14::errc |  |  |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:98 |
| struct | cxx14::error_code |  | template<typename _ErrorCodeEnum> |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:353 |
| struct | cxx14::error_condition |  | template<typename _ErrorConditionEnum> |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:441 |
| struct | cxx14::is_error_condition_enum |  |  |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:244 |
| struct | cxx14::is_error_condition_enum |  |  |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:249 |
| using_declaration | cxx14::bad_alloc |  |  |  | cxx14/error/error.hpp | include/cxx14/error/exception.hpp:104 |
| using_declaration | cxx14::bad_cast |  |  |  | cxx14/error/error.hpp | include/cxx14/error/exception.hpp:105 |
| using_declaration | cxx14::bad_exception |  |  |  | cxx14/error/error.hpp | include/cxx14/error/exception.hpp:84 |
| using_declaration | cxx14::bad_typeid |  |  |  | cxx14/error/error.hpp | include/cxx14/error/exception.hpp:106 |
| using_declaration | cxx14::domain_error |  |  |  | cxx14/error/error.hpp | include/cxx14/error/exception.hpp:107 |
| using_declaration | cxx14::exception |  |  |  | cxx14/error/error.hpp | include/cxx14/error/exception.hpp:83 |
| using_declaration | cxx14::exception_ptr |  |  |  | cxx14/error/error.hpp | include/cxx14/error/exception.hpp:135 |
| using_declaration | cxx14::invalid_argument |  |  |  | cxx14/error/error.hpp | include/cxx14/error/exception.hpp:108 |
| using_declaration | cxx14::length_error |  |  |  | cxx14/error/error.hpp | include/cxx14/error/exception.hpp:109 |
| using_declaration | cxx14::logic_error |  |  |  | cxx14/error/error.hpp | include/cxx14/error/exception.hpp:110 |
| using_declaration | cxx14::new_handler |  |  |  | cxx14/error/error.hpp | include/cxx14/error/exception.hpp:119 |
| using_declaration | cxx14::nothrow |  |  |  | cxx14/error/error.hpp | include/cxx14/error/exception.hpp:118 |
| using_declaration | cxx14::nothrow_t |  |  |  | cxx14/error/error.hpp | include/cxx14/error/exception.hpp:117 |
| using_declaration | cxx14::out_of_range |  |  |  | cxx14/error/error.hpp | include/cxx14/error/exception.hpp:111 |
| using_declaration | cxx14::overflow_error |  |  |  | cxx14/error/error.hpp | include/cxx14/error/exception.hpp:112 |
| using_declaration | cxx14::range_error |  |  |  | cxx14/error/error.hpp | include/cxx14/error/exception.hpp:113 |
| using_declaration | cxx14::runtime_error |  |  |  | cxx14/error/error.hpp | include/cxx14/error/exception.hpp:114 |
| using_declaration | cxx14::set_new_handler |  |  |  | cxx14/error/error.hpp | include/cxx14/error/exception.hpp:120 |
| using_declaration | cxx14::set_terminate |  |  |  | cxx14/error/error.hpp | include/cxx14/error/exception.hpp:87 |
| using_declaration | cxx14::terminate |  |  |  | cxx14/error/error.hpp | include/cxx14/error/exception.hpp:85 |
| using_declaration | cxx14::terminate_handler |  |  |  | cxx14/error/error.hpp | include/cxx14/error/exception.hpp:86 |
| using_declaration | cxx14::type_info |  |  |  | cxx14/error/error.hpp | include/cxx14/error/exception.hpp:115 |
| using_declaration | cxx14::underflow_error |  |  |  | cxx14/error/error.hpp | include/cxx14/error/exception.hpp:116 |
