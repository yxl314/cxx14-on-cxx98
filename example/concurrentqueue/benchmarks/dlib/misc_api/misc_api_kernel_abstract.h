#undef DLIB_MISC_API_KERNEl_ABSTRACT_
#ifdef DLIB_MISC_API_KERNEl_ABSTRACT_

#include <string>
#include "../uintn.h"
#include "../algs.h"

namespace dlib
{

    void sleep (
        unsigned long milliseconds
    );

    std::string get_current_dir (
    );

    class set_current_dir_error : public error;

    void set_current_dir (
        const std::string& new_dir
    );

    class locally_change_current_dir : noncopyable
    {
    public:
        explicit locally_change_current_dir (
            const std::string& new_dir
        );

        const std::string& old_dir (
        ) const;

        ~locally_change_current_dir(
        );

        void revert (
        );
    };

    class dir_create_error : public error { 
    public:
        const std::string name
    }; 

    void create_directory (
        const std::string& dir
    );

    class timestamper 
    {

    public:
        uint64 get_timestamp (
        ) const;
    };

}

#endif

