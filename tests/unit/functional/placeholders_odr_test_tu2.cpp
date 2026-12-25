#include <cxx14/functional/functional.hpp>

namespace
{
const void*
tu2_address(int index)
{
  switch (index)
  {
    case 1: return &cxx14::placeholders::_1;
    case 2: return &cxx14::placeholders::_2;
    case 3: return &cxx14::placeholders::_3;
    case 4: return &cxx14::placeholders::_4;
    case 5: return &cxx14::placeholders::_5;
    case 6: return &cxx14::placeholders::_6;
    case 7: return &cxx14::placeholders::_7;
    case 8: return &cxx14::placeholders::_8;
    case 9: return &cxx14::placeholders::_9;
    case 10: return &cxx14::placeholders::_10;
    case 11: return &cxx14::placeholders::_11;
    case 12: return &cxx14::placeholders::_12;
    case 13: return &cxx14::placeholders::_13;
    case 14: return &cxx14::placeholders::_14;
    case 15: return &cxx14::placeholders::_15;
    case 16: return &cxx14::placeholders::_16;
    case 17: return &cxx14::placeholders::_17;
    case 18: return &cxx14::placeholders::_18;
    case 19: return &cxx14::placeholders::_19;
    case 20: return &cxx14::placeholders::_20;
    case 21: return &cxx14::placeholders::_21;
    case 22: return &cxx14::placeholders::_22;
    case 23: return &cxx14::placeholders::_23;
    case 24: return &cxx14::placeholders::_24;
    case 25: return &cxx14::placeholders::_25;
    case 26: return &cxx14::placeholders::_26;
    case 27: return &cxx14::placeholders::_27;
    case 28: return &cxx14::placeholders::_28;
    case 29: return &cxx14::placeholders::_29;
    default: return 0;
  }
}
}

const void*
cxx14_placeholders_tu2_address(int index)
{
  return tu2_address(index);
}
