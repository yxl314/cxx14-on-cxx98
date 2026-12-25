#include <cxx14/error/error.hpp>

namespace neg_error_code_enum_extra_arg
{

enum probe_errc
{
  probe_fail = 35
};

inline cxx14::error_code
make_error_code(probe_errc __e)
{ return cxx14::error_code(static_cast<int>(__e), cxx14::generic_category()); }

}

namespace cxx14
{

template <>
struct is_error_code_enum<neg_error_code_enum_extra_arg::probe_errc>
  : public true_type
{ };

}

int main()
{
	cxx14::error_code ec(neg_error_code_enum_extra_arg::probe_fail, 0);
	return ec.value();
}
