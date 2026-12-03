// 复杂使用场景验证：多态菱形继承 + 复杂资源持有（GCC 4.4.7 / 纯 C++98）。
// 布局：src/tests/integration/composite/；GoogleTest 1.8.1（C++98），
// 原 main 的 A~I 场景各拆为一个 TEST，断言统一走 EXPECT_TRUE。
//
// 覆盖：
//   1. 菱形继承（虚继承）下 unique_ptr/shared_ptr 的指针调整与所有权；
//   2. 向上转型、dynamic/static/const pointer_cast、别名构造；
//   3. enable_shared_from_this + 菱形；
//   4. weak_ptr 观察/升级/过期，父子环用 weak_ptr 打断；
//   5. 复杂资源：FILE*、socketpair（Windows 下为匿名管道等价覆盖）、堆数组、
//      池化缓冲区，自定义删除器与 "资源恰好释放一次" 的强校验；
//   6. 资源嵌在菱形对象内部，经虚基类指针销毁时释放次数；
//   7. 多线程并发拷贝/转型/释放的引用计数压力测试；
//   8. shared_ptr 原子自由函数（atomic_load/store/exchange/compare_exchange）。

#include <gtest/gtest.h>
#include <cxx14/cxx14.hpp>

#include <cstdio>
#include <cstring>
#include <cstdlib>

#include <pthread.h>

// ── 平台适配：POSIX fd 资源 ────────────────────────────────────────────────
// POSIX（Linux/CentOS 6）：unix socketpair + read/write/close，测试 F 段用
//   <sys/socket.h> 造一对可双向读写的 fd。
// Windows（MSYS2 UCRT64 / MinGW-w64）：有 winpthreads 的
// <pthread.h>，但**没有**
//   POSIX <sys/socket.h>/socketpair。用 CRT 匿名管道 _pipe 造一对 fd，覆盖完全
//   相同的“OS 句柄资源由自定义删除器各自恰好释放一次 + 数据可穿过句柄”语义；
//   差别仅是管道单向（读端/写端分离），F 段按平台调整读端/写端即可。
//   这样 Windows 上不丢失该资源覆盖，POSIX 端 socketpair 覆盖保持不变。
#if defined(_WIN32)
#include <io.h>
#include <fcntl.h>
#include <process.h>
#else
#include <sys/types.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

namespace
{

// ── 临时文件路径（跨平台）────────────────────────────────────────────────
// POSIX 直接用 /tmp；**原生 Windows 程序不认 MSYS2 的 /tmp 虚拟路径**（会被
// 解析成 "<当前盘>:\tmp"，通常不存在），故 Windows 取 %TEMP%/%TMP%。
// 该函数把结果写入进程级静态缓冲，返回的指针在本测试生命周期内有效。
// 文件名带进程号：验收/并行场景下多进程同时跑本测试时不会互相覆盖临时文件
// （task-142 审计：固定文件名在并发实例下是额外的假红来源）。
char g_tmp_path_buf[2][512];

int
test_process_id()
{
#if defined(_WIN32)
  return static_cast<int>(::_getpid());
#else
  return static_cast<int>(::getpid());
#endif
}

const char *
tmp_path(int __idx, const char *__name)
{
  const char *__dir = 0;
#if defined(_WIN32)
  __dir = std::getenv("TEMP");
  if (__dir == 0)
    __dir = std::getenv("TMP");
#else
  __dir = std::getenv("TMPDIR");
  if (__dir == 0)
    __dir = "/tmp";
#endif
  if (__dir == 0 || *__dir == '\0')
    __dir = ".";
  std::snprintf(g_tmp_path_buf[__idx], sizeof(g_tmp_path_buf[__idx]),
                "%s%c%s_%d", __dir,
#if defined(_WIN32)
                '\\',
#else
                '/',
#endif
                __name, test_process_id());
  return g_tmp_path_buf[__idx];
}

// 断言辅助：沿用原用例的 check(cond, what) 写法，落到 GoogleTest 的
// EXPECT_TRUE；失败信息由 gtest 统一记录/统计。
void
check(bool ok, const char *what)
{
  EXPECT_TRUE(ok) << what;
}

// 资源释放计数器：所有"恰好一次"断言都靠它们。
int g_base_ctor = 0, g_base_dtor = 0;
int g_file_closed = 0;
int g_sock_closed = 0;
int g_array_deleted = 0;
int g_pool_freed = 0;
int g_throws_dtor = 0;

// ---------------------------------------------------------------------------
// 自定义删除器（C++98 不允许局部类作模板实参，统一放命名空间作用域）
// ---------------------------------------------------------------------------
struct FileCloser
{
  void
  operator()(std::FILE *f) const
  {
    if (f)
      {
        std::fclose(f);
        ++g_file_closed;
      }
  }
};

// fd 关闭的跨平台入口（Windows 走 CRT 的 _close，POSIX 走 close）。
inline int
close_fd(int fd)
{
#if defined(_WIN32)
  return ::_close(fd);
#else
  return ::close(fd);
#endif
}

struct SockCloser
{
  void
  operator()(int *fd) const
  {
    if (fd)
      {
        close_fd(*fd);
        ++g_sock_closed;
        delete fd;
      }
  }
};

struct ArrCloser
{
  void
  operator()(int *p) const
  {
    delete[] p;
    ++g_array_deleted;
  }
};

struct PoolBlock
{
  explicit PoolBlock(std::size_t n) : data(new char[n]) { data[0] = '\0'; }
  ~PoolBlock()
  {
    delete[] data;
    ++g_pool_freed;
  }
  char *data;
};

struct PoolCloser
{
  void
  operator()(PoolBlock *b) const
  {
    delete b;
  }
};

// ---------------------------------------------------------------------------
// 1. 多态菱形继承：Base <- Left/Right(虚继承) <- Bottom
// ---------------------------------------------------------------------------
struct Base
{
  Base() : base_value(7) { ++g_base_ctor; }
  virtual ~Base() { ++g_base_dtor; }
  virtual int
  kind() const
  {
    return 0;
  }
  int base_value;
  char pad[24]; // 让虚基类偏移非零，暴露"忘记做指针调整"的 bug
};

struct Left : virtual Base
{
  Left() : left_value(11) {}
  virtual ~Left() {}
  virtual int
  kind() const
  {
    return 1;
  }
  int left_value;
};

struct Right : virtual Base
{
  Right() : right_value(13) {}
  virtual ~Right() {}
  virtual int
  kind() const
  {
    return 2;
  }
  int right_value;
};

struct Bottom : Left, Right
{
  Bottom() : bottom_value(42) {}
  virtual ~Bottom() {}
  virtual int
  kind() const
  {
    return 3;
  }
  int bottom_value;
};

// ---------------------------------------------------------------------------
// 2. 带复杂资源的菱形对象：资源随对象析构释放，经虚基类指针销毁也应恰好一次
// ---------------------------------------------------------------------------
struct ResourceBottom : Left, Right
{
  explicit ResourceBottom(const char *path)
    : file(std::fopen(path, "w+"), FileCloser()), array(new int[16])
  {
    for (int i = 0; i < 16; ++i)
      array[i] = i;
  }
  virtual ~ResourceBottom() {}
  virtual int
  kind() const
  {
    return 4;
  }

  cxx14::shared_ptr<std::FILE> file;
  cxx14::unique_ptr<int[]> array;
};

// ---------------------------------------------------------------------------
// 3. enable_shared_from_this + 菱形
// ---------------------------------------------------------------------------
struct EsftBase
{
  virtual ~EsftBase() {}
  virtual int value() const = 0;
};

struct EsftLeft : virtual EsftBase
{
};
struct EsftRight : virtual EsftBase
{
};

struct EsftBottom : EsftLeft,
                    EsftRight,
                    cxx14::enable_shared_from_this<EsftBottom>
{
  EsftBottom() : v(99) {}
  virtual int
  value() const
  {
    return v;
  }
  int v;
};

// ---------------------------------------------------------------------------
// 4. 父子环：parent 用 shared_ptr，child 回边用 weak_ptr
// ---------------------------------------------------------------------------
struct TreeNode
{
  explicit TreeNode(int d) : depth(d) {}
  int depth;
  cxx14::shared_ptr<TreeNode> child;
  cxx14::weak_ptr<TreeNode> parent;
};

// 5. 构造中抛异常：验证 make_shared/unique_ptr 不泄漏
struct Throwing
{
  explicit Throwing(bool do_throw)
  {
    if (do_throw)
      throw int(1);
  }
  ~Throwing() { ++g_throws_dtor; }
};

// ---------------------------------------------------------------------------
// 6. 多线程压力：多个线程对同一个菱形对象做共享/转型/释放
// ---------------------------------------------------------------------------
struct ThreadArg
{
  cxx14::shared_ptr<Bottom> shared;
  cxx14::shared_ptr<Base> base;
  int iterations;
  int errors;
};

extern "C" void *thread_body(void *p);

void *
thread_body(void *p)
{
  ThreadArg *arg = static_cast<ThreadArg *>(p);
  for (int i = 0; i < arg->iterations; ++i)
    {
      // 共享：+1 引用
      cxx14::shared_ptr<Bottom> local(arg->shared);
      if (local->kind() != 3)
        ++arg->errors;

      // 向上转型到虚基类，检查指针调整
      cxx14::shared_ptr<Base> up(local);
      if (up.get() != static_cast<Base *>(arg->shared.get()))
        ++arg->errors;
      if (up->base_value != 7)
        ++arg->errors;

      // 跨虚继承动态转型回派生类
      cxx14::shared_ptr<Bottom> back(cxx14::dynamic_pointer_cast<Bottom>(up));
      if (!back || back.get() != arg->shared.get())
        ++arg->errors;

      // 弱引用观察
      cxx14::weak_ptr<Base> w(up);
      if (w.expired() || w.lock().get() != up.get())
        ++arg->errors;
    }
  return 0;
}

} // namespace


TEST(DiamondResource, unique_ptr_diamond)
{
  // =====================================================================
  // A. 菱形继承下的 unique_ptr：指针调整 + 虚析构
  // =====================================================================
  {
    Bottom *raw = new Bottom();
    cxx14::unique_ptr<Bottom> up(raw);
    check(up->bottom_value == 42, "unique_ptr<Bottom> 访问派生成员");

    cxx14::unique_ptr<Base> ub(cxx14::move(up));
    check(up.get() == 0, "unique_ptr 移动后源为空");
    check(ub.get() == static_cast<Base *>(raw),
          "unique_ptr 转虚基类时指针偏移正确");
    check(ub->kind() == 3, "经虚基类指针虚调用到派生实现");
    int ctor_now = g_base_ctor;
    int dtor_now = g_base_dtor;
    ub.reset();
    check(g_base_dtor == dtor_now + 1 && ctor_now - dtor_now == 1,
          "unique_ptr 释放后虚基类析构一次");
  }
}

TEST(DiamondResource, shared_ptr_diamond)
{
  // =====================================================================
  // B. 菱形继承下的 shared_ptr：转换、转型、别名构造
  // =====================================================================
  {
    cxx14::shared_ptr<Bottom> sb(new Bottom());
    check(sb.use_count() == 1, "shared_ptr<Bottom> use_count==1");

    cxx14::shared_ptr<Base> sbase(sb);
    cxx14::shared_ptr<Left> sleft(sb);
    cxx14::shared_ptr<Right> sright(sb);

    check(sbase.get() == static_cast<Base *>(sb.get()),
          "shared_ptr 转虚基类指针偏移正确");
    check(sleft.get() == static_cast<Left *>(sb.get()),
          "shared_ptr 转 Left 指针偏移正确");
    check(sright.get() == static_cast<Right *>(sb.get()),
          "shared_ptr 转 Right 指针偏移正确");
    check(sb.use_count() == 4, "四次共享同一控制块 use_count==4");
    check(sbase->base_value == 7 && sleft->left_value == 11
            && sright->right_value == 13,
          "各子对象数据可访问");

    cxx14::shared_ptr<Bottom> sback(cxx14::dynamic_pointer_cast<Bottom>(sbase));
    check(sback && sback.get() == sb.get(),
          "dynamic_pointer_cast<Bottom>(shared_ptr<Base>) 正确");
    check(sback.use_count() == 5, "转型后共享同一控制块");

    // 注意：虚基类不能 static_cast 向下转型（C++ 规则），这里从派生类
    // shared_ptr<Bottom> 静转为 Left，验证非虚路径的指针调整。
    cxx14::shared_ptr<Left> sl2(cxx14::static_pointer_cast<Left>(sb));
    check(sl2.get() == static_cast<Left *>(sb.get()),
          "static_pointer_cast<Left>(shared_ptr<Bottom>) 指针正确");

    cxx14::shared_ptr<const Base> sc(sbase);
    check(cxx14::const_pointer_cast<Base>(sc).get() == sbase.get(),
          "const_pointer_cast 保持同一对象");

    cxx14::shared_ptr<int> alias(sb, &sb->bottom_value);
    check(alias.get() == &sb->bottom_value, "别名构造 get() 指向成员");
    check(alias.use_count() == sb.use_count(), "别名构造共享控制块");
    *alias = 100;
    check(sb->bottom_value == 100, "别名构造写入可见");

    cxx14::weak_ptr<Base> wb(sbase);
    check(!wb.expired(), "weak_ptr 未过期");
    cxx14::shared_ptr<Base> locked(wb.lock());
    check(locked.get() == sbase.get(), "weak_ptr::lock 指向同一对象");
    check(wb.use_count() == sb.use_count(), "weak_ptr::use_count 一致");
  }

  check(g_base_dtor == g_base_ctor, "全部 shared_ptr 释放后虚基类析构一次");
}

TEST(DiamondResource, enable_shared_from_this_diamond)
{
  // =====================================================================
  // C. enable_shared_from_this + 菱形
  // =====================================================================
  {
    cxx14::shared_ptr<EsftBottom> p(new EsftBottom());
    cxx14::shared_ptr<EsftBottom> q(p->shared_from_this());
    check(q.get() == p.get(), "菱形 + enable_shared_from_this 同一对象");
    check(p.use_count() == 2, "shared_from_this 增加引用");
    cxx14::shared_ptr<EsftBase> b(p);
    check(b->value() == 99, "菱形 enable_shared_from_this 虚调用正确");
  }
}

TEST(DiamondResource, weak_parent_child)
{
  // =====================================================================
  // D. 父子环：weak_ptr 打断，无泄漏
  // =====================================================================
  {
    cxx14::shared_ptr<TreeNode> root(new TreeNode(0));
    cxx14::shared_ptr<TreeNode> child(new TreeNode(1));
    root->child = child;
    child->parent = root;

    check(root.use_count() == 1, "父节点 use_count 不受 weak 影响");
    check(!child->parent.expired(), "子节点 weak 指向父节点有效");
    check(child->parent.lock().get() == root.get(), "weak 升级父节点正确");
    child.reset();
    check(root->child.use_count() == 1, "子节点仅被父持有");
    root.reset();
  }
}

TEST(DiamondResource, file_resource)
{
  // =====================================================================
  // E. 复杂资源 1：FILE* 自定义删除器 + 别名构造，恰好释放一次
  // =====================================================================
  {
    int closed_before = g_file_closed;
    {
      std::FILE *fp = std::fopen(tmp_path(0, "cxx14_diamond_test.txt"), "w+");
      if (fp == 0)
        {
          // task-142/156（A 类测试缺陷）：TMPDIR 指向不存在/不可写目录时 fopen 失败，
          // 旧代码只 check（EXPECT 非致命）就继续 std::fputs(NULL)/fflush(NULL) → SIGSEGV。
          // 这里按环境 SKIP 处理：不碰 NULL FILE*，进程正常退出（正式验收由
          // probe/acceptance/run_machine.sh 的 TMPDIR 预检兜底并报 FAIL）。
          std::fprintf(stderr,
                       "[  SKIP  ] DiamondResource.file_resource: fopen 失败（TMPDIR 无效/不可写？），"
                       "不执行文件资源断言\n");
          return;
        }
      cxx14::shared_ptr<std::FILE> file(fp, FileCloser());
      cxx14::weak_ptr<std::FILE> wfile(file);
      check(!wfile.expired(), "weak_ptr<FILE> 有效");

      cxx14::shared_ptr<void> alias(file, static_cast<void *>(fp));
      check(alias.get() == static_cast<void *>(fp), "FILE 别名构造");
      check(alias.use_count() == 2, "FILE 别名共享控制块");

      std::fputs("diamond-resource", fp);
      std::fflush(fp);
    }
    check(g_file_closed == closed_before + 1, "FILE 恰好关闭一次");

    // 资源嵌在菱形对象里，经虚基类指针销毁
    int file_before = g_file_closed;
    {
      cxx14::shared_ptr<Base> holder(
        new ResourceBottom(tmp_path(1, "cxx14_diamond_res.txt")));
      check(holder->kind() == 4, "虚基类指针虚调用到资源派生类");
      check(holder.use_count() == 1, "资源对象 use_count==1");
      cxx14::shared_ptr<ResourceBottom> h(
        cxx14::dynamic_pointer_cast<ResourceBottom>(holder));
      check(h && h->array.get() != 0 && h->array[3] == 3,
            "资源对象内 unique_ptr<int[]> 可访问");
    }
    check(g_file_closed == file_before + 1,
          "嵌在菱形对象内的 FILE 随对象析构释放一次");
  }
}

TEST(DiamondResource, fd_resource)
{
  // =====================================================================
  // F. 复杂资源 2：一对 fd（POSIX socketpair / Windows 匿名管道）+ 读写 +
  //    各自释放
  // =====================================================================
  {
    int fds[2];
#if defined(_WIN32)
    // 管道单向：fds[0] 是读端、fds[1] 是写端（见文件头平台适配说明）。
    int rc = ::_pipe(fds, 4096, _O_BINARY);
    check(rc == 0, "pipe 创建成功（socketpair 的 Windows 等价）");
#else
    int rc = ::socketpair(AF_UNIX, SOCK_STREAM, 0, fds);
    check(rc == 0, "socketpair 创建成功");
#endif
    if (rc == 0)
      {
        int closed_before = g_sock_closed;
        {
          cxx14::shared_ptr<int> a(new int(fds[0]), SockCloser());
          cxx14::shared_ptr<int> b(new int(fds[1]), SockCloser());
          const char *msg = "ping";
#if defined(_WIN32)
          int n = ::_write(*b, msg, 4); // 管道写端 = fds[1]
#else
          ssize_t n = ::write(*a, msg, 4); // socketpair 双向，写哪端都行
#endif
          check(n == 4, "fd 写入成功");
          char buf[8] = { 0 };
#if defined(_WIN32)
          int m = ::_read(*a, buf, sizeof(buf)); // 管道读端 = fds[0]
#else
          ssize_t m = ::read(*b, buf, sizeof(buf));
#endif
          check(m == 4 && std::memcmp(buf, "ping", 4) == 0, "fd 读出相同数据");
          check(a.use_count() == 1 && b.use_count() == 1, "两端各自独占控制块");
        }
        check(g_sock_closed == closed_before + 2, "两端 fd 各释放一次");
      }
  }
}

TEST(DiamondResource, pool_buffer_custom_deleter)
{
  // =====================================================================
  // G. 复杂资源 3：池化缓冲区、unique_ptr 自定义删除器、构造抛异常
  // =====================================================================
  {
    int freed_before = g_pool_freed;
    {
      cxx14::shared_ptr<PoolBlock> block(new PoolBlock(256), PoolCloser());
      cxx14::weak_ptr<PoolBlock> wb(block);
      check(!wb.expired() && block->data[0] == '\0', "池化缓冲区可用");
      block.reset();
      check(wb.expired(), "池化缓冲区释放后 weak 过期");
    }
    check(g_pool_freed == freed_before + 1, "池化缓冲区恰好释放一次");

    int deleted_before = g_array_deleted;
    {
      cxx14::unique_ptr<int[], ArrCloser> arr(new int[8], ArrCloser());
      arr[2] = 22;
      check(arr[2] == 22, "unique_ptr 自定义删除器可访问");
    }
    check(g_array_deleted == deleted_before + 1,
          "unique_ptr 自定义删除器恰好释放一次");

    int dtor_before = g_throws_dtor;
    try
      {
        cxx14::shared_ptr<Throwing> t(cxx14::make_shared<Throwing>(true));
        check(false, "Throwing 应抛异常");
      }
    catch (int)
      {
        check(true, "make_shared 构造抛异常被捕获");
      }
    try
      {
        cxx14::unique_ptr<Throwing> t(new Throwing(true));
        check(false, "unique_ptr Throwing 应抛异常");
      }
    catch (int)
      {
        check(true, "unique_ptr 构造抛异常被捕获");
      }
    check(g_throws_dtor == dtor_before, "抛异常时未构造对象不析构");
  }
}

TEST(DiamondResource, atomic_free_functions)
{
  // =====================================================================
  // H. shared_ptr 原子自由函数（单线程语义）
  // =====================================================================
  {
    cxx14::shared_ptr<Bottom> a(new Bottom());
    cxx14::shared_ptr<Bottom> b;
    cxx14::atomic_store(&b, a);
    check(b.get() == a.get() && a.use_count() == 2, "atomic_store 共享");

    cxx14::shared_ptr<Bottom> c(cxx14::atomic_load(&b));
    check(c.get() == a.get(), "atomic_load 读回同一对象");

    cxx14::shared_ptr<Bottom> d(new Bottom());
    cxx14::shared_ptr<Bottom> old(cxx14::atomic_exchange(&d, a));
    check(d.get() == a.get() && old.get() != a.get(),
          "atomic_exchange 换入新值返回旧值");

    cxx14::shared_ptr<Bottom> expected(cxx14::atomic_load(&d));
    cxx14::shared_ptr<Bottom> desired(new Bottom());
    bool ok = cxx14::atomic_compare_exchange_strong(&d, &expected, desired);
    check(ok, "atomic_compare_exchange_strong 成功");
    check(d.get() == desired.get(), "CAS 后值为 desired");
  }
}

TEST(DiamondResource, multithread_stress)
{
  // =====================================================================
  // I. 多线程并发拷贝/转型/释放
  // =====================================================================
  {
    const int kThreads = 4;
    const int kIters = 20000;
    cxx14::shared_ptr<Bottom> shared(new Bottom());
    ThreadArg args[kThreads];
    pthread_t tids[kThreads];
    bool created[kThreads];

    int created_count = 0;
    for (int i = 0; i < kThreads; ++i)
      {
        args[i].shared = shared;
        args[i].base = shared;
        args[i].iterations = kIters;
        args[i].errors = 0;
        int rc = pthread_create(&tids[i], 0, thread_body, &args[i]);
        created[i] = (rc == 0);
        if (created[i])
          ++created_count;
        check(rc == 0, "pthread_create 成功");
      }
    // task-142/156（A 类测试缺陷）：只 join 创建成功的线程。旧代码无条件 join，
    // pthread_create 失败（资源耗尽）时会对未初始化 pthread_t 调 join → SIGSEGV/abort。
    for (int i = 0; i < kThreads; ++i)
      if (created[i])
        pthread_join(tids[i], 0);

    int errors = 0;
    for (int i = 0; i < kThreads; ++i)
      errors += args[i].errors;
    check(errors == 0, "多线程共享/转型/弱引用全部正确");
    if (created_count == kThreads)
      check(shared.use_count() == 1 + 2 * kThreads,
            "线程结束后 use_count 回到 1+2*线程数（args 仍持有）");

    shared.reset();
    for (int i = 0; i < kThreads; ++i)
      {
        args[i].shared.reset();
        args[i].base.reset();
      }
    check(g_base_dtor == g_base_ctor, "压力测试后对象恰好析构一次");
  }
}
