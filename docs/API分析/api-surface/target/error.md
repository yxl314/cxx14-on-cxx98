# target 公开面：error

> 自动生成，勿手工编辑；完整字段见同目录 CSV/JSONL。

| kind | qualname | signature | template/constraints | 多态 | include | source |
|---|---|---|---|---|---|---|
| class | cxx14::error_category |  |  | abstract | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:206 |
| class | cxx14::nested_exception |  |  |  | cxx14/error/error.hpp | include/cxx14/error/exception.hpp:384 |
| class | cxx14::system_error |  |  |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:448 |
| class_template | cxx14::is_error_code_enum |  | template<typename _Tp> |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:52 |
| class_template | cxx14::is_error_condition_enum |  | template<typename _Tp> |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:57 |
| constructor | cxx14::error_category::error_category | error_category() |  |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:209 |
| constructor | cxx14::error_code::error_code | error_code() |  |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:255 |
| constructor | cxx14::error_code::error_code | error_code(int __v, const error_category &__cat) |  |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:258 |
| constructor | cxx14::error_condition::error_condition | error_condition() |  |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:332 |
| constructor | cxx14::error_condition::error_condition | error_condition(int __v, const error_category &__cat) |  |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:335 |
| constructor | cxx14::nested_exception::nested_exception | nested_exception() |  |  | cxx14/error/error.hpp | include/cxx14/error/exception.hpp:389 |
| constructor | cxx14::nested_exception::nested_exception | nested_exception(const nested_exception &__o) |  |  | cxx14/error/error.hpp | include/cxx14/error/exception.hpp:391 |
| constructor | cxx14::system_error::system_error | system_error(error_code __ec) | defaults=__ec=error_code() |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:454 |
| constructor | cxx14::system_error::system_error | system_error(error_code __ec, const char *__what) |  |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:460 |
| constructor | cxx14::system_error::system_error | system_error(error_code __ec, const string &__what) |  |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:457 |
| constructor | cxx14::system_error::system_error | system_error(int __v, const error_category &__ecat) |  |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:467 |
| constructor | cxx14::system_error::system_error | system_error(int __v, const error_category &__ecat, const char *__what) |  |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:463 |
| constructor | cxx14::system_error::system_error | system_error(int __v, const error_category &__ecat, const string &__what) |  |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:471 |
| conversion_function | cxx14::error_code::operator void (cxx14::error_code::*)() const | _Bool_type () const throw() |  |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:301 |
| conversion_function | cxx14::error_condition::operator void (cxx14::error_condition::*)() const | _Bool_type () const throw() |  |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:376 |
| destructor | cxx14::error_category::~error_category | ~error_category() |  | virtual | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:211 |
| destructor | cxx14::nested_exception::~nested_exception | ~nested_exception() |  | virtual | cxx14/error/error.hpp | include/cxx14/error/exception.hpp:397 |
| destructor | cxx14::system_error::~system_error | ~system_error() |  | virtual | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:475 |
| function | cxx14::current_exception | exception_ptr () throw() |  |  | cxx14/error/error.hpp | include/cxx14/error/exception.hpp:95 |
| function | cxx14::generic_category | const error_category &() throw() |  |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:248 |
| function | cxx14::make_error_code | error_code (errc::_enum) throw() |  |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:250 |
| function | cxx14::make_error_condition | error_condition (errc::_enum) throw() |  |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:327 |
| function | cxx14::operator!= | bool (const error_code &, const error_code &) throw() |  |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:427 |
| function | cxx14::operator!= | bool (const error_code &, const error_condition &) throw() |  |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:431 |
| function | cxx14::operator!= | bool (const error_condition &, const error_code &) throw() |  |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:435 |
| function | cxx14::operator!= | bool (const error_condition &, const error_condition &) throw() |  |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:439 |
| function | cxx14::operator< | bool (const error_code &, const error_code &) throw() |  |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:315 |
| function | cxx14::operator< | bool (const error_condition &, const error_condition &) throw() |  |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:390 |
| function | cxx14::operator== | bool (const error_code &, const error_code &) throw() |  |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:400 |
| function | cxx14::operator== | bool (const error_code &, const error_condition &) throw() |  |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:405 |
| function | cxx14::operator== | bool (const error_condition &, const error_code &) throw() |  |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:412 |
| function | cxx14::operator== | bool (const error_condition &, const error_condition &) throw() |  |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:419 |
| function | cxx14::rethrow_exception | void (exception_ptr) __attribute__((noreturn)) |  |  | cxx14/error/error.hpp | include/cxx14/error/exception.hpp:98 |
| function | cxx14::system_category | const error_category &() throw() |  |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:247 |
| function_template | cxx14::error_code::error_code | void (_ErrorCodeEnum, typename cxx14::enable_if<is_error_code_enum<_ErrorCodeEnum>::value>::type *) throw() | template<typename _ErrorCodeEnum>; enable_if<is_error_code_enum<_ErrorCodeEnum>::value>; defaults=typename cxx14::enable_if< is_error_code_enum<_ErrorCodeEnum>::value>::type *=0 |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:262 |
| function_template | cxx14::error_code::operator= | typename cxx14::enable_if<is_error_code_enum<_ErrorCodeEnum>::value, error_code &>::type (_ErrorCodeEnum) throw() | template<typename _ErrorCodeEnum>; enable_if<is_error_code_enum<_ErrorCodeEnum>::value, error_code &> |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:282 |
| function_template | cxx14::error_condition::error_condition | void (_ErrorConditionEnum, typename cxx14::enable_if<is_error_condition_enum<_ErrorConditionEnum>::value>::type *) throw() | template<typename _ErrorConditionEnum>; enable_if<is_error_condition_enum<_ErrorConditionEnum>::value>; defaults=typename cxx14::enable_if< is_error_condition_enum<_ErrorCondition… |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:339 |
| function_template | cxx14::error_condition::operator= | typename cxx14::enable_if<is_error_condition_enum<_ErrorConditionEnum>::value, error_condition &>::type (_ErrorConditionEnum) throw() | template<typename _ErrorConditionEnum>; enable_if<is_error_condition_enum< _ErrorConditionEnum>::value, error_condition &> |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:355 |
| function_template | cxx14::make_exception_ptr | exception_ptr (_Ex) throw() | template<typename _Ex> |  | cxx14/error/error.hpp | include/cxx14/error/exception.hpp:367 |
| function_template | cxx14::operator<< | ::std::basic_ostream<_CharT, _Traits> &(::std::basic_ostream<_CharT, _Traits> &, const error_code &) | template<typename _CharT, typename _Traits> |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:324 |
| function_template | cxx14::rethrow_if_nested | void (const _Ex &) | template<typename _Ex> |  | cxx14/error/error.hpp | include/cxx14/error/exception.hpp:504 |
| function_template | cxx14::throw_with_nested | void (const _Tp &) __attribute__((noreturn)) | template<typename _Tp> |  | cxx14/error/error.hpp | include/cxx14/error/exception.hpp:451 |
| member_function | cxx14::error_category::default_error_condition | error_condition (int) const throw() |  | virtual | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:220 |
| member_function | cxx14::error_category::equivalent | bool (const error_code &, int) const throw() |  | virtual | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:226 |
| member_function | cxx14::error_category::equivalent | bool (int, const error_condition &) const throw() |  | virtual | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:223 |
| member_function | cxx14::error_category::message | string (int) const |  | virtual, pure | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:217 |
| member_function | cxx14::error_category::name | const char *() const throw() |  | virtual, pure | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:214 |
| member_function | cxx14::error_category::operator!= | bool (const error_category &) const throw() |  |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:237 |
| member_function | cxx14::error_category::operator< | bool (const error_category &) const throw() |  |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:229 |
| member_function | cxx14::error_category::operator== | bool (const error_category &) const throw() |  |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:233 |
| member_function | cxx14::error_code::assign | void (int, const error_category &) throw() |  |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:268 |
| member_function | cxx14::error_code::category | const error_category &() const throw() |  |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:289 |
| member_function | cxx14::error_code::clear | void () throw() |  |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:275 |
| member_function | cxx14::error_code::default_error_condition | error_condition () const throw() |  |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:292 |
| member_function | cxx14::error_code::message | string () const |  |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:295 |
| member_function | cxx14::error_code::value | int () const throw() |  |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:286 |
| member_function | cxx14::error_condition::assign | void (int, const error_category &) throw() |  |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:345 |
| member_function | cxx14::error_condition::category | const error_category &() const throw() |  |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:367 |
| member_function | cxx14::error_condition::clear | void () throw() |  |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:359 |
| member_function | cxx14::error_condition::message | string () const |  |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:370 |
| member_function | cxx14::error_condition::value | int () const throw() |  |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:364 |
| member_function | cxx14::nested_exception::nested_ptr | exception_ptr () const throw() |  |  | cxx14/error/error.hpp | include/cxx14/error/exception.hpp:408 |
| member_function | cxx14::nested_exception::operator= | nested_exception &(const nested_exception &) throw() |  |  | cxx14/error/error.hpp | include/cxx14/error/exception.hpp:394 |
| member_function | cxx14::nested_exception::rethrow_nested | void () __attribute__((noreturn)) const |  |  | cxx14/error/error.hpp | include/cxx14/error/exception.hpp:400 |
| member_function | cxx14::system_error::code | const error_code &() const throw() |  |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:478 |
| struct | cxx14::errc |  |  |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:63 |
| struct | cxx14::error_code |  | template<typename _ErrorCodeEnum> |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:253 |
| struct | cxx14::error_condition |  | template<typename _ErrorConditionEnum> |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:330 |
| struct | cxx14::is_error_condition_enum |  |  |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:202 |
| using_declaration | cxx14::bad_exception |  |  |  | cxx14/error/error.hpp | include/cxx14/error/exception.hpp:71 |
| using_declaration | cxx14::exception |  |  |  | cxx14/error/error.hpp | include/cxx14/error/exception.hpp:70 |
| using_declaration | cxx14::exception_ptr |  |  |  | cxx14/error/error.hpp | include/cxx14/error/exception.hpp:89 |
| using_declaration | cxx14::set_terminate |  |  |  | cxx14/error/error.hpp | include/cxx14/error/exception.hpp:74 |
| using_declaration | cxx14::string |  |  |  | cxx14/error/error.hpp | include/cxx14/error/system_error.hpp:45 |
| using_declaration | cxx14::terminate |  |  |  | cxx14/error/error.hpp | include/cxx14/error/exception.hpp:72 |
| using_declaration | cxx14::terminate_handler |  |  |  | cxx14/error/error.hpp | include/cxx14/error/exception.hpp:73 |
