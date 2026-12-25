#ifndef DLIB_TEST_FOR_ODR_VIOLATIONS_H_
#define DLIB_TEST_FOR_ODR_VIOLATIONS_H_

#include "assert.h"
#include "config.h"

extern "C"
{
#ifdef ENABLE_ASSERTS
    const extern int USER_ERROR__inconsistent_build_configuration__see_dlib_faq_1;
    const int DLIB_NO_WARN_UNUSED dlib_check_assert_helper_variable = USER_ERROR__inconsistent_build_configuration__see_dlib_faq_1;
#endif



#if defined(DLIB_NOT_CONFIGURED) && !defined(DLIB__CMAKE_GENERATED_A_CONFIG_H_FILE)
    const extern int USER_ERROR__inconsistent_build_configuration__see_dlib_faq_2;
    const int DLIB_NO_WARN_UNUSED dlib_check_not_configured_helper_variable = USER_ERROR__inconsistent_build_configuration__see_dlib_faq_2;
#endif



#ifdef DLIB_CHECK_FOR_VERSION_MISMATCH
    const extern int DLIB_CHECK_FOR_VERSION_MISMATCH;
    const int DLIB_NO_WARN_UNUSED dlib_check_for_version_mismatch = DLIB_CHECK_FOR_VERSION_MISMATCH;
#endif

}

#endif

