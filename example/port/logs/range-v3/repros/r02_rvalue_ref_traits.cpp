// A 类（本库缺陷，**未修**）：C++98 库对 C++11 的右值引用类型形态覆盖缺失——
// remove_reference<decay/add_*/is_* 对 T&& 的结果与 std 不一致。
// 运行输出逐条 MISMATCH（见 run.sh 结果）。
#include <type_traits>
#include <cstdio>
#include <cxx14/cxx14.hpp>
using UL = unsigned long;
#define CMP1(T, NAME)                                                        \
    do {                                                                     \
        if (std::NAME<T>::value != cxx14::NAME<T>::value)                    \
            printf("MISMATCH %-26s<T&&> std=%d cxx14=%d\n", #NAME,           \
                   (int)std::NAME<T>::value, (int)cxx14::NAME<T>::value);    \
    } while (0)
#define CMPA(T, NAME)                                                        \
    do {                                                                     \
        if (!std::is_same<typename std::NAME<T>::type,                        \
                          typename cxx14::NAME<T>::type>::value)             \
            printf("MISMATCH %-26s<T&&> type differs\n", #NAME);             \
    } while (0)
int main()
{
    CMP1(int &&, is_reference);
    CMP1(int &&, is_rvalue_reference);
    CMP1(int &&, is_function);
    CMPA(int &&, remove_reference);
    CMPA(int &&, decay);
    CMPA(int &&, add_lvalue_reference);
    CMPA(int &&, add_pointer);
    CMPA(int, add_rvalue_reference); // std: int&&, cxx14: int&
    return 0;
}
