# target 公开面：version

> 自动生成，勿手工编辑；完整字段见同目录 CSV/JSONL。

| kind | qualname | signature | template/constraints | 多态 | include | source |
|---|---|---|---|---|---|---|
| macro | CXX14_VERSION | CXX14_VERSION_ENCODE(CXX14_VERSION_MAJOR, CXX14_VERSION_MINOR, CXX14_VERSION_PATCH) |  |  | cxx14/cxx14.hpp | include/cxx14/version.hpp:33 |
| macro | CXX14_VERSION_ATLEAST | (major,minor,patch) (CXX14_VERSION >= CXX14_VERSION_ENCODE(major, minor, patch)) |  |  | cxx14/cxx14.hpp | include/cxx14/version.hpp:40 |
| macro | CXX14_VERSION_ENCODE | (major,minor,patch) (((major) * 10000) + ((minor) * 100) + (patch)) |  |  | cxx14/cxx14.hpp | include/cxx14/version.hpp:30 |
| macro | CXX14_VERSION_MAJOR | 1 |  |  | cxx14/cxx14.hpp | include/cxx14/version.hpp:25 |
| macro | CXX14_VERSION_MINOR | 1 |  |  | cxx14/cxx14.hpp | include/cxx14/version.hpp:26 |
| macro | CXX14_VERSION_PATCH | 10 |  |  | cxx14/cxx14.hpp | include/cxx14/version.hpp:27 |
| macro | CXX14_VERSION_STRING | "1.1.10" |  |  | cxx14/cxx14.hpp | include/cxx14/version.hpp:37 |
