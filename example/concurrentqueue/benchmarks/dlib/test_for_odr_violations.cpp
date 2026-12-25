#ifndef DLIB_TEST_FOR_ODR_VIOLATIONS_CPp_
#define DLIB_TEST_FOR_ODR_VIOLATIONS_CPp_

#include "test_for_odr_violations.h"

extern "C"
{
#ifdef ENABLE_ASSERTS
    const int USER_ERROR__inconsistent_build_configuration__see_dlib_faq_1 = 0;
#else
    const int USER_ERROR__inconsistent_build_configuration__see_dlib_faq_1_ = 0;
#endif


#if defined(DLIB_NOT_CONFIGURED) && !defined(DLIB__CMAKE_GENERATED_A_CONFIG_H_FILE)
    const int USER_ERROR__inconsistent_build_configuration__see_dlib_faq_2 = 0;
#endif





#ifdef DLIB_CHECK_FOR_VERSION_MISMATCH
    const int DLIB_CHECK_FOR_VERSION_MISMATCH = 0;
#endif

}


#endif

