#ifndef DLIB_LOGGER_CONFIg_FILE_
#define DLIB_LOGGER_CONFIg_FILE_ 

#include "logger_kernel_abstract.h"
#include "logger_kernel_1.h"
#include <string>
#include "../config_reader.h"

namespace dlib
{
    class logger_config_file_error : public error 
    {
    public: 
        logger_config_file_error(const std::string& s):error(s){}
    };

    void configure_loggers_from_file (
        const std::string& file_name
    );

    void configure_loggers_from_file (
        const config_reader& cr 
    );

}

#ifdef NO_MAKEFILE
#include "logger_config_file.cpp"
#endif

#endif



