#ifndef CPPSORT_DETAIL_LOW_COMPARISONS_SORT9_H_
#define CPPSORT_DETAIL_LOW_COMPARISONS_SORT9_H_

#include "../rotate_right.h"
#include <cxx14/cxx14.hpp>

namespace cppsort
{
namespace detail
{
    template<>
    struct low_comparisons_sorter_impl<9u>
    {
        template<
            typename RandomAccessIterator,
            typename Compare = cxx14::less<>,
            typename Projection = utility::identity,
            typename = detail::enable_if_t<is_projection_iterator_v<
                Projection, RandomAccessIterator, Compare
            >>
        >
        auto operator()(RandomAccessIterator first, RandomAccessIterator,
                        Compare compare={}, Projection projection={}) const
            -> void
        {

            using utility::iter_move;
            using utility::iter_swap;
            auto&& comp = utility::as_function(compare);
            auto&& proj = utility::as_function(projection);

            iter_swap_if(first, first + 1u, compare, projection);
            iter_swap_if(first + 2u, first + 3u, compare, projection);
            iter_swap_if(first + 4u, first + 5u, compare, projection);
            iter_swap_if(first + 6u, first + 7u, compare, projection);

            if (comp(proj(first[3u]), proj(first[1u]))) {
                iter_swap(first, first + 2u);
                iter_swap(first + 1u, first + 3u);
            }
            if (comp(proj(first[7u]), proj(first[5u]))) {
                iter_swap(first + 4u, first + 6u);
                iter_swap(first + 5u, first + 7u);
            }

            if (comp(proj(first[7u]), proj(first[3u]))) {
                iter_swap(first, first + 4u);
                iter_swap(first + 1u, first + 5u);
                iter_swap(first + 2u, first + 6u);
                iter_swap(first + 3u, first + 7u);
            }

            if (comp(proj(first[5u]), proj(first[1u]))) {
                if (comp(proj(first[5u]), proj(first[0u]))) {
                    {
                        auto tmp = iter_move(first + 5u);
                        first[5u] = iter_move(first + 3u);
                        first[3u] = iter_move(first + 1u);
                        first[1u] = static_cast<typename std::remove_reference<decltype((tmp))>::type&&>(tmp);
                    }
                    {
                        auto tmp = iter_move(first + 4u);
                        first[4u] = iter_move(first + 2u);
                        first[2u] = iter_move(first);
                        first[0u] = static_cast<typename std::remove_reference<decltype((tmp))>::type&&>(tmp);
                    }

                    if (comp(proj(first[4u]), proj(first[2u]))) {
                        if (comp(proj(first[4u]), proj(first[1u]))) {
                            if (comp(proj(first[4u]), proj(first[0u]))) {
                                rotate_right<5u>(first);
                            } else {
                                rotate_right<4u>(first + 1u);
                            }
                        } else {
                            rotate_right<3u>(first + 2u);
                        }
                    } else {
                        if (comp(proj(first[4u]), proj(first[3u]))) {
                            rotate_right<2u>(first + 3u);
                        }
                    }

                    {
                        auto tmp = iter_move(first + 6u);
                        first[6u] = iter_move(first + 7u);
                        first[7u] = iter_move(first + 8u);
                        first[8u] = static_cast<typename std::remove_reference<decltype((tmp))>::type&&>(tmp);
                    }

                    if (comp(proj(first[7u]), proj(first[3u]))) {
                        if (comp(proj(first[7u]), proj(first[1u]))) {
                            if (comp(proj(first[7u]), proj(first[0u]))) {
                                rotate_right<8u>(first);
                            } else {
                                rotate_right<7u>(first + 1u);
                            }
                        } else {
                            if (comp(proj(first[7u]), proj(first[2u]))) {
                                rotate_right<6u>(first + 2u);
                            } else {
                                rotate_right<5u>(first + 3u);
                            }
                        }
                    } else {
                        if (comp(proj(first[7u]), proj(first[5u]))) {
                            if (comp(proj(first[7u]), proj(first[4u]))) {
                                rotate_right<4u>(first + 4u);
                            } else {
                                rotate_right<3u>(first + 5u);
                            }
                        } else {
                            if (comp(proj(first[7u]), proj(first[6u]))) {
                                rotate_right<2u>(first + 6u);
                            } else {
                                {
                                    auto tmp = iter_move(first + 8u);
                                    first[8u] = iter_move(first + 7u);
                                    first[7u] = iter_move(first + 6u);
                                    first[6u] = static_cast<typename std::remove_reference<decltype((tmp))>::type&&>(tmp);
                                }

                                if (comp(proj(first[6u]), proj(first[3u]))) {
                                    if (comp(proj(first[6u]), proj(first[1u]))) {
                                        if (comp(proj(first[6u]), proj(first[0u]))) {
                                            rotate_right<7u>(first);
                                        } else {
                                            rotate_right<6u>(first + 1u);
                                        }
                                    } else {
                                        if (comp(proj(first[6u]), proj(first[2u]))) {
                                            rotate_right<5u>(first + 2u);
                                        } else {
                                            rotate_right<4u>(first + 3u);
                                        }
                                    }
                                } else {
                                    if (comp(proj(first[6u]), proj(first[5u]))) {
                                        if (comp(proj(first[6u]), proj(first[4u]))) {
                                            rotate_right<3u>(first + 4u);
                                        } else {
                                            rotate_right<2u>(first + 5u);
                                        }
                                    }
                                }

                                return;
                            }
                        }
                    }

                    iter_swap(first + 7u, first + 8u);

                    if (comp(proj(first[7u]), proj(first[3u]))) {
                        if (comp(proj(first[7u]), proj(first[1u]))) {
                            if (comp(proj(first[7u]), proj(first[0u]))) {
                                rotate_right<8u>(first);
                            } else {
                                rotate_right<7u>(first + 1u);
                            }
                        } else {
                            if (comp(proj(first[7u]), proj(first[2u]))) {
                                rotate_right<6u>(first + 2u);
                            } else {
                                rotate_right<5u>(first + 3u);
                            }
                        }
                    } else {
                        if (comp(proj(first[7u]), proj(first[5u]))) {
                            if (comp(proj(first[7u]), proj(first[4u]))) {
                                rotate_right<4u>(first + 4u);
                            } else {
                                rotate_right<3u>(first + 5u);
                            }
                        } else {
                            if (comp(proj(first[7u]), proj(first[6u]))) {
                                rotate_right<2u>(first + 6u);
                            }
                        }
                    }
                } else {
                    auto tmp = iter_move(first + 5u);
                    first[5u] = iter_move(first + 3u);
                    first[3u] = iter_move(first + 1u);
                    first[1u] = iter_move(first + 4u);
                    first[4u] = iter_move(first + 2u);
                    first[2u] = static_cast<typename std::remove_reference<decltype((tmp))>::type&&>(tmp);

                    iter_swap_if(first, first + 1u, compare, projection);

                    if (comp(proj(first[4u]), proj(first[2u])) ){
                        if (comp(proj(first[4u]), proj(first[1u]))) {
                            if (comp(proj(first[4u]), proj(first[0u]))) {
                                rotate_right<5u>(first);
                            } else {
                                rotate_right<4u>(first + 1u);
                            }
                        } else {
                            rotate_right<3u>(first + 2u);
                        }
                    } else {
                        if (comp(proj(first[4u]), proj(first[3u]))) {
                            rotate_right<2u>(first + 3u);
                        }
                    }

                    {
                        auto tmp = iter_move(first + 6u);
                        first[6u] = iter_move(first + 7u);
                        first[7u] = iter_move(first + 8u);
                        first[8u] = static_cast<typename std::remove_reference<decltype((tmp))>::type&&>(tmp);
                    }

                    if (comp(proj(first[7u]), proj(first[3u]))) {
                        if (comp(proj(first[7u]), proj(first[1u]))) {
                            if (comp(proj(first[7u]), proj(first[0u]))) {
                                rotate_right<8u>(first);
                            } else {
                                rotate_right<7u>(first + 1u);
                            }
                        } else {
                            if (comp(proj(first[7u]), proj(first[2u]))) {
                                rotate_right<6u>(first + 2u);
                            } else {
                                rotate_right<5u>(first + 3u);
                            }
                        }
                    } else {
                        if (comp(proj(first[7u]), proj(first[5u]))) {
                            if (comp(proj(first[7u]), proj(first[4u]))) {
                                rotate_right<4u>(first + 4u);
                            } else {
                                rotate_right<3u>(first + 5u);
                            }
                        } else {
                            if (comp(proj(first[7u]), proj(first[6u]))) {
                                rotate_right<2u>(first + 6u);
                            } else {
                                {
                                    auto tmp = iter_move(first + 8u);
                                    first[8u] = iter_move(first + 7u);
                                    first[7u] = iter_move(first + 6u);
                                    first[6u] = static_cast<typename std::remove_reference<decltype((tmp))>::type&&>(tmp);
                                }

                                if (comp(proj(first[6u]), proj(first[3u]))) {
                                    if (comp(proj(first[6u]), proj(first[1u]))) {
                                        if (comp(proj(first[6u]), proj(first[0u]))) {
                                            rotate_right<7u>(first);
                                        } else {
                                            rotate_right<6u>(first + 1u);
                                        }
                                    } else {
                                        if (comp(proj(first[6u]), proj(first[2u]))) {
                                            rotate_right<5u>(first + 2u);
                                        } else {
                                            rotate_right<4u>(first + 3u);
                                        }
                                    }
                                } else {
                                    if (comp(proj(first[6u]), proj(first[5u]))) {
                                        if (comp(proj(first[6u]), proj(first[4u]))) {
                                            rotate_right<3u>(first + 4u);
                                        } else {
                                            rotate_right<2u>(first + 5u);
                                        }
                                    }
                                }

                                return;
                            }
                        }
                    }

                    iter_swap(first + 7u, first + 8u);

                    if (comp(proj(first[7u]), proj(first[3u]))) {
                        if (comp(proj(first[7u]), proj(first[1u]))) {
                            if (comp(proj(first[7u]), proj(first[0u]))) {
                                rotate_right<8u>(first);
                            } else {
                                rotate_right<7u>(first + 1u);
                            }
                        } else {
                            if (comp(proj(first[7u]), proj(first[2u]))) {
                                rotate_right<6u>(first + 2u);
                            } else {
                                rotate_right<5u>(first + 3u);
                            }
                        }
                    } else {
                        if (comp(proj(first[7u]), proj(first[5u]))) {
                            if (comp(proj(first[7u]), proj(first[4u]))) {
                                rotate_right<4u>(first + 4u);
                            } else {
                                rotate_right<3u>(first + 5u);
                            }
                        } else {
                            if (comp(proj(first[7u]), proj(first[6u]))) {
                                rotate_right<2u>(first + 6u);
                            }
                        }
                    }
                }
            } else {
                if (comp(proj(first[5u]), proj(first[3u]))) {
                    iter_swap(first + 2u, first + 4u);
                    iter_swap(first + 3u, first + 5u);

                }

                bool c_is_small = true;
                if (comp(proj(first[4u]), proj(first[1u]))) {
                    if (comp(proj(first[4u]), proj(first[0u]))) {
                        rotate_right<5u>(first);
                    } else {
                        rotate_right<4u>(first + 1u);
                    }
                } else {
                    if (comp(proj(first[4u]), proj(first[3u]))) {
                        rotate_right<3u>(first + 2u);
                    } else {
                        c_is_small = false;

                        if (comp(proj(first[2u]), proj(first[1u]))) {
                            if (comp(proj(first[2u]), proj(first[0u]))) {
                                rotate_right<3u>(first);
                            } else {
                                rotate_right<2u>(first + 1u);
                            }
                        }
                    }
                }

                if (c_is_small) {

                    if (comp(proj(first[3u]), proj(first[1u]))) {
                        if (comp(proj(first[3u]), proj(first[0u]))) {
                            rotate_right<4u>(first);
                        } else {
                            rotate_right<3u>(first + 1u);
                        }
                    } else {
                        if (comp(proj(first[3u]), proj(first[2u]))) {
                            rotate_right<2u>(first + 2u);
                        }
                    }
                }

                {
                    auto tmp = iter_move(first + 6u);
                    first[6u] = iter_move(first + 7u);
                    first[7u] = iter_move(first + 8u);
                    first[8u] = static_cast<typename std::remove_reference<decltype((tmp))>::type&&>(tmp);
                }

                if (comp(proj(first[7u]), proj(first[3u]))) {
                    if (comp(proj(first[7u]), proj(first[1u]))) {
                        if (comp(proj(first[7u]), proj(first[0u]))) {
                            rotate_right<8u>(first);
                        } else {
                            rotate_right<7u>(first + 1u);
                        }
                    } else {
                        if (comp(proj(first[7u]), proj(first[2u]))) {
                            rotate_right<6u>(first + 2u);
                        } else {
                            rotate_right<5u>(first + 3u);
                        }
                    }
                } else {
                    if (comp(proj(first[7u]), proj(first[5u]))) {
                        if (comp(proj(first[7u]), proj(first[4u]))) {
                            rotate_right<4u>(first + 4u);
                        } else {
                            rotate_right<3u>(first + 5u);
                        }
                    } else {
                        if (comp(proj(first[7u]), proj(first[6u]))) {
                            rotate_right<2u>(first + 6u);
                        } else {
                            {
                                auto tmp = iter_move(first + 8u);
                                first[8u] = iter_move(first + 7u);
                                first[7u] = iter_move(first + 6u);
                                first[6u] = static_cast<typename std::remove_reference<decltype((tmp))>::type&&>(tmp);
                            }

                            if (comp(proj(first[6u]), proj(first[3u]))) {
                                if (comp(proj(first[6u]), proj(first[1u]))) {
                                    if (comp(proj(first[6u]), proj(first[0u]))) {
                                        rotate_right<7u>(first);
                                    } else {
                                        rotate_right<6u>(first + 1u);
                                    }
                                } else {
                                    if (comp(proj(first[6u]), proj(first[2u]))) {
                                        rotate_right<5u>(first + 2u);
                                    } else {
                                        rotate_right<4u>(first + 3u);
                                    }
                                }
                            } else {
                                if (comp(proj(first[6u]), proj(first[5u]))) {
                                    if (comp(proj(first[6u]), proj(first[4u]))) {
                                        rotate_right<3u>(first + 4u);
                                    } else {
                                        rotate_right<2u>(first + 5u);
                                    }
                                }
                            }

                            return;
                        }
                    }
                }

                iter_swap(first + 7u, first + 8u);

                if (comp(proj(first[7u]), proj(first[3u]))) {
                    if (comp(proj(first[7u]), proj(first[1u]))) {
                        if (comp(proj(first[7u]), proj(first[0u]))) {
                            rotate_right<8u>(first);
                        } else {
                            rotate_right<7u>(first + 1u);
                        }
                    } else {
                        if (comp(proj(first[7u]), proj(first[2u]))) {
                            rotate_right<6u>(first + 2u);
                        } else {
                            rotate_right<5u>(first + 3u);
                        }
                    }
                } else {
                    if (comp(proj(first[7u]), proj(first[5u]))) {
                        if (comp(proj(first[7u]), proj(first[4u]))) {
                            rotate_right<4u>(first + 4u);
                        } else {
                            rotate_right<3u>(first + 5u);
                        }
                    } else {
                        if (comp(proj(first[7u]), proj(first[6u]))) {
                            rotate_right<2u>(first + 6u);
                        }
                    }
                }
            }
        }
    };
}}

#endif
