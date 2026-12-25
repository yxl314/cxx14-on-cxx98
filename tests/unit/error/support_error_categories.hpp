#ifndef CXX14_TESTS_UNIT_ERROR_SUPPORT_ERROR_CATEGORIES_HPP
#define CXX14_TESTS_UNIT_ERROR_SUPPORT_ERROR_CATEGORIES_HPP 1

#include <cxx14/error/error.hpp>

#include <sstream>
#include <string>

namespace cxx14_test_error
{

class fixed_category : public cxx14::error_category
{
 public:
  fixed_category(const char *__name, const char *__prefix)
    : _M_name(__name), _M_prefix(__prefix)
  { }

  virtual const char *name() const throw() { return _M_name; }

  virtual std::string message(int __value) const
  {
    std::ostringstream __os;
    __os << _M_prefix << ':' << __value;
    return __os.str();
  }

 private:
  const char *_M_name;
  const char *_M_prefix;
};

inline const fixed_category &alternate_category()
{
  static fixed_category __cat("alternate", "alternate");
  return __cat;
}

inline const fixed_category &other_category()
{
  static fixed_category __cat("other", "other");
  return __cat;
}

}

#endif
