#
#
#
#
# if !defined(BOOST_PP_INDIRECT_SELF)
#    error BOOST_PP_ERROR:  no indirect file to include
# endif
#
# define BOOST_PP_IS_SELFISH 1
#
# include BOOST_PP_INDIRECT_SELF
#
# undef BOOST_PP_IS_SELFISH
# undef BOOST_PP_INDIRECT_SELF
