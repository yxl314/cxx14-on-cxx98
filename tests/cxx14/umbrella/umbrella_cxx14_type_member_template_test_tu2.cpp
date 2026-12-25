#include <cxx14/cxx14.hpp>

template struct cxx14::array<int, 3>;
template class cxx14::bitset<65>;
template struct cxx14::pair<int, long>;
template class cxx14::tuple<int, char>;
template struct cxx14::chrono::duration<int>;
template class cxx14::shared_ptr<int>;
template class cxx14::unique_ptr<int>;
template class cxx14::function<int(int)>;
