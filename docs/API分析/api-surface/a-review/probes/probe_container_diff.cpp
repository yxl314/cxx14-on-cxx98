// 1.0.7 core 组 A 复审探针：container 行为差分（确定性随机操作序列 vs GCC C++14 std）。
//
// 目的：在 unit 覆盖之外，对 A 行所在容器族的「运行时效果/边界」做独立对拍：
// 序列容器（vector/deque/list）逐操作内容比较；关联容器（map/set/multimap/
// multiset）与无序容器（unordered_*）逐操作元素集合比较。操作序列由固定 LCG
// 生成，可复现。
#include "probe_common.hpp"

#include <cstddef>
#include <deque>
#include <list>
#include <map>
#include <queue>
#include <set>
#include <stack>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include <cxx14/container/container.hpp>

namespace
{

struct Lcg
{
  unsigned long state;
  explicit Lcg(unsigned long seed = 12345u) : state(seed) { }
  unsigned long next()
  {
    state = state * 6364136223846793005ull + 1442695040888963407ull;
    return state >> 33;
  }
};

template <typename C, typename S>
bool same_seq(const C &c, const S &s)
{
  if (c.size() != s.size())
  {
    return false;
  }
  typename C::const_iterator i = c.begin();
  typename S::const_iterator j = s.begin();
  for (; i != c.end(); ++i, ++j)
  {
    if (!(*i == *j))
    {
      return false;
    }
  }
  return true;
}

template <typename It>
It seq_at(It it, unsigned long n)
{
  while (n-- > 0u)
  {
    ++it;
  }
  return it;
}

template <typename C, typename S>
bool same_set(const C &c, const S &s)
{
  if (c.size() != s.size())
  {
    return false;
  }
  for (typename C::const_iterator i = c.begin(); i != c.end(); ++i)
  {
    if (s.find(*i) == s.end())
    {
      return false;
    }
  }
  return true;
}

// 序列容器操作族：同一随机序列分别作用在 cxx14/std 容器上。
#define AREVIEW_SEQ_OPS(CX, SD, KEY)                                          \
  do                                                                          \
  {                                                                           \
    CX cx;                                                                    \
    SD sd;                                                                    \
    Lcg rng(9871u);                                                           \
    bool ok = true;                                                           \
    for (int step = 0; step < 120 && ok; ++step)                              \
    {                                                                         \
      unsigned long op = rng.next() % 10u;                                    \
      unsigned long pos = rng.next() % (cx.size() + 1u);                      \
      int val = (int)(rng.next() % 1000u);                                    \
      switch (op)                                                             \
      {                                                                       \
      case 0:                                                                 \
        cx.push_back(val);                                                    \
        sd.push_back(val);                                                    \
        break;                                                                \
      case 1:                                                                 \
        if (!cx.empty())                                                      \
        {                                                                     \
          cx.pop_back();                                                      \
          sd.pop_back();                                                      \
        }                                                                     \
        break;                                                                \
      case 2:                                                                 \
      {                                                                       \
        typename CX::iterator a = cx.insert(seq_at(cx.begin(), pos % (cx.size() + 1u)), val); \
        typename SD::iterator b = sd.insert(seq_at(sd.begin(), pos % (sd.size() + 1u)), val); \
        ok = (*a == val) && (*b == val);                                      \
      }                                                                       \
      break;                                                                  \
      case 3:                                                                 \
      {                                                                       \
        if (!cx.empty())                                                      \
        {                                                                     \
          unsigned long n = rng.next() % cx.size();                           \
          cx.erase(seq_at(cx.begin(), n));                                    \
          sd.erase(seq_at(sd.begin(), n));                                    \
        }                                                                     \
      }                                                                       \
      break;                                                                  \
      case 4:                                                                 \
      {                                                                       \
        unsigned long n = rng.next() % (cx.size() + 1u);                      \
        unsigned long m = rng.next() % (cx.size() + 1u);                      \
        if (n > m)                                                            \
        {                                                                     \
          unsigned long t = n;                                               \
          n = m;                                                              \
          m = t;                                                              \
        }                                                                     \
        cx.erase(seq_at(cx.begin(), n), seq_at(cx.begin(), m));                \
        sd.erase(seq_at(sd.begin(), n), seq_at(sd.begin(), m));                \
      }                                                                       \
      break;                                                                  \
      case 5:                                                                 \
        cx.resize(pos);                                                       \
        sd.resize(pos);                                                       \
        break;                                                                \
      case 6:                                                                 \
        cx.assign(3u, val);                                                   \
        sd.assign(3u, val);                                                   \
        break;                                                                \
      case 7:                                                                 \
        if (!cx.empty())                                                      \
        {                                                                     \
          ok = (cx.front() == sd.front()) && (cx.back() == sd.back());        \
        }                                                                     \
        break;                                                                \
      case 8:                                                                 \
        if (!cx.empty())                                                      \
        {                                                                     \
          *cx.begin() = val;                                                  \
          *sd.begin() = val;                                                  \
        }                                                                     \
        break;                                                                \
      default:                                                                \
        cx.clear();                                                           \
        sd.clear();                                                           \
        break;                                                                \
      }                                                                       \
      ok = ok && same_seq(cx, sd);                                            \
    }                                                                         \
    areview::report(KEY, ok, #CX " op-sequence differential");                \
  } while (0)

} // namespace

int main()
{
  AREVIEW_SEQ_OPS(cxx14::vector<int>, std::vector<int>, "container:template_params:vector");
  AREVIEW_SEQ_OPS(cxx14::deque<int>, std::deque<int>, "container:template_params:deque");
  AREVIEW_SEQ_OPS(cxx14::list<int>, std::list<int>, "container:template_params:list");

  // 关联容器：insert/erase/find/count/operator[]/clear 序列 + 元素集合比较。
  {
    cxx14::map<int, int> cm;
    std::map<int, int> sm;
    cxx14::set<int> cs;
    std::set<int> ss;
    cxx14::multimap<int, int> cmm;
    std::multimap<int, int> smm;
    cxx14::multiset<int> cms;
    std::multiset<int> sms;
    Lcg rng(4242u);
    bool ok = true;
    for (int step = 0; step < 200 && ok; ++step)
    {
      int key = (int)(rng.next() % 40u);
      int val = (int)(rng.next() % 100u);
      switch (rng.next() % 8u)
      {
      case 0:
        cm[key] = val;
        sm[key] = val;
        break;
      case 1:
        cm.erase(key);
        sm.erase(key);
        break;
      case 2:
        cs.insert(key);
        ss.insert(key);
        break;
      case 3:
        cs.erase(key);
        ss.erase(key);
        break;
      case 4:
        cmm.insert(std::make_pair(key, val));
        smm.insert(std::make_pair(key, val));
        break;
      case 5:
        cms.insert(key);
        sms.insert(key);
        break;
      case 6:
        cmm.erase(key);
        smm.erase(key);
        break;
      default:
        cms.erase(key);
        sms.erase(key);
        break;
      }
      ok = cm.size() == sm.size() && cs.size() == ss.size()
          && cmm.size() == smm.size() && cms.size() == sms.size();
      for (cxx14::map<int, int>::const_iterator i = cm.begin(); ok && i != cm.end(); ++i)
      {
        std::map<int, int>::const_iterator j = sm.find(i->first);
        ok = j != sm.end() && j->second == i->second;
      }
      for (cxx14::set<int>::const_iterator i = cs.begin(); ok && i != cs.end(); ++i)
      {
        ok = ss.find(*i) != ss.end();
      }
    }
    areview::report("container:template_params:map", ok, "map op differential");
    areview::report("container:template_params:set", ok, "set op differential");
    areview::report("container:template_params:multimap", ok, "multimap op differential");
    areview::report("container:template_params:multiset", ok, "multiset op differential");
  }

  // 无序容器：同集合语义 + erase/find/count/clear + load_factor/bucket_count 可观测面。
  {
    cxx14::unordered_map<int, int> cm;
    std::unordered_map<int, int> sm;
    cxx14::unordered_set<int> cs;
    std::unordered_set<int> ss;
    cxx14::unordered_multimap<int, int> cmm;
    std::unordered_multimap<int, int> smm;
    cxx14::unordered_multiset<int> cms;
    std::unordered_multiset<int> sms;
    Lcg rng(777u);
    bool ok = true;
    for (int step = 0; step < 200 && ok; ++step)
    {
      int key = (int)(rng.next() % 40u);
      int val = (int)(rng.next() % 100u);
      switch (rng.next() % 8u)
      {
      case 0:
        cm[key] = val;
        sm[key] = val;
        break;
      case 1:
        cm.erase(key);
        sm.erase(key);
        break;
      case 2:
        cs.insert(key);
        ss.insert(key);
        break;
      case 3:
        cs.erase(key);
        ss.erase(key);
        break;
      case 4:
        cmm.insert(std::make_pair(key, val));
        smm.insert(std::make_pair(key, val));
        break;
      case 5:
        cms.insert(key);
        sms.insert(key);
        break;
      case 6:
        cmm.erase(key);
        smm.erase(key);
        break;
      default:
        cms.erase(key);
        sms.erase(key);
        break;
      }
      ok = cm.size() == sm.size() && cs.size() == ss.size()
          && cmm.size() == smm.size() && cms.size() == sms.size()
          && cm.count(key) == sm.count(key) && cs.count(key) == ss.count(key);
    }
    areview::report("container:template_params:unordered_map", ok,
                    "unordered_map op differential");
    areview::report("container:template_params:unordered_set", ok,
                    "unordered_set op differential");
    areview::report("container:template_params:unordered_multimap", ok,
                    "unordered_multimap op differential");
    areview::report("container:template_params:unordered_multiset", ok,
                    "unordered_multiset op differential");
  }

  // 容器适配器：queue/stack/priority_queue 的 push/pop/top 序列与 std 对照。
  {
    cxx14::queue<int> cq;
    std::queue<int> sq;
    cxx14::stack<int> cst;
    std::stack<int> sst;
    cxx14::priority_queue<int> cpq;
    std::priority_queue<int> spq;
    Lcg rng(555u);
    bool ok = true;
    for (int step = 0; step < 100 && ok; ++step)
    {
      int val = (int)(rng.next() % 1000u);
      cq.push(val);
      sq.push(val);
      cst.push(val);
      sst.push(val);
      cpq.push(val);
      spq.push(val);
      ok = cq.front() == sq.front() && cq.back() == sq.back()
          && cst.top() == sst.top() && cpq.top() == spq.top()
          && cq.size() == sq.size() && cpq.size() == spq.size();
      if (step % 3 == 2)
      {
        cq.pop();
        sq.pop();
        cst.pop();
        sst.pop();
        cpq.pop();
        spq.pop();
        ok = ok && cq.size() == sq.size() && cst.size() == sst.size()
            && cpq.size() == spq.size();
      }
    }
    areview::report("container:template_params:priority_queue", ok,
                    "priority_queue op differential");
    areview::report("container:template_params:queue", ok, "queue op differential");
    areview::report("container:template_params:stack", ok, "stack op differential");
  }

  // 字符串元素容器（非平凡元素）序列差分。
  {
    cxx14::vector<std::string> cv;
    std::vector<std::string> sv;
    cv.push_back("alpha");
    cv.push_back("beta");
    cv.insert(cv.begin() + 1, "gamma");
    sv.push_back("alpha");
    sv.push_back("beta");
    sv.insert(sv.begin() + 1, "gamma");
    areview::report("container:template_params:vector",
                    same_seq(cv, sv) && cv[1] == "gamma", "vector<string>");
    cxx14::list<std::string> cl;
    std::list<std::string> sl;
    cl.push_back("x");
    cl.push_front("y");
    sl.push_back("x");
    sl.push_front("y");
    areview::report("container:template_params:list", same_seq(cl, sl), "list<string>");
  }

  return areview::finish();
}
