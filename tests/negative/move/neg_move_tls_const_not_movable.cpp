#include <cxx14/move/move.hpp>

struct TlsRecord
{
	long long value;
	explicit TlsRecord(long long v) : value(v) {}
	TlsRecord(const cxx14::tag<TlsRecord>& o) : value(o.get().value)
	{
		o.get().value = -1;
	}
	TlsRecord& operator=(const cxx14::tag<TlsRecord>& o)
	{
		value = o.get().value;
		o.get().value = -1;
		return *this;
	}
};

thread_local const TlsRecord c_tls_record(7);

int main()
{
	cxx14::rvalue<TlsRecord> holder(cxx14::move(c_tls_record));
	return holder.empty() ? 0 : 1;
}
