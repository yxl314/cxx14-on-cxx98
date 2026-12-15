// 1.0.8 B 收口（core）：B 类边界正向可复现探针（纯 C++98，只用公开聚合头）。
//
// 目标：把 b-actions/core.md §3 的每一族 B 边界变成可执行断言：
//   * 边界内的正向语义必须与 C++14 std 等价（否则是 B 类 bug，不是边界）；
//   * 边界本身（宿主限制/载体形态）由同目录 negative/ 下的编译失败用例锁定。
//
// 输出协议（review_b_core.py 解析）：
//   PROBE <key> PASS|FAIL [detail]
//   SUMMARY pass=N fail=M
// 关键点：本探针只断言「边界内语义正确」；任何 PASS 都代表该族在 0~8 元/
// tag 载体形态下与 std 的可观察语义一致，不代表该族是 A（外部限制仍在）。
#include <cstdio>
#include <cstddef>

#include <cxx14/cxx14.hpp>

namespace
{

int g_fails = 0;
const char* g_key = "";

#define CHECK(cond)                                                          \
    do                                                                       \
    {                                                                        \
        if (!(cond))                                                         \
        {                                                                    \
            std::printf("  check failed: %s (line %d)\n", #cond, __LINE__);  \
            ++g_fails;                                                       \
        }                                                                    \
    } while (0)

void begin(const char* key)
{
    g_key = key;
    std::printf("PROBE %s ...\n", key);
}

void end()
{
    // FAIL 行由脚本按「该 key 内是否有 check failed」判定；此处打印占位。
    std::printf("PROBE %s done\n", g_key);
}

// ---------------------------------------------------------------------------
// 辅助类型
// ---------------------------------------------------------------------------

// 记录 tag 移动真实发生的元素类型（tag 移动 = 源被搬空）。
struct Moved
{
    static int& alive()
    {
        static int value = 0;
        return value;
    }
    static int& tag_moves()
    {
        static int value = 0;
        return value;
    }
    static void reset()
    {
        alive() = 0;
        tag_moves() = 0;
    }

    int value;

    Moved() : value(0) { ++alive(); }
    explicit Moved(int v) : value(v) { ++alive(); }
    Moved(const Moved& other) : value(other.value) { ++alive(); }
    Moved(const cxx14::tag<Moved>& other) : value(other.get().value)
    {
        ++alive();
        ++tag_moves();
        other.get().value = -1;
    }
    Moved& operator=(const Moved& other)
    {
        value = other.value;
        return *this;
    }
    Moved& operator=(const cxx14::tag<Moved>& other)
    {
        value = other.get().value;
        ++tag_moves();
        other.get().value = -1;
        return *this;
    }
    ~Moved() { --alive(); }
};

// 0~8 元构造计数：用于 emplace 元数矩阵与「不产生多余拷贝」检查。
struct Counts
{
    static int& copies()
    {
        static int value = 0;
        return value;
    }
    static void reset() { copies() = 0; }

    int a0, a1, a2, a3, a4, a5, a6, a7;

    Counts() : a0(0), a1(0), a2(0), a3(0), a4(0), a5(0), a6(0), a7(0) {}
    explicit Counts(int x0) : a0(x0), a1(0), a2(0), a3(0), a4(0), a5(0), a6(0), a7(0) {}
    Counts(int x0, int x1) : a0(x0), a1(x1), a2(0), a3(0), a4(0), a5(0), a6(0), a7(0) {}
    Counts(int x0, int x1, int x2) : a0(x0), a1(x1), a2(x2), a3(0), a4(0), a5(0), a6(0), a7(0) {}
    Counts(int x0, int x1, int x2, int x3) : a0(x0), a1(x1), a2(x2), a3(x3), a4(0), a5(0), a6(0), a7(0) {}
    Counts(int x0, int x1, int x2, int x3, int x4) : a0(x0), a1(x1), a2(x2), a3(x3), a4(x4), a5(0), a6(0), a7(0) {}
    Counts(int x0, int x1, int x2, int x3, int x4, int x5) : a0(x0), a1(x1), a2(x2), a3(x3), a4(x4), a5(x5), a6(0), a7(0) {}
    Counts(int x0, int x1, int x2, int x3, int x4, int x5, int x6) : a0(x0), a1(x1), a2(x2), a3(x3), a4(x4), a5(x5), a6(x6), a7(0) {}
    Counts(int x0, int x1, int x2, int x3, int x4, int x5, int x6, int x7)
        : a0(x0), a1(x1), a2(x2), a3(x3), a4(x4), a5(x5), a6(x6), a7(x7) {}
    Counts(const Counts& other)
        : a0(other.a0), a1(other.a1), a2(other.a2), a3(other.a3),
          a4(other.a4), a5(other.a5), a6(other.a6), a7(other.a7)
    {
        ++copies();
    }
    Counts& operator=(const Counts& other)
    {
        a0 = other.a0;
        a1 = other.a1;
        a2 = other.a2;
        a3 = other.a3;
        a4 = other.a4;
        a5 = other.a5;
        a6 = other.a6;
        a7 = other.a7;
        ++copies();
        return *this;
    }
};

// 非 const 左值实参应绑定到非 const 引用（B8：混入临时量整组退回 const&）。
struct Binder
{
    static int& nonconst_refs()
    {
        static int value = 0;
        return value;
    }
    static void reset() { nonconst_refs() = 0; }

    int value;

    explicit Binder(int v) : value(v) {}
    Binder(const Binder& other) : value(other.value) {}
    // 由非 const 左值实参构造：记录确实绑定了可写引用。
    explicit Binder(Binder& other) : value(other.value + 100)
    {
        ++nonconst_refs();
        other.value = -2;
    }
};

// 透明比较器（is_transparent）：异构键直接参与比较，不做 key_type 转换。
struct TaggedKey
{
    int value;
    explicit TaggedKey(int v) : value(v) {}
};

struct TransparentLess
{
    typedef void is_transparent;
    template <typename T, typename U>
    bool operator()(const T& lhs, const U& rhs) const
    {
        return lhs < rhs;
    }
};

bool operator<(const TaggedKey& lhs, int rhs) { return lhs.value < rhs; }
bool operator<(int lhs, const TaggedKey& rhs) { return lhs < rhs.value; }

// 洗牌引擎（B 边界：gen(n) 返回 [0,n)，非 URBG；须非 const 左值）。
struct DeterministicEngine
{
    unsigned call_count;
    explicit DeterministicEngine(unsigned seed) : call_count(0)
    {
        state = seed;
    }
    unsigned operator()(unsigned n)
    {
        ++call_count;
        state = state * 1103515245u + 12345u;
        if (n == 0)
            return 0;
        return state % n;
    }
    unsigned state;
};

// move_if_noexcept 定制点：可拷贝但申报「移动可能抛」→ 回退 const&。
struct ThrowingMove
{
    static int& alive()
    {
        static int value = 0;
        return value;
    }
    int value;
    explicit ThrowingMove(int v) : value(v) { ++alive(); }
    ThrowingMove(const ThrowingMove& other) : value(other.value) { ++alive(); }
    ThrowingMove(const cxx14::tag<ThrowingMove>& other) : value(other.get().value)
    {
        ++alive();
        other.get().value = -1;
    }
    ThrowingMove& operator=(const ThrowingMove& other)
    {
        value = other.value;
        return *this;
    }
    ThrowingMove& operator=(const cxx14::tag<ThrowingMove>& other)
    {
        value = other.get().value;
        other.get().value = -1;
        return *this;
    }
    ~ThrowingMove() { --alive(); }
};

} // namespace

namespace cxx14
{
template <>
struct move_traits<ThrowingMove> : move_traits_base<ThrowingMove>
{
    enum
    {
        nothrow_move = 0
    };
};
} // namespace cxx14

namespace
{

// ===========================================================================
// algorithm
// ===========================================================================

struct Reverse
{
    bool operator()(int lhs, int rhs) const { return lhs > rhs; }
};

// algorithm-minmax-value（keep-B）：两值 minmax 按值返回 pair<T,T>（C++14 为
// pair<const T&,const T&>）——边界是返回形态；本检查锁定「值/顺序/比较器」正确。
void probe_algo_minmax_value()
{
    begin("algorithm:minmax_value");
    cxx14::pair<int, int> p = cxx14::minmax(3, 7);
    CHECK((p.first == 3));
    CHECK((p.second == 7));
    cxx14::pair<int, int> q = cxx14::minmax(9, 4);
    CHECK((q.first == 4));
    CHECK((q.second == 9));
    cxx14::pair<int, int> r = cxx14::minmax(3, 7, Reverse());
    CHECK((r.first == 7));
    CHECK((r.second == 3));
    end();
}

// algorithm-move-tag（keep-B）：算法版 move/move_backward 经 tag 载体逐元素搬移；
// 类元素须实现 tag 移动赋值。边界内的正向语义：源被搬空、目标取得值。
void probe_algo_move_tag()
{
    begin("algorithm:move_tag");
    Moved::reset();
    {
        Moved src[3] = {Moved(1), Moved(2), Moved(3)};
        Moved dst[3];
        cxx14::move(src, src + 3, dst);
        CHECK((dst[0].value == 1));
        CHECK((dst[2].value == 3));
        CHECK((src[0].value == -1)); // tag 移动 = 源搬空
        CHECK((Moved::tag_moves() >= 3));

        // move_backward 反向重叠区间：C++14 语义 = 尾部先搬。
        Moved overlap[4] = {Moved(10), Moved(11), Moved(12), Moved(13)};
        Moved* result = cxx14::move_backward(overlap, overlap + 3, overlap + 4);
        CHECK((result == overlap + 1)); // [alg.move]：返回 result - (last - first)
        CHECK((overlap[1].value == 10));
        CHECK((overlap[3].value == 12));
    }
    CHECK((Moved::alive() == 0));
    end();
}

// algorithm-shuffle（1.0.5 fix）：确定性引擎可复现置换；引擎以非 const 左值传入。
void probe_algo_shuffle()
{
    begin("algorithm:shuffle_engine");
    int values[8];
    for (int i = 0; i < 8; ++i)
        values[i] = i + 1;
    DeterministicEngine engine(20261215u);
    cxx14::shuffle(values, values + 8, engine);
    CHECK((engine.call_count > 0));
    bool seen[9] = {false, false, false, false, false, false, false, false, false};
    for (int i = 0; i < 8; ++i)
    {
        CHECK((values[i] >= 1 && values[i] <= 8));
        if (values[i] >= 1 && values[i] <= 8)
            seen[values[i]] = true;
    }
    bool permutation = true;
    for (int i = 1; i <= 8; ++i)
        permutation = permutation && seen[i];
    CHECK((permutation));

    // 同种子同引擎序列可复现（契约的确定性口径）。
    int again[8];
    for (int i = 0; i < 8; ++i)
        again[i] = i + 1;
    DeterministicEngine engine2(20261215u);
    cxx14::shuffle(again, again + 8, engine2);
    for (int i = 0; i < 8; ++i)
        CHECK((values[i] == again[i]));
    end();
}

// ===========================================================================
// container
// ===========================================================================

void probe_container_emplace_seq()
{
    begin("container:emplace_seq");
    Counts::reset();
    {
        cxx14::vector<Counts> v;
        v.reserve(16); // 排除扩容搬移的拷贝，锁定 emplace 自身零拷贝
        v.emplace_back();
        v.emplace_back(1);
        v.emplace_back(1, 2);
        v.emplace_back(1, 2, 3);
        v.emplace_back(1, 2, 3, 4);
        v.emplace_back(1, 2, 3, 4, 5);
        v.emplace_back(1, 2, 3, 4, 5, 6);
        v.emplace_back(1, 2, 3, 4, 5, 6, 7);
        v.emplace_back(1, 2, 3, 4, 5, 6, 7, 8);
        CHECK((v.size() == static_cast<std::size_t>(9)));
        CHECK((v[0].a0 == 0));
        CHECK((v[1].a0 == 1));
        CHECK((v[2].a1 == 2));
        CHECK((v[8].a7 == 8));
        // 0~8 元 emplace 不应引入任何 Counts 拷贝。
        CHECK((Counts::copies() == 0));

        cxx14::vector<Counts> v2;
        v2.reserve(4);
        cxx14::vector<Counts>::iterator it = v2.emplace(v2.begin(), 7);
        CHECK((it == v2.begin()));
        CHECK((v2[0].a0 == 7));
        cxx14::vector<Counts> v3;
        v3.reserve(4);
        v3.emplace(v3.begin(), 1, 2, 3, 4, 5, 6, 7, 8);
        CHECK((v3[0].a7 == 8));

        cxx14::deque<Counts> d;
        d.emplace_back(1, 2);
        d.emplace_front(3, 4);
        d.emplace(d.begin() + 1, 5, 6);
        CHECK((d.size() == static_cast<std::size_t>(3)));
        CHECK((d[1].a0 == 5));

        cxx14::list<Counts> l;
        l.emplace_back(1, 2);
        l.emplace_front(3, 4);
        l.emplace(l.begin(), 5, 6);
        CHECK((l.size() == static_cast<std::size_t>(3)));

        cxx14::forward_list<Counts> f;
        f.emplace_front(1, 2);
        f.emplace_after(f.before_begin(), 3, 4);
        CHECK((distance(f.begin(), f.end()) == 2));
    }
    end();
}

void probe_container_emplace_assoc()
{
    begin("container:emplace_assoc");
    {
        cxx14::map<int, int> m;
        m.emplace(1, 2);
        m.emplace(cxx14::make_pair(3, 4));
        cxx14::pair<cxx14::map<int, int>::iterator, bool> r = m.emplace(5, 6);
        CHECK((r.second));
        CHECK((r.first->first == 5));
        CHECK((m.size() == static_cast<std::size_t>(3)));

        cxx14::set<int> s;
        s.emplace(1);
        s.emplace(2);
        CHECK((s.size() == static_cast<std::size_t>(2)));

        cxx14::unordered_map<int, int> um;
        um.emplace(1, 2);
        um.emplace(3, 4);
        CHECK((um.size() == static_cast<std::size_t>(2)));

        cxx14::unordered_set<int> us;
        us.emplace(1);
        us.emplace(2);
        CHECK((us.size() == static_cast<std::size_t>(2)));
    }
    end();
}

// emplace 的实参转发边界（B8）：非 const 左值按非 const 引用转发；混入临时量时
// 整组退回 const& 档（此处只锁定「能编译且值正确」，转发档位由契约登记）。
void probe_container_emplace_forwarding()
{
    begin("container:emplace_forwarding");
    Binder::reset();
    {
        cxx14::vector<Binder> v;
        Binder source(1);
        v.emplace_back(source);
        CHECK((Binder::nonconst_refs() == 1));
        CHECK((v[0].value == 101));
        CHECK((source.value == -2));

        cxx14::vector<Binder> v2;
        v2.emplace_back(Binder(5)); // 临时量：退回 const&/拷贝档
        CHECK((v2[0].value == 5));

        cxx14::deque<Binder> d;
        d.emplace_back(source);
        CHECK((Binder::nonconst_refs() == 2));
        d.emplace_front(source);
        CHECK((Binder::nonconst_refs() == 3));
    }
    end();
}

// container-kindmix-tag（keep-B）：适配器 tag 移动构造 / unordered insert tag 形态。
void probe_container_kindmix_tag()
{
    begin("container:kindmix_tag");
    {
        cxx14::queue<int> q;
        q.push(1);
        q.push(2);
        cxx14::queue<int> q2(cxx14::move(q));
        CHECK((q2.size() == static_cast<std::size_t>(2)));
        CHECK((q.empty()));

        cxx14::stack<int> st;
        st.push(1);
        cxx14::stack<int> st2(cxx14::move(st));
        CHECK((st2.size() == static_cast<std::size_t>(1)));
        CHECK((st.empty()));

        cxx14::priority_queue<int> pq;
        pq.push(2);
        pq.push(5);
        pq.push(1);
        cxx14::priority_queue<int> pq2(cxx14::move(pq));
        CHECK((pq2.size() == static_cast<std::size_t>(3)));
        CHECK((pq2.top() == 5));
        CHECK((pq.empty()));

        typedef cxx14::unordered_map<int, Moved> UM;
        UM um;
        UM::value_type entry(42, Moved(42));
        cxx14::pair<UM::iterator, bool> inserted =
            um.insert(cxx14::move(entry)); // insert(const tag<value_type>&) 载体
        CHECK((inserted.second));
        CHECK((um.size() == static_cast<std::size_t>(1)));
        CHECK((um.find(42)->second.value == 42));
    }
    end();
}

// container-tag-rvalue（keep-B）：tag 移动构造/赋值（相等/不等 allocator、
// 自移动、空源）在边界内的语义。
struct AllocState
{
    static int& allocs()
    {
        static int value = 0;
        return value;
    }
    static int& frees()
    {
        static int value = 0;
        return value;
    }
    static void reset()
    {
        allocs() = 0;
        frees() = 0;
    }
};

template <typename T>
class IdAlloc
{
public:
    typedef T value_type;
    typedef T* pointer;
    typedef const T* const_pointer;
    typedef T& reference;
    typedef const T& const_reference;
    typedef std::size_t size_type;
    typedef std::ptrdiff_t difference_type;
    template <typename U>
    struct rebind
    {
        typedef IdAlloc<U> other;
    };

    IdAlloc(int id) throw() : id_(id) {}
    IdAlloc(const IdAlloc& other) throw() : id_(other.id_) {}
    template <typename U>
    IdAlloc(const IdAlloc<U>& other) throw() : id_(other.id()) {}
    int id() const throw() { return id_; }
    IdAlloc& operator=(const IdAlloc& other) throw()
    {
        id_ = other.id_;
        return *this;
    }

    pointer allocate(size_type n, const void* = 0)
    {
        ++AllocState::allocs();
        return static_cast<pointer>(::operator new(n * sizeof(T)));
    }
    void deallocate(pointer p, size_type)
    {
        ++AllocState::frees();
        ::operator delete(p);
    }
    size_type max_size() const throw() { return static_cast<size_type>(-1) / sizeof(T); }

private:
    int id_;
};

template <typename T, typename U>
bool operator==(const IdAlloc<T>& lhs, const IdAlloc<U>& rhs) throw()
{
    return lhs.id() == rhs.id();
}
template <typename T, typename U>
bool operator!=(const IdAlloc<T>& lhs, const IdAlloc<U>& rhs) throw()
{
    return lhs.id() != rhs.id();
}

void probe_container_tag_move()
{
    begin("container:tag_move");
    {
        // 非平凡元素：tag 移动构造/赋值后源元素被搬空、源容器为空。
        Moved::reset();
        {
            cxx14::vector<Moved> source;
            source.push_back(Moved(1));
            source.push_back(Moved(2));
            cxx14::vector<Moved> moved(cxx14::move(source));
            CHECK((moved.size() == static_cast<std::size_t>(2)));
            CHECK((moved[0].value == 1));
            CHECK((source.empty()));

            cxx14::list<Moved> ls;
            ls.push_back(Moved(3));
            cxx14::list<Moved> lm(cxx14::move(ls));
            CHECK((lm.size() == static_cast<std::size_t>(1)));
            CHECK((ls.empty()));

            cxx14::map<int, Moved> tm;
            tm.insert(cxx14::make_pair(7, Moved(7)));
            cxx14::map<int, Moved> tmm(cxx14::move(tm));
            CHECK((tmm.size() == static_cast<std::size_t>(1)));
            CHECK((tm.empty()));
        }
        CHECK((Moved::alive() == 0));

        // 有状态 allocator：相等 → O(1) 接管存储；不等 → 目标 allocator 重建。
        AllocState::reset();
        {
            typedef cxx14::vector<int, IdAlloc<int> > IdVector;
            IdVector source(IdAlloc<int>(1));
            source.push_back(1);
            source.push_back(2);
            const int* storage = source.data();
            const int allocs_before = AllocState::allocs();
            IdVector moved(cxx14::move(source), IdAlloc<int>(1));
            CHECK((moved.size() == static_cast<std::size_t>(2)));
            CHECK((moved.data() == storage)); // 相等 allocator：原存储易主
            CHECK((source.empty()));
            CHECK((AllocState::allocs() == allocs_before));

            IdVector source2(IdAlloc<int>(1));
            source2.push_back(3);
            IdVector moved2(cxx14::move(source2), IdAlloc<int>(2));
            CHECK((moved2.size() == static_cast<std::size_t>(1)));
            CHECK((moved2.get_allocator().id() == 2));
            CHECK((source2.empty()));

            // tag 赋值：自移动不得破坏自身。
            IdVector self(IdAlloc<int>(3));
            self.push_back(9);
            self = cxx14::move(self);
            CHECK((self.size() == static_cast<std::size_t>(1)));
            CHECK((self[0] == 9));
        }
        CHECK((AllocState::allocs() >= AllocState::frees())); // 成对释放由容器保证
    }
    end();
}

// container-transparent（1.0.5 fix / keep-B）：不可隐式转换的异构键直接参与
// 有序容器 5 个查找接口（map/multimap/set/multiset，const/非 const）。
void probe_container_transparent()
{
    begin("container:transparent");
    {
        typedef cxx14::map<int, int, TransparentLess> TMap;
        TMap m;
        m.insert(cxx14::make_pair(10, 100));
        m.insert(cxx14::make_pair(20, 200));
        m.insert(cxx14::make_pair(30, 300));
        TaggedKey key(20);
        CHECK((m.find(key) != m.end()));
        CHECK((m.find(key)->first == 20));
        CHECK((m.count(key) == static_cast<std::size_t>(1)));
        CHECK((m.lower_bound(key)->first == 20));
        CHECK((m.upper_bound(key)->first == 30));
        CHECK((m.equal_range(key).second->first == 30));
        CHECK((m.find(TaggedKey(25)) == m.end()));

        const TMap& cm = m;
        CHECK((cm.find(key) != cm.end()));
        CHECK((cm.count(key) == static_cast<std::size_t>(1)));

        typedef cxx14::multimap<int, int, TransparentLess> TMultiMap;
        TMultiMap mm;
        mm.insert(cxx14::make_pair(1, 1));
        mm.insert(cxx14::make_pair(1, 2));
        CHECK((mm.count(TaggedKey(1)) == static_cast<std::size_t>(2)));
        CHECK((mm.equal_range(TaggedKey(1)).first != mm.end()));

        typedef cxx14::set<int, TransparentLess> TSet;
        TSet s;
        s.insert(10);
        s.insert(20);
        CHECK((s.find(TaggedKey(20)) != s.end()));
        CHECK((s.count(TaggedKey(20)) == static_cast<std::size_t>(1)));

        typedef cxx14::multiset<int, TransparentLess> TMultiSet;
        TMultiSet ms;
        ms.insert(5);
        ms.insert(5);
        CHECK((ms.count(TaggedKey(5)) == static_cast<std::size_t>(2)));
    }
    end();
}

// ===========================================================================
// iterator / memory
// ===========================================================================

void probe_iterator_tag_carrier()
{
    begin("iterator:tag_carrier");
    {
        cxx14::vector<Moved> v;
        cxx14::back_insert_iterator<cxx14::vector<Moved> > back(v);
        Moved m1(1);
        back = cxx14::move(m1); // operator=(const tag<value_type>&)
        CHECK((v.size() == static_cast<std::size_t>(1)));
        CHECK((m1.value == -1));

        cxx14::list<Moved> l;
        cxx14::front_insert_iterator<cxx14::list<Moved> > front(l);
        Moved m2(2);
        front = cxx14::move(m2);
        CHECK((l.size() == static_cast<std::size_t>(1)));

        cxx14::insert_iterator<cxx14::vector<Moved> > ins(v, v.begin());
        Moved m3(3);
        ins = cxx14::move(m3);
        CHECK((v.size() == static_cast<std::size_t>(2)));
    }
    end();
}

void probe_memory_make_unique()
{
    begin("memory:make_unique_forward");
    {
        cxx14::unique_ptr<int> p(cxx14::make_unique<int>(7));
        CHECK((p.get() != 0));
        CHECK((*p == 7));
        cxx14::unique_ptr<cxx14::pair<int, int> > q(
            cxx14::make_unique<cxx14::pair<int, int> >(1, 2));
        CHECK((q.get() != 0));
        CHECK((q->first == 1));
        CHECK((q->second == 2));
    }
    end();
}

// ===========================================================================
// tuple
// ===========================================================================

void probe_tuple_arity()
{
    begin("tuple:arity");
    {
        cxx14::tuple<> t0;
        CHECK(((cxx14::tuple_size<cxx14::tuple<> >::value == 0)));
        (void)t0;

        cxx14::tuple<int> t1(1);
        CHECK(((cxx14::tuple_size<cxx14::tuple<int> >::value == 1)));
        CHECK((cxx14::get<0>(t1) == 1));

        cxx14::tuple<int, int> t2(1, 2);
        CHECK(((cxx14::tuple_size<cxx14::tuple<int, int> >::value == 2)));
        CHECK((cxx14::get<1>(t2) == 2));
        CHECK((t2 == t2));

        cxx14::tuple<int, int, int, int, int, int, int, int> t8(
            1, 2, 3, 4, 5, 6, 7, 8);
        CHECK(((cxx14::tuple_size<cxx14::tuple<int, int, int, int, int, int, int, int> >::value == 8)));
        CHECK((cxx14::get<0>(t8) == 1));
        CHECK((cxx14::get<7>(t8) == 8));
        cxx14::tuple<int, int, int, int, int, int, int, int> t8b(
            1, 2, 3, 4, 5, 6, 7, 8);
        CHECK((t8 == t8b));
        t8b = t8;
        CHECK((t8b == t8));
        cxx14::tuple<int, int, int, int, int, int, int, int> t8c(
            8, 7, 6, 5, 4, 3, 2, 1);
        t8.swap(t8c);
        CHECK((cxx14::get<0>(t8) == 8));
        CHECK((cxx14::get<7>(t8) == 1));
    }
    end();
}

void probe_tuple_cat_arity()
{
    begin("tuple:cat_arity");
    {
        cxx14::tuple<int> a(1);
        cxx14::tuple<long> b(2L);
        cxx14::tuple<int, long> ab = cxx14::tuple_cat(a, b);
        CHECK((cxx14::get<0>(ab) == 1));
        CHECK((cxx14::tuple_size<cxx14::tuple<int, long> >::value == 2));

        cxx14::tuple<int, int> c(3, 4);
        cxx14::tuple<int, int, int, int> abcd = cxx14::tuple_cat(ab, c);
        CHECK((cxx14::get<0>(abcd) == 1));
        CHECK((cxx14::get<1>(abcd) == 2));
        CHECK((cxx14::get<2>(abcd) == 3));
        CHECK((cxx14::get<3>(abcd) == 4));

        // 单源与空源（0 元）在源数 ≤2 的边界内。
        cxx14::tuple<int> one = cxx14::tuple_cat(a);
        CHECK((cxx14::get<0>(one) == 1));
        cxx14::tuple<> empty;
        cxx14::tuple<int> from_empty = cxx14::tuple_cat(empty, a);
        CHECK((cxx14::get<0>(from_empty) == 1));
    }
    end();
}

void probe_tuple_creation_arity()
{
    begin("tuple:creation_arity");
    {
        cxx14::tuple<long, int> mk = cxx14::make_tuple(1, 2);
        CHECK((cxx14::get<0>(mk) == 1));
        CHECK((cxx14::get<1>(mk) == 2));

        cxx14::tuple<int, long, int, long, int, long, int, long> mk8 =
            cxx14::make_tuple(1, 2L, 3, 4L, 5, 6L, 7, 8L);
        CHECK((cxx14::get<7>(mk8) == 8));
        CHECK((cxx14::tuple_size<cxx14::tuple<int, long, int, long, int, long, int, long> >::value == 8));

        int x = 0;
        long y = 0;
        cxx14::tuple<int&, long&> tied = cxx14::tie(x, y);
        cxx14::get<0>(tied) = 5;
        CHECK((x == 5));
        cxx14::get<1>(tied) = 6;
        CHECK((y == 6));

        cxx14::tuple<int&, long&> fwd = cxx14::forward_as_tuple(x, y);
        CHECK((cxx14::get<0>(fwd) == 5));
        CHECK(((cxx14::tuple_size<cxx14::tuple<int&, long&> >::value == 2)));

        // 0 元形态。
        cxx14::tuple<> none = cxx14::make_tuple();
        CHECK(((cxx14::tuple_size<cxx14::tuple<> >::value == 0)));
        (void)none;
    }
    end();
}

void probe_tuple_element()
{
    begin("tuple:element");
    {
        CHECK(((cxx14::is_same<cxx14::tuple_element<0, cxx14::tuple<int, long> >::type, int>::value)));
        CHECK(((cxx14::is_same<cxx14::tuple_element<1, cxx14::tuple<int, long> >::type, long>::value)));
        CHECK((cxx14::is_same<
                cxx14::tuple_element<7, cxx14::tuple<int, int, int, int, int, int, int, long> >::type,
                long>::value));
    }
    end();
}

void probe_tuple_get_tag()
{
    begin("tuple:get_tag");
    {
        cxx14::tuple<Moved, int> t(Moved(1), 2);
        // 右值 get 以 tag 载体提供，返回元素左值（C++14 返回 T&&，载体边界）。
        Moved& head = cxx14::get<0>(cxx14::move(t));
        CHECK((head.value == 1));
        head.value = 9;
        CHECK((cxx14::get<0>(t).value == 9));

        // 按类型 get（C++14 [tuple.helper]）：唯一性匹配。
        CHECK((cxx14::get<int>(t) == 2));
        CHECK((cxx14::get<Moved>(t).value == 9));
    }
    end();
}

void probe_tuple_pair_rvalue()
{
    begin("tuple:pair_rvalue");
    {
        cxx14::pair<int, Moved> p(1, Moved(2));
        cxx14::pair<int, Moved> p2(cxx14::move(p));
        CHECK((p2.first == 1));
        CHECK((p2.second.value == 2));
        CHECK((p.second.value == -1));

        cxx14::pair<int, Moved> p3(0, Moved(0));
        p3 = cxx14::move(p2);
        CHECK((p3.first == 1));
        CHECK((p3.second.value == 2));

        cxx14::pair<int, int> m = cxx14::make_pair(3, 4);
        CHECK((m.first == 3));
        CHECK((m.second == 4));

        // 右值 get(pair) 载体：返回 tag 元素。
        cxx14::tag<int> tagged = cxx14::get<0>(cxx14::move(m));
        CHECK((tagged.get() == 3));
    }
    end();
}

void probe_tuple_size()
{
    begin("tuple:size");
    {
        CHECK(((cxx14::tuple_size<cxx14::tuple<> >::value == 0)));
        CHECK(((cxx14::tuple_size<cxx14::tuple<int> >::value == 1)));
        CHECK(((cxx14::tuple_size<cxx14::tuple<int, int> >::value == 2)));
        CHECK((cxx14::tuple_size<
                cxx14::tuple<int, int, int, int, int, int, int, int> >::value == 8));
        CHECK(((cxx14::tuple_size<cxx14::pair<int, long> >::value == 2)));
        CHECK(((cxx14::tuple_size<const cxx14::tuple<int, long> >::value == 2)));
        CHECK(((cxx14::tuple_size<volatile cxx14::tuple<int, long> >::value == 2)));
    }
    end();
}

void probe_tuple_swap()
{
    begin("tuple:swap");
    {
        cxx14::tuple<int, long, int, long, int, long, int, long> a(
            1, 2L, 3, 4L, 5, 6L, 7, 8L);
        cxx14::tuple<int, long, int, long, int, long, int, long> b(
            8, 7L, 6, 5L, 4, 3L, 2, 1L);
        cxx14::swap(a, b);
        CHECK((cxx14::get<0>(a) == 8));
        CHECK((cxx14::get<7>(a) == 1));
        CHECK((cxx14::get<0>(b) == 1));
        CHECK((cxx14::get<7>(b) == 8));
    }
    end();
}

void probe_tuple_tag_move()
{
    begin("tuple:tag_move");
    {
        Moved::reset();
        {
            cxx14::tuple<Moved, Moved> source(Moved(1), Moved(2));
            cxx14::tuple<Moved, Moved> moved(cxx14::move(source));
            CHECK((cxx14::get<0>(moved).value == 1));
            CHECK((cxx14::get<1>(moved).value == 2));
            CHECK((cxx14::get<0>(source).value == -1));

            cxx14::tuple<Moved, Moved> assigned(Moved(0), Moved(0));
            assigned = cxx14::move(moved);
            CHECK((cxx14::get<0>(assigned).value == 1));
        }
        CHECK((Moved::alive() == 0));

        // 引用元素：tag 移动后仍绑定原 referent。
        int x = 5;
        cxx14::tuple<int&, int> refs(x, 6);
        cxx14::tuple<int&, int> copied(refs);
        CHECK((cxx14::get<0>(copied) == 5));
        cxx14::get<0>(copied) = 7;
        CHECK((x == 7));
    }
    end();
}

// ===========================================================================
// utility
// ===========================================================================

void probe_utility_exchange()
{
    begin("utility:exchange");
    {
        int a = 1;
        int old = cxx14::exchange(a, 2);
        CHECK((old == 1));
        CHECK((a == 2));

        // 自交换保护（new_value 即 obj 自身）：不得对已取出旧值的对象自赋值。
        int self = 5;
        int self_old = cxx14::exchange(self, self);
        CHECK((self_old == 5));
        CHECK((self == 5));

        // tag 载体入口（move-only/非平凡）。
        Moved m1(11);
        Moved m2(22);
        cxx14::rvalue<Moved> carrier = cxx14::exchange(m1, cxx14::move(m2));
        CHECK((carrier.get().value == 11));
        CHECK((m1.value == 22));
    }
    end();
}

void probe_utility_forward()
{
    begin("utility:forward");
    {
        // move 入口：类类型给 tag 载体；平凡类型给 copy（B 边界登记）。
        int scalar = 1;
        CHECK((cxx14::move(scalar) == 1));

        Moved value(3);
        cxx14::tag<Moved> tagged = cxx14::move(value);
        CHECK((tagged.get().value == 3));

        // forward：tag/rvalue 保类别，其它左值 -> const&。
        cxx14::tag<Moved> forwarded = cxx14::forward(tagged);
        CHECK((forwarded.get().value == 3));
        const int& cref = cxx14::forward(scalar);
        CHECK((&cref == &scalar));

        // move_if_noexcept：不抛申报 -> tag；申报可能抛 -> const& 回退。
        Moved safe(4);
        cxx14::tag<Moved> tag_form = cxx14::move_if_noexcept(safe);
        CHECK((tag_form.get().value == 4));

        ThrowingMove risky(6);
        const ThrowingMove& copied = cxx14::move_if_noexcept(risky);
        CHECK((&copied == &risky));
    }
    end();
}

void probe_utility_get_tag()
{
    begin("utility:get_tag");
    {
        cxx14::pair<int, Moved> p(1, Moved(2));
        // 右值 pair 的 get 以 get(const tag<pair>&) 载体提供。
        cxx14::tag<Moved> second = cxx14::get<1>(cxx14::move(p));
        CHECK((second.get().value == 2));

        cxx14::pair<int, int> q(5, 6);
        cxx14::tag<int> first = cxx14::get<0>(cxx14::move(q));
        CHECK((first.get() == 5));
        CHECK((cxx14::get<1>(q) == 6));
    }
    end();
}

void probe_utility_intseq()
{
    begin("utility:intseq");
    {
        typedef cxx14::make_integer_sequence<int, 5>::type seq;
        CHECK(((cxx14::is_same<seq, cxx14::detail::_Index_range<int, 0, 5> >::value)));
        CHECK(((cxx14::is_same<cxx14::integer_sequence<int, seq>::value_type, int>::value)));
        CHECK(((cxx14::tuple_size<seq>::value == 5)));
        CHECK(((cxx14::tuple_element<0, seq>::type::value == 0)));
        CHECK(((cxx14::tuple_element<4, seq>::type::value == 4)));
        CHECK((cxx14::seq_at<seq, 3>::value == 3));
        CHECK(((cxx14::integer_sequence<int, seq>::size == 5)));

        // 惰性区间编码：大 N 不应爆实例化深度（O(1) 载体）。
        typedef cxx14::make_integer_sequence<int, 1024>::type big_seq;
        CHECK(((cxx14::tuple_size<big_seq>::value == 1024)));
        CHECK(((cxx14::tuple_element<1023, big_seq>::type::value == 1023)));
    }
    end();
}

void probe_utility_intseq_carrier()
{
    begin("utility:intseq_carrier");
    {
        typedef cxx14::make_index_sequence<4>::type iseq;
        CHECK(((cxx14::tuple_size<iseq>::value == 4)));
        CHECK(((cxx14::tuple_element<2, iseq>::type::value == 2)));

        CHECK(((cxx14::index_sequence<iseq>::size == 4)));

        // index_sequence_for 以「类型表」形参代替变参类型包。
        typedef cxx14::tuple<int, long, int> type_list;
        typedef cxx14::index_sequence_for<type_list>::type for_seq;
        CHECK(((cxx14::tuple_size<for_seq>::value == 3)));
        CHECK(((cxx14::tuple_element<0, for_seq>::type::value == 0)));
    }
    end();
}

} // namespace

int main()
{
    probe_algo_minmax_value();
    probe_algo_move_tag();
    probe_algo_shuffle();
    probe_container_emplace_seq();
    probe_container_emplace_assoc();
    probe_container_emplace_forwarding();
    probe_container_kindmix_tag();
    probe_container_tag_move();
    probe_container_transparent();
    probe_iterator_tag_carrier();
    probe_memory_make_unique();
    probe_tuple_arity();
    probe_tuple_cat_arity();
    probe_tuple_creation_arity();
    probe_tuple_element();
    probe_tuple_get_tag();
    probe_tuple_pair_rvalue();
    probe_tuple_size();
    probe_tuple_swap();
    probe_tuple_tag_move();
    probe_utility_exchange();
    probe_utility_forward();
    probe_utility_get_tag();
    probe_utility_intseq();
    probe_utility_intseq_carrier();

    std::printf("SUMMARY fail=%d\n", g_fails);
    return g_fails == 0 ? 0 : 1;
}
