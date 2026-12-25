#include <cxx14/error/error.hpp>

struct my_category : public cxx14::error_category
{
	my_category() { }
	my_category(const my_category &other)
		: cxx14::error_category(other) { }
	virtual const char *name() const throw() { return "my"; }
	virtual ::std::string message(int) const { return "my"; }
};

int main()
{
	my_category first;
	my_category second(first);
	return second.name() == 0 ? 1 : 0;
}
