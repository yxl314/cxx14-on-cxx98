#undef DLIB_LOGGER_KERNEl_ABSTRACT_
#ifdef DLIB_LOGGER_KERNEl_ABSTRACT_

#include "../threads.h"
#include <limits>
#include <string>
#include <iostream>
#include "../uintn.h"

namespace dlib
{

    class log_level
    {
    public:
        log_level(
            int priority_, 
            const char* name_
        );  

        bool operator< (const log_level& rhs) const { return priority <  rhs.priority; }
        bool operator<=(const log_level& rhs) const { return priority <= rhs.priority; }
        bool operator> (const log_level& rhs) const { return priority >  rhs.priority; }
        bool operator>=(const log_level& rhs) const { return priority >= rhs.priority; }

        int priority;
        char name[20];
    };

    inline std::ostream& operator<< (std::ostream& out, const log_level& item);

    const log_level LALL  (std::numeric_limits<int>::min(),"ALL");
    const log_level LNONE (std::numeric_limits<int>::max(),"NONE");
    const log_level LTRACE(-100,"TRACE");
    const log_level LDEBUG(0   ,"DEBUG");
    const log_level LINFO (100 ,"INFO ");
    const log_level LWARN (200 ,"WARN ");
    const log_level LERROR(300 ,"ERROR");
    const log_level LFATAL(400 ,"FATAL");

    void set_all_logging_output_streams (
        std::ostream& out
    );

    typedef void (*print_header_type)(
        std::ostream& out, 
        const std::string& logger_name, 
        const log_level& l,
        const uint64 thread_id
    );

    void set_all_logging_headers (
        const print_header_type& new_header
    );

    template <
        typename T
        >
    void set_all_logging_output_hooks (
        T& object,
        void (T::*hook)(const std::string& logger_name, 
                        const log_level& l,
                        const uint64 thread_id,
                        const char* message_to_log)
    );

    template <
        typename T
        >
    void set_all_logging_output_hooks (
        T& object
    );

    void set_all_logging_levels (
        const log_level& new_level
    );

    void print_default_logger_header (
        std::ostream& out,
        const std::string& logger_name,
        const log_level& l,
        const uint64 thread_id
    );

    class logger 
    {

        class logger_stream
        {
        public:

            bool is_enabled (
            ) const;

            template <typename T>
            logger_stream& operator << (
                const T& item
            );
        };

    public:

        logger (  
            const std::string& name_
        );

        virtual ~logger (
        );

        const std::string& name (
        ) const;

        logger_stream operator << (
            const log_level& l
        ) const;

        bool is_child_of (
            const logger& log
        ) const;

        const log_level level (
        ) const;

        void set_level (
            const log_level& new_level
        );

        bool auto_flush (
        );

        void set_auto_flush (
            bool enabled
        );

                
        template <
            typename T
            >
        void set_output_hook (
            T& object,
            void (T::*hook)(const std::string& logger_name, 
                            const log_level& l,
                            const uint64 thread_id,
                            const char* message_to_log)
        );

        std::streambuf* output_streambuf (
        );

        void set_output_stream (
            std::ostream& out
        );

        print_header_type logger_header (
        ) const;

        void set_logger_header (
            print_header_type print_header
        );

    private:

        logger(const logger&);
        logger& operator=(const logger&);

    };    

}

#endif

