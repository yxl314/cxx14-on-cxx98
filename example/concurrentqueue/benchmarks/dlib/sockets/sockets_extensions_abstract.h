#undef DLIB_SOCKETS_EXTENSIONs_ABSTRACT_
#ifdef DLIB_SOCKETS_EXTENSIONs_ABSTRACT_

#include <memory>
#include <string>

#include "sockets_kernel_abstract.h"
#include "../error.h"

namespace dlib
{

    class invalid_network_address : public dlib::error 
    { 
    };

    struct network_address
    {

        network_address(
        );

        network_address(
            const std::string& full_address
        );

        network_address (
            const char* full_address
        );

        network_address(
            const std::string& host_address_,
            const unsigned short port_
        );
            

        std::string host_address;
        unsigned short port;
    };

    inline bool operator < (
        const network_address& a,
        const network_address& b
    );

    inline bool operator== (
        const network_address& a,
        const network_address& b
    );

    inline bool operator != (
        const network_address& a,
        const network_address& b
    );

    void serialize(
        const network_address& item,
        std::ostream& out
    );

    void deserialize(
        network_address& item,
        std::istream& in 
    );

    std::ostream& operator<< (
        std::ostream& out,
        const network_address& item
    );

    std::istream& operator>> (
        std::istream& in,
        network_address& item
    );

    connection* connect (
        const std::string& host_or_ip,
        unsigned short port
    );

    connection* connect (
        const network_address& addr
    );

    connection* connect (
        const std::string& host_or_ip,
        unsigned short port,
        unsigned long timeout
    );

    bool is_ip_address (
        std::string ip
    );

    void close_gracefully (
        connection* con,
        unsigned long timeout = 500
    );

    void close_gracefully (
        std::unique_ptr<connection>& con,
        unsigned long timeout = 500
    );

}

#endif


