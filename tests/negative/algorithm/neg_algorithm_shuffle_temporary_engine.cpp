// 负向用例：algorithm-shuffle 是 B 类（1.0.5 B 边界）。
// C++14 std::shuffle 接受 URBG 右值（转发引用）；本库 C++98 载体把引擎形参写成
// 非 const 左值引用 `_UniformRandomNumberGenerator&` —— 临时引擎对象不可绑定，
// 证明「引擎须非 const 左值」边界真实存在（合法左值引擎语义与 std 一致，见正向
// 用例 AlgorithmModify.ShuffleEngineContractAndDeterminism）。
#include <cxx14/algorithm/algorithm.hpp>
#include <cxx14/container/container.hpp>

struct Engine
{
  unsigned long operator()(unsigned long) const { return 0; }
};

int main()
{
  cxx14::vector<int> values(4, 7);
  cxx14::shuffle(values.begin(), values.end(), Engine()); // NEG-LINE: 临时引擎不可绑定非 const 左值引用
  return 0;
}

// NEG-EXPECT: no matching (function|member function)|no match for .call|no matching function for call|cannot bind
