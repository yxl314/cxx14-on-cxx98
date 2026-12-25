#ifndef CPPSORT_DETAIL_SMOOTHSORT_H_
#define CPPSORT_DETAIL_SMOOTHSORT_H_

#include <bitset>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <cpp-sort/utility/as_function.h>
#include <cpp-sort/utility/iter_move.h>
#include "config.h"
#include <cxx14/cxx14.hpp>

namespace cppsort
{
namespace detail
{
    namespace smoothsort_detail {
      CPPSORT_INLINE_VARIABLE constexpr std::size_t kNumLeonardoNumbers = 92;

      CPPSORT_INLINE_VARIABLE constexpr std::uint_fast64_t kLeonardoNumbers[kNumLeonardoNumbers] = {
        1u, 1u, 3u, 5u, 9u, 15u, 25u, 41u, 67u, 109u, 177u, 287u, 465u, 753u,
        1219u, 1973u, 3193u, 5167u, 8361u, 13529u, 21891u, 35421u, 57313u,
        92735u, 150049u, 242785u, 392835u, 635621u, 1028457u, 1664079u,
        2692537u, 4356617u, 7049155u, 11405773u, 18454929u, 29860703u,
        48315633u, 78176337u, 126491971u, 204668309u, 331160281u, 535828591u,
        866988873u, 1402817465u, 2269806339u, 3672623805u, 5942430145u,
        9615053951u, 15557484097u, 25172538049u, 40730022147u, 65902560197u,
        106632582345u, 172535142543u, 279167724889u, 451702867433u,
        730870592323u, 1182573459757u, 1913444052081u, 3096017511839u,
        5009461563921u, 8105479075761u, 13114940639683u, 21220419715445u,
        34335360355129u, 55555780070575u, 89891140425705u, 145446920496281u,
        235338060921987u, 380784981418269u, 616123042340257u, 996908023758527u,
        1613031066098785u, 2609939089857313u, 4222970155956099u, 6832909245813413u,
        11055879401769513u, 17888788647582927u, 28944668049352441u,
        46833456696935369u, 75778124746287811u, 122611581443223181u,
        198389706189510993u, 321001287632734175u, 519390993822245169u,
        840392281454979345u, 1359783275277224515u, 2200175556732203861u,
        3559958832009428377u, 5760134388741632239u, 9320093220751060617u,
        15080227609492692857u
      };

      struct HeapShape {
        std::bitset<kNumLeonardoNumbers> trees;

        std::size_t smallestTreeSize;
      };

      template<typename RandomIterator>
      auto SecondChild(RandomIterator root)
          -> RandomIterator
      {
        return root - 1;
      }

      template<typename RandomIterator>
      auto FirstChild(RandomIterator root, std::size_t size)
          -> RandomIterator
      {
        return SecondChild(root) - kLeonardoNumbers[size - 2];
      }

      template<typename RandomIterator, typename Compare, typename Projection>
      auto LargerChild(RandomIterator root, std::size_t size,
                       Compare compare, Projection projection)
          -> RandomIterator
      {
        auto&& comp = utility::as_function(compare);
        auto&& proj = utility::as_function(projection);

        RandomIterator first  = FirstChild(root, size);
        RandomIterator second = SecondChild(root);

        return comp(proj(*first), proj(*second)) ? second : first;
      }

      template<typename RandomIterator, typename Compare, typename Projection>
      auto RebalanceSingleHeap(RandomIterator root, std::size_t size,
                               Compare compare, Projection projection)
          -> void
      {
        auto&& comp = utility::as_function(compare);
        auto&& proj = utility::as_function(projection);

        while (size > 1) {
          RandomIterator first  = FirstChild(root, size);
          RandomIterator second = SecondChild(root);

          RandomIterator largerChild;
          std::size_t childSize;
          if (comp(proj(*first), proj(*second))) {
            largerChild = second;
            childSize = size - 2;
          } else {
            largerChild = first;
            childSize = size - 1;
          }

          if (not comp(proj(*root), proj(*largerChild)))
            return;

          using utility::iter_swap;
          iter_swap(root, largerChild);
          root = largerChild;
          size = childSize;
        }
      }

      template<typename RandomIterator, typename Compare, typename Projection>
      auto LeonardoHeapRectify(RandomIterator begin, RandomIterator end,
                               HeapShape shape, Compare compare,
                               Projection projection)
          -> void
      {
        auto&& comp = utility::as_function(compare);
        auto&& proj = utility::as_function(projection);

        RandomIterator itr = end - 1;

        std::size_t lastHeapSize;

        while (true) {
          lastHeapSize = shape.smallestTreeSize;

          if (std::size_t(itr - begin) == kLeonardoNumbers[lastHeapSize] - 1)
            break;

          RandomIterator toCompare = itr;

          if (shape.smallestTreeSize > 1) {
            RandomIterator largeChild = LargerChild(itr, shape.smallestTreeSize,
                                                    compare, projection);

            if (comp(proj(*toCompare), proj(*largeChild)))
              toCompare = largeChild;
          }

          RandomIterator priorHeap = itr - kLeonardoNumbers[lastHeapSize];

          if (not comp(proj(*toCompare), proj(*priorHeap)))
            break;

          using utility::iter_swap;
          iter_swap(itr, priorHeap);
          itr = priorHeap;

          do {
            shape.trees >>= 1;
            ++shape.smallestTreeSize;
          } while (!shape.trees[0]);
        }

        RebalanceSingleHeap(itr, lastHeapSize, static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection));
      }

      template<typename RandomIterator, typename Compare, typename Projection>
      auto LeonardoHeapAdd(RandomIterator begin, RandomIterator end,
                           RandomIterator heapEnd, HeapShape& shape,
                           Compare compare, Projection projection)
          -> void
      {

        if (!shape.trees[0]) {
          shape.trees[0] = true;
          shape.smallestTreeSize = 1;
        }
        else if (shape.trees[1] && shape.trees[0]) {
          shape.trees >>= 2;

          shape.trees[0] = true;

          shape.smallestTreeSize += 2;
        }
        else if (shape.smallestTreeSize == 1) {
          shape.trees <<= 1;
          shape.smallestTreeSize = 0;

          shape.trees[0] = true;
        }
        else {
          shape.trees <<= shape.smallestTreeSize - 1;
          shape.trees[0] = true;

          shape.smallestTreeSize = 1;
        }

        bool isLast = false;
        switch (shape.smallestTreeSize) {
        case 0:
          if (end + 1 == heapEnd)
            isLast = true;
          break;

        case 1:
          if (end + 1 == heapEnd || (end + 2 == heapEnd && !shape.trees[1]))
            isLast = true;
          break;

        default:
          if (std::size_t(heapEnd - (end + 1)) < kLeonardoNumbers[shape.smallestTreeSize - 1] + 1)
            isLast = true;
          break;
        }

        if (!isLast)
          RebalanceSingleHeap(end, shape.smallestTreeSize,
                              static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection));
        else
          LeonardoHeapRectify(begin, end + 1, shape,
                              static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection));
      }

      template<typename RandomIterator, typename Compare, typename Projection>
      auto LeonardoHeapRemove(RandomIterator begin, RandomIterator end,
                              HeapShape& shape, Compare compare, Projection projection)
          -> void
      {

        if (shape.smallestTreeSize <= 1) {
          do {
            shape.trees >>= 1;
            ++shape.smallestTreeSize;
          } while (shape.trees.any() && !shape.trees[0]);
          return;
        }

        const std::size_t heapOrder = shape.smallestTreeSize;
        shape.trees[0] = false;
        shape.trees <<= 2;
        shape.trees[1] = shape.trees[0] = true;
        shape.smallestTreeSize -= 2;

        RandomIterator leftHeap  = FirstChild(end - 1, heapOrder);
        RandomIterator rightHeap = SecondChild(end - 1);

        HeapShape allButLast = shape;
        ++allButLast.smallestTreeSize;
        allButLast.trees >>= 1;

        LeonardoHeapRectify(begin, leftHeap + 1,  allButLast, compare, projection);
        LeonardoHeapRectify(begin, rightHeap + 1, shape, compare, projection);
      }
    }

    template<typename RandomIterator, typename Compare, typename Projection>
    auto smoothsort(RandomIterator begin, RandomIterator end,
                    Compare compare, Projection projection)
        -> void
    {
      if ((end - begin) < 2) return;

      smoothsort_detail::HeapShape shape;
      shape.smallestTreeSize = 0;

      for (RandomIterator itr = begin; itr != end; ++itr)
        smoothsort_detail::LeonardoHeapAdd(begin, itr, end, shape, compare, projection);

      for (RandomIterator itr = end; itr != begin; --itr)
        smoothsort_detail::LeonardoHeapRemove(begin, itr, shape, compare, projection);
    }
}}

#endif
