// ===========================================================================
// ④ 时间（<chrono> / <ratio>，含时间相关的 <system_error>）示例
//
// 依据：docs/cxx14差分-05-时间.md、docs/cxx14模拟-05-时间.md 与
//       <cxx14/chrono/chrono.hpp> 头注释（平台三分支、"已知边界"）。
//
// 本域的教学重点：
//   * <ratio> 是纯编译期算术（A 类，完整等价）；
//   * duration / duration_cast / time_point / time_point_cast 是纯模板（A 类）；
//   * system_clock 是墙钟（is_steady == false），steady_clock 只在有单调时钟
//     源的平台提供，用特性宏 CXX14_CHRONO_HAS_STEADY_CLOCK 守卫；
//   * C 类诚实边界：**没有 chrono_literals（UDL）**——C++98 语法层不存在
//     用户定义字面量，所以必须写 cxx14::chrono::seconds(3)，不能写 3s；
//   * system_error 的时间相关用法：超时错误码 errc::timed_out 用
//     generic_category 承载（本例演示构造/比较/what，不依赖具体 errno 数值）。
//
// 示例风格：把每个 API 的**计算结果**打印出来当"活文档"；不打印任何依赖运行
// 时刻的量（时间戳/耗时），保证两次运行输出一致。
// ===========================================================================

#include "examples.hpp"

#include <cxx14/cxx14.hpp>

#include <cstdio>

namespace
{

// 把 int64_t 量级的 count() 转成 long 便于 printf（示例数值都很小，
// long 足够；这样写避免 C++98 下 long long 的格式串扩展告警）。
template <typename T>
long
as_long(T v)
{
  return static_cast<long>(v);
}

const char *
yes(bool v)
{
  return v ? "是" : "否";
}

// 自定义时钟：time_point 是模板，配合任意满足合同（duration/is_steady）
// 的时钟都能用；用它演示 time_point 的纯模板性质（不依赖平台时钟后端）。
struct DemoClock
{
  typedef cxx14::chrono::milliseconds duration;
  static const bool is_steady = false;
};

typedef cxx14::chrono::time_point<DemoClock> DemoTimePoint;

#if CXX14_CHRONO_HAS_STEADY_CLOCK
// 一段可判定的小计算，用于 steady_clock 两次采样之间"确实有时间流过"。
// 只有提供了 steady_clock 的平台才需要它（降级构建里不定义，避免未使用告警）。
long
busy_work()
{
  long sum = 0;
  for (int i = 0; i < 1000; ++i)
    sum += i % 7;
  return sum;
}
#endif

// ---------------------------------------------------------------------------
// 1. <ratio>：编译期有理数算术（A 类，完整等价）
//    演示什么：ratio 的约分/符号、ratio_add/subtract/multiply/divide 的精确值、
//               ratio_equal/ratio_less。
//    为什么：duration 的单位换算全靠 ratio 在编译期完成。
//    边界：C++14 的 ratio_add<R1,R2> 是**别名模板**；C++98 无 alias template，
//          本库用同名 class template + `::type`/`::num`/`::den` 模拟，
//          因此 `typename ratio_add<A,B>::type` 与 `ratio_add<A,B>::num`
//          两种写法都可用（文档化近似，见 chrono 头注释）。
// ---------------------------------------------------------------------------
void
demo_ratio()
{
  std::printf("1. <ratio>：编译期有理数（A 类）\n");
  typedef cxx14::ratio<2, 4> Half;
  typedef cxx14::ratio_add<cxx14::ratio<1, 3>, cxx14::ratio<1, 6> > Sum;
  typedef cxx14::ratio_subtract<cxx14::ratio<1, 2>, cxx14::ratio<1, 3> > Diff;
  typedef cxx14::ratio_multiply<cxx14::ratio<2, 3>,
                                cxx14::ratio<3, 4> > Product;
  typedef cxx14::ratio_divide<cxx14::ratio<1, 2>, cxx14::ratio<1, 4> > Quot;

  std::printf("  ratio<2,4>                  = %ld/%ld（自动约分）\n",
              as_long(Half::num), as_long(Half::den));
  std::printf("  ratio<7,-21>                = %ld/%ld（符号规范化）\n",
              as_long(cxx14::ratio<7, -21>::num),
              as_long(cxx14::ratio<7, -21>::den));
  std::printf("  ratio_add<1/3,1/6>          = %ld/%ld\n", as_long(Sum::num),
              as_long(Sum::den));
  std::printf("  ratio_subtract<1/2,1/3>     = %ld/%ld\n", as_long(Diff::num),
              as_long(Diff::den));
  std::printf("  ratio_multiply<2/3,3/4>     = %ld/%ld\n",
              as_long(Product::num), as_long(Product::den));
  std::printf("  ratio_divide<1/2,1/4>       = %ld/%ld\n", as_long(Quot::num),
              as_long(Quot::den));
  std::printf("  ratio_equal<1/2,2/4>        = %s\n",
              yes(cxx14::ratio_equal<cxx14::ratio<1, 2>,
                                     cxx14::ratio<2, 4> >::value));
  std::printf("  ratio_less<1/3,1/2>         = %s\n",
              yes(cxx14::ratio_less<cxx14::ratio<1, 3>,
                                    cxx14::ratio<1, 2> >::value));
  // `::type` 写法：等价于 C++14 别名模板的结果（如 ratio_add<A,B> 本身）。
  std::printf("  ratio_add<1/3,1/6>::type    = %s\n",
              yes(cxx14::is_same<Sum::type,
                                 cxx14::ratio<1, 2> >::value));
  std::printf("  提示：milli/nano 等 SI 前缀是 ratio 的 typedef，"
              "duration 的单位别名就靠它们定义。\n");
}

// ---------------------------------------------------------------------------
// 2. duration：时长类型（A 类）
//    演示什么：单位别名、count()、四则/复合赋值/自增自减、混合单位比较与
//               duration_cast 的截断、duration_values 的 zero/min/max、
//               treat_as_floating_point。
//    边界：
//      * 没有 UDL：必须写 cxx14::chrono::seconds(3)，不能写 3s/500ms；
//      * duration 默认构造在 C++14 是 `= default`（rep 值不确定），本库做零
//        初始化（更确定的近似，见头注释"文档化近似"）；
//      * duration_cast 整数除法向零取整：-1500ms → -1s（与 C++14 一致）。
// ---------------------------------------------------------------------------
void
demo_duration()
{
  std::printf("2. duration：时长（A 类；无 UDL，写 seconds(3) 而不是 3s）\n");
  using cxx14::chrono::duration_cast;
  using cxx14::chrono::hours;
  using cxx14::chrono::microseconds;
  using cxx14::chrono::milliseconds;
  using cxx14::chrono::minutes;
  using cxx14::chrono::seconds;

  seconds s(3);
  std::printf("  seconds(3).count()                  = %ld\n", as_long(s.count()));
  std::printf("  seconds() 默认构造 count()          = %ld（本库零初始化近似）\n",
              as_long(seconds().count()));
  std::printf("  seconds(3) + seconds(4)             = %lds\n",
              as_long((s + seconds(4)).count()));
  std::printf("  seconds(3) - seconds(5)             = %lds\n",
              as_long((s - seconds(5)).count()));
  std::printf("  seconds(3) * 3                      = %lds\n",
              as_long((s * 3).count()));
  std::printf("  3 * seconds(3)                      = %lds\n",
              as_long((3 * s).count()));
  std::printf("  seconds(3) / 2                      = %lds（向零取整）\n",
              as_long((s / 2).count()));
  std::printf("  seconds(3) %% seconds(2)             = %lds\n",
              as_long((s % seconds(2)).count()));

  // 混合单位：公共类型由 common_type/__duration_common_type 在编译期推导。
  std::printf("  1500ms + 500ms == 2s                = %s\n",
              yes(milliseconds(1500) + milliseconds(500) == seconds(2)));
  std::printf("  minutes(1) == seconds(60)           = %s\n",
              yes(minutes(1) == seconds(60)));
  std::printf("  hours(1) == minutes(60)             = %s\n",
              yes(hours(1) == minutes(60)));
  std::printf("  seconds(1) > milliseconds(999)      = %s\n",
              yes(seconds(1) > milliseconds(999)));

  // duration_cast：显式精度转换（有损方向必须显式 cast）。
  std::printf("  duration_cast<seconds>(1500ms)      = %lds（截断）\n",
              as_long(duration_cast<seconds>(milliseconds(1500)).count()));
  std::printf("  duration_cast<seconds>(-1500ms)     = %lds（向零取整）\n",
              as_long(duration_cast<seconds>(milliseconds(-1500)).count()));
  std::printf("  duration_cast<milliseconds>(-1s)    = %ldms\n",
              as_long(duration_cast<milliseconds>(seconds(-1)).count()));
  std::printf("  duration_cast<minutes>(2h)          = %ldmin\n",
              as_long(duration_cast<minutes>(hours(2)).count()));
  std::printf("  duration_cast<milliseconds>(1999us) = %ldms\n",
              as_long(duration_cast<milliseconds>(microseconds(1999)).count()));

  // 无精度损失的隐式转换允许（秒→毫秒）；浮点 rep 用于精确小数。
  milliseconds from_seconds = seconds(2);
  std::printf("  milliseconds(seconds(2)).count()    = %ld（隐式转换允许）\n",
              as_long(from_seconds.count()));
  cxx14::chrono::duration<double> from_ms = milliseconds(500);
  std::printf("  duration<double>(500ms).count()     = %.1f\n",
              (double)from_ms.count());

  // duration_values / 特殊值 / rep 级 trait。
  std::printf("  seconds::zero()                     = %lds\n",
              as_long(seconds::zero().count()));
  std::printf("  seconds::max() > zero()             = %s\n",
              yes(seconds::max() > seconds::zero()));
  std::printf("  seconds::min() < zero()             = %s\n",
              yes(seconds::min() < seconds::zero()));
  std::printf("  treat_as_floating_point<double>     = %s\n",
              yes(cxx14::chrono::treat_as_floating_point<double>::value));
  std::printf("  treat_as_floating_point<rep of s>   = %s\n",
              yes(cxx14::chrono::treat_as_floating_point<seconds::rep>::value));

  // 复合赋值/自增自减：duration 支持全套算术。
  seconds acc(0);
  acc += seconds(2);
  acc -= seconds(1);
  acc *= 5;
  acc /= 5;
  acc %= seconds(2);
  std::printf("  acc 经 += -= *= /= %%= 后            = %lds\n",
              as_long(acc.count()));
  std::printf("  ++acc                               = %lds\n",
              as_long((++acc).count()));
  std::printf("  提示：C++14 的 3s/500ms 字面量在纯 C++98 无法表达（C 类），"
              "请写 seconds(3)/milliseconds(500)。\n");
}

// ---------------------------------------------------------------------------
// 3. time_point：时间点（A 类）
//    演示什么：构造、time_since_epoch、算术、比较、time_point_cast、min/max、
//               跨精度 time_point 的转换构造。
//    边界：time_point 不检查溢出（与 C++14 相同）；它只是 duration 的薄包装。
// ---------------------------------------------------------------------------
void
demo_time_point()
{
  std::printf("3. time_point：时间点（A 类）\n");
  using cxx14::chrono::milliseconds;
  using cxx14::chrono::seconds;

  // time_point 的模板参数是任意满足"duration 别名 + is_steady 常量"合同的
  // 时钟；DemoClock 是自造时钟，正好演示 time_point 的纯模板性质。
  std::printf("  DemoClock::is_steady = %s（time_point 只要求时钟提供该常量）\n",
              yes(DemoClock::is_steady));

  DemoTimePoint tp(milliseconds(1000));
  std::printf("  time_point(1000ms).time_since_epoch() = %ldms\n",
              as_long(tp.time_since_epoch().count()));
  std::printf("  默认 time_point 的 epoch 偏移         = %ldms\n",
              as_long(DemoTimePoint().time_since_epoch().count()));

  DemoTimePoint tp2 = tp + milliseconds(500);
  std::printf("  tp + 500ms                            = %ldms\n",
              as_long(tp2.time_since_epoch().count()));
  std::printf("  tp2 - tp                              = %ldms\n",
              as_long((tp2 - tp).count()));
  std::printf("  tp + seconds(2)（跨精度算术）         = %ldms\n",
              as_long((tp + seconds(2)).time_since_epoch().count()));
  std::printf("  tp2 > tp / tp2 != tp / tp <= tp2     = %s / %s / %s\n",
              yes(tp2 > tp), yes(tp2 != tp), yes(tp <= tp2));

  // 跨精度转换构造：duration 可隐式转换时 time_point 同向可隐式转换。
  cxx14::chrono::time_point<DemoClock, seconds> tps(seconds(2));
  DemoTimePoint converted(tps);
  std::printf("  time_point<seconds>(2s) 转 milliseconds = %ldms\n",
              as_long(converted.time_since_epoch().count()));
  std::printf("  time_point_cast<seconds>(1500ms)      = %lds\n",
              as_long(cxx14::chrono::time_point_cast<seconds>(tp2)
                          .time_since_epoch()
                          .count()));
  std::printf("  time_point::max() > min()             = %s\n",
              yes(DemoTimePoint::max() > DemoTimePoint::min()));
  std::printf("  注：不打印具体时刻（时间戳依赖运行时刻，会破坏输出确定性），"
              "只打印相对量。\n");
}

// ---------------------------------------------------------------------------
// 4. 时钟：system_clock / high_resolution_clock / steady_clock
//    演示什么：system_clock::now()、to_time_t/from_time_t 往返、
//               high_resolution_clock 是 system_clock 的别名、is_steady 语义。
//    为什么用宏守卫：steady_clock 只在有单调时钟源的平台**存在**
//               （POSIX CLOCK_MONOTONIC / Windows QPC）；无单调时钟平台本库
//               诚实降级——类型不存在，而不是拿墙钟冒充 is_steady==true
//               （C 类边界）。也可 -DCXX14_CHRONO_HAS_STEADY_CLOCK=0 复现该
//               降级路径。
//    边界：system_clock 是墙钟，不保证单调（NTP/管理员调时会跳变）；
//               steady_clock 的单调性只在同一进程、同一平台后端内成立。
// ---------------------------------------------------------------------------
void
demo_clocks()
{
  std::printf("4. 时钟：system_clock / steady_clock"
              "（后者由 CXX14_CHRONO_HAS_STEADY_CLOCK 守卫）\n");
  using cxx14::chrono::duration_cast;
  using cxx14::chrono::seconds;
  using cxx14::chrono::system_clock;

  std::printf("  system_clock::duration 是 nanoseconds   = %s\n",
              yes(cxx14::is_same<system_clock::duration,
                                 cxx14::chrono::nanoseconds>::value));
  std::printf("  high_resolution_clock 是 system_clock   = %s\n",
              yes(cxx14::is_same<cxx14::chrono::high_resolution_clock,
                                 system_clock>::value));
  std::printf("  system_clock::is_steady                 = %s（墙钟，不保证单调）\n",
              yes(system_clock::is_steady));

  // now() 的时间戳依赖运行时刻：只演示"时间线关系"，不打印具体值。
  system_clock::time_point wall = system_clock::now();
  std::time_t tt = system_clock::to_time_t(wall);
  system_clock::time_point back = system_clock::from_time_t(tt);
  long drift = as_long(duration_cast<seconds>(back - wall).count());
  std::printf("  to_time_t/from_time_t 往返误差         = %lds"
              "（秒级截断，0 或 ±1 正常）\n",
              drift);

#if CXX14_CHRONO_HAS_STEADY_CLOCK
  {
    typedef cxx14::chrono::steady_clock steady_clock;
    std::printf("  steady_clock 可用（CXX14_CHRONO_HAS_STEADY_CLOCK=%d）\n",
                CXX14_CHRONO_HAS_STEADY_CLOCK);
    std::printf("  steady_clock::is_steady                 = %s\n",
                yes(steady_clock::is_steady));
    steady_clock::time_point t0 = steady_clock::now();
    long sink = busy_work();
    steady_clock::time_point t1 = steady_clock::now();
    // 只演示单调非降关系；不打印实际耗时（耗时值不确定，会破坏确定性）。
    std::printf("  两次采样 t1 >= t0                      = %s"
                "（busy_work=%ld，耗时未打印）\n",
                yes(t1 >= t0), sink);
  }
#else
  // 无单调时钟源：本库不定义 steady_clock（C 类诚实降级）。
  std::printf("  steady_clock 不可用（CXX14_CHRONO_HAS_STEADY_CLOCK=%d）：\n",
              CXX14_CHRONO_HAS_STEADY_CLOCK);
  std::printf("    本平台无单调时钟源，库不提供该类型"
              "（不拿墙钟冒充 is_steady=true）。\n");
#endif
}

// ---------------------------------------------------------------------------
// 5. 时间相关的 <system_error>：错误码与异常（A 类，纯值类型）
//    演示什么：errc 枚举常量、make_error_code/make_error_condition、
//               error_code 的 value()/message()/category()、system_error 异常。
//    为什么归到时间域：超时接口（try_lock_for / wait_for）的失败语义在标准里
//               用 errc::timed_out / cv_status::timeout 表达；理解错误码是使用
//               超时 API 的前提。
//    边界：message() 的实现口径见 system_error.hpp 头注释（generic_category
//               用 strerror 取 errno 文本）；示例只演示可往返比较，不对具体
//               文本做跨库承诺。
// ---------------------------------------------------------------------------
void
demo_system_error()
{
  std::printf("5. 时间相关 <system_error>：错误码与异常（A 类）\n");
  cxx14::error_code ec = cxx14::make_error_code(cxx14::errc::timed_out);
  cxx14::error_condition cond =
      cxx14::make_error_condition(cxx14::errc::timed_out);
  std::printf("  make_error_code(errc::timed_out).value() = %ld\n",
              as_long(ec.value()));
  std::printf("  error_code == error_condition            = %s\n",
              yes(ec == cond));
  std::printf("  category 是 generic_category             = %s\n",
              yes(ec.category() == cxx14::generic_category()));
  std::printf("  message() 非空                           = %s\n",
              yes(!ec.message().empty()));

  // system_error 继承 std::runtime_error；what() 带错误码文本。
  std::printf("  演示抛出/捕获 system_error：\n");
  try
    {
      throw cxx14::system_error(ec);
    }
  catch (const cxx14::system_error &e)
    {
      std::printf("    捕获成功；code() 保留原错误码 = %s，what() = \"%s\"\n",
                  yes(e.code() == ec), e.what());
    }
  catch (...)
    {
      std::printf("    捕获到非 system_error 异常（不应发生）\n");
    }
}

} // namespace

void
example_chrono()
{
  demo_ratio();
  demo_duration();
  demo_time_point();
  demo_clocks();
  demo_system_error();
  std::printf("④ 时间示例结束。\n");
}
