#include "dynamic_link.h"
#include "tbb/tbb_config.h"

#include <cstdarg>
#if _WIN32
    #include <malloc.h>

    #define dlopen( name, flags )   LoadLibraryA( name )
    #define dlsym( handle, name )   GetProcAddress( handle, name )
    #define dlclose( handle )       ( ! FreeLibrary( handle ) )
    #define dlerror()               GetLastError()
#ifndef PATH_MAX
    #define PATH_MAX                MAX_PATH
#endif
#else
    #include <dlfcn.h>
    #include <string.h>
    #include <unistd.h>
    #include <limits.h>
    #include <stdlib.h>
#endif

#if __TBB_WEAK_SYMBOLS_PRESENT
    #pragma weak dlopen
    #pragma weak dlsym
    #pragma weak dlclose
    #pragma weak dlerror
    #pragma weak dladdr
#endif

#include "tbb/tbb_misc.h"

#define __USE_TBB_ATOMICS       ( !(__linux__&&__ia64__) || __TBB_BUILD )
#define __USE_STATIC_DL_INIT    (!__ANDROID__)

#if !__USE_TBB_ATOMICS
#include <pthread.h>
#endif

OPEN_INTERNAL_NAMESPACE

#if __TBB_WEAK_SYMBOLS_PRESENT || __TBB_DYNAMIC_LOAD_ENABLED

#if !defined(DYNAMIC_LINK_WARNING) && !__TBB_WIN8UI_SUPPORT
    #define DYNAMIC_LINK_WARNING dynamic_link_warning
    static void dynamic_link_warning( dynamic_link_error_t code, ... ) {
        (void) code;
    }
#endif
    static bool resolve_symbols( dynamic_link_handle module, const dynamic_link_descriptor descriptors[], size_t required )
    {
        LIBRARY_ASSERT( module != NULL, "Module handle is NULL" );
        if ( module == NULL )
            return false;

        #if __TBB_WEAK_SYMBOLS_PRESENT
            if ( !dlsym ) return false;
        #endif

        const size_t n_desc=20;
        LIBRARY_ASSERT( required <= n_desc, "Too many descriptors is required" );
        if ( required > n_desc ) return false;
        pointer_to_handler h[n_desc];

        for ( size_t k = 0; k < required; ++k ) {
            dynamic_link_descriptor const & desc = descriptors[k];
            pointer_to_handler addr = (pointer_to_handler)dlsym( module, desc.name );
            if ( !addr ) {
                return false;
            }
            h[k] = addr;
        }

        for( size_t k = 0; k < required; ++k )
            *descriptors[k].handler = h[k];
        return true;
    }

#if __TBB_WIN8UI_SUPPORT
    bool dynamic_link( const char*  library, const dynamic_link_descriptor descriptors[], size_t required, dynamic_link_handle*, int flags ) {
        dynamic_link_handle tmp_handle = NULL;
        TCHAR wlibrary[256];
        if ( MultiByteToWideChar(CP_UTF8, 0, library, -1, wlibrary, 255) == 0 ) return false;
        if ( flags & DYNAMIC_LINK_LOAD )
            tmp_handle = LoadPackagedLibrary( wlibrary, 0 );
        if (tmp_handle != NULL){
            return resolve_symbols(tmp_handle, descriptors, required);
        }else{
            return false;
        }
    }
    void dynamic_unlink( dynamic_link_handle ) {
    }
    void dynamic_unlink_all() {
    }
#else

    #define MAX_LOADED_MODULES 8

    struct handle_storage {
    #if __USE_TBB_ATOMICS
        ::tbb::atomic<size_t> my_size;
    #else
        size_t my_size;
        pthread_spinlock_t my_lock;
    #endif
        dynamic_link_handle my_handles[MAX_LOADED_MODULES];

        void add_handle(const dynamic_link_handle &handle) {
        #if !__USE_TBB_ATOMICS
            int res = pthread_spin_lock( &my_lock );
            LIBRARY_ASSERT( res==0, "pthread_spin_lock failed" );
        #endif
            const size_t ind = my_size++;
        #if !__USE_TBB_ATOMICS
            res = pthread_spin_unlock( &my_lock );
            LIBRARY_ASSERT( res==0, "pthread_spin_unlock failed" );
        #endif
            LIBRARY_ASSERT( ind < MAX_LOADED_MODULES, "Too many modules are loaded" );
            my_handles[ind] = handle;
        }

        void free_handles() {
            const size_t size = my_size;
            for (size_t i=0; i<size; ++i)
                dynamic_unlink( my_handles[i] );
        }
    };

    handle_storage handles;

#if __USE_TBB_ATOMICS
    static void atomic_once ( void (*func) (void), tbb::atomic< tbb::internal::do_once_state > &once_state ) {
        tbb::internal::atomic_do_once( func, once_state );
    }
#define ATOMIC_ONCE_DECL( var ) tbb::atomic< tbb::internal::do_once_state > var
#else
    static void atomic_once ( void (*func) (), pthread_once_t &once_state ) {
        pthread_once( &once_state, func );
    }
#define ATOMIC_ONCE_DECL( var ) pthread_once_t var = PTHREAD_ONCE_INIT
#endif

    ATOMIC_ONCE_DECL( init_dl_data_state );

    static struct _ap_data {
        char _path[PATH_MAX+1];
        size_t _len;
    } ap_data;

    static void init_ap_data() {
    #if _WIN32
        HMODULE handle;
        BOOL brc = GetModuleHandleExA(
            GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
            (LPSTR)( & dynamic_link ),
            & handle
            );
        if ( !brc ) {
            int err = GetLastError();
            DYNAMIC_LINK_WARNING( dl_sys_fail, "GetModuleHandleEx", err );
            return;
        }
        DWORD drc = GetModuleFileNameA( handle, ap_data._path, static_cast< DWORD >( PATH_MAX ) );
        if ( drc == 0 ) {
            int err = GetLastError();
            DYNAMIC_LINK_WARNING( dl_sys_fail, "GetModuleFileName", err );
            return;
        }
        if ( drc >= PATH_MAX ) {
            DYNAMIC_LINK_WARNING( dl_buff_too_small );
            return;
        }
        char *backslash = strrchr( ap_data._path, '\\' );

        if ( !backslash ) {
            LIBRARY_ASSERT( backslash!=NULL, "Unbelievable.");
            return;
        }
        LIBRARY_ASSERT( backslash >= ap_data._path, "Unbelievable.");
        ap_data._len = (size_t)(backslash - ap_data._path) + 1;
        *(backslash+1) = 0;
    #else
        #if __TBB_WEAK_SYMBOLS_PRESENT
            if ( !dladdr || !dlerror ) return;
        #endif
        Dl_info dlinfo;
        int res = dladdr( (void*)&dynamic_link, &dlinfo );
        if ( !res ) {
            char const * err = dlerror();
            DYNAMIC_LINK_WARNING( dl_sys_fail, "dladdr", err );
            return;
        } else {
            LIBRARY_ASSERT( dlinfo.dli_fname!=NULL, "Unbelievable." );
        }

        char const *slash = strrchr( dlinfo.dli_fname, '/' );
        size_t fname_len=0;
        if ( slash ) {
            LIBRARY_ASSERT( slash >= dlinfo.dli_fname, "Unbelievable.");
            fname_len = (size_t)(slash - dlinfo.dli_fname) + 1;
        }

        size_t rc;
        if ( dlinfo.dli_fname[0]=='/' ) {
            rc = 0;
            ap_data._len = 0;
        } else {
            if ( !getcwd( ap_data._path, sizeof(ap_data._path)/sizeof(ap_data._path[0]) ) ) {
                DYNAMIC_LINK_WARNING( dl_buff_too_small );
                return;
            }
            ap_data._len = strlen( ap_data._path );
            ap_data._path[ap_data._len++]='/';
            rc = ap_data._len;
        }

        if ( fname_len>0 ) {
            if ( ap_data._len>PATH_MAX ) {
                DYNAMIC_LINK_WARNING( dl_buff_too_small );
                ap_data._len=0;
                return;
            }
            strncpy( ap_data._path+rc, dlinfo.dli_fname, fname_len );
            ap_data._len += fname_len;
            ap_data._path[ap_data._len]=0;
        }
    #endif
    }

    static void init_dl_data() {
        init_ap_data();
    #if !__USE_TBB_ATOMICS
        int res;
        res = pthread_spin_init( &handles.my_lock, PTHREAD_PROCESS_SHARED );
        LIBRARY_ASSERT( res==0, "pthread_spin_init failed" );
    #endif
    }

    static class _static_init_dl_data {
    public:
        _static_init_dl_data() {
    #if __USE_STATIC_DL_INIT
            atomic_once( &init_dl_data, init_dl_data_state );
    #endif
        }
    #if !__USE_TBB_ATOMICS
        ~_static_init_dl_data() {
            int res;
            res = pthread_spin_destroy( &handles.my_lock );
            LIBRARY_ASSERT( res==0, "pthread_spin_destroy failed" );
        }
    #endif
    } static_init_dl_data;

    #if __TBB_DYNAMIC_LOAD_ENABLED
    static size_t abs_path( char const * name, char * path, size_t len ) {
        atomic_once( &init_dl_data, init_dl_data_state );

        if ( !ap_data._len )
            return 0;

        size_t name_len = strlen( name );
        size_t full_len = name_len+ap_data._len;
        if ( full_len < len ) {
            strncpy( path, ap_data._path, ap_data._len );
            strncpy( path+ap_data._len, name, name_len );
            path[full_len] = 0;
        }
        return full_len;
    }
    #endif

    #if __TBB_WEAK_SYMBOLS_PRESENT
    static bool weak_symbol_link( const dynamic_link_descriptor descriptors[], size_t required )
    {
        for ( size_t k = 0; k < required; ++k )
            if ( !descriptors[k].ptr )
                return false;
        for ( size_t k = 0; k < required; ++k )
            *descriptors[k].handler = (pointer_to_handler) descriptors[k].ptr;
        return true;
    }
    #else
    static bool weak_symbol_link( const dynamic_link_descriptor[], size_t ) {
        return false;
    }
    #endif

    void dynamic_unlink( dynamic_link_handle handle ) {
        if ( handle ) {
    #if __TBB_WEAK_SYMBOLS_PRESENT
        LIBRARY_ASSERT( dlclose != NULL, "dlopen is present but dlclose is NOT present!?" );
    #endif
    #if __TBB_DYNAMIC_LOAD_ENABLED
            dlclose( handle );
    #endif
        }
    }

    void dynamic_unlink_all() {
        handles.free_handles();
    }

    #if _WIN32
    static dynamic_link_handle global_symbols_link( const char* library, const dynamic_link_descriptor descriptors[], size_t required ) {
        dynamic_link_handle library_handle;
        if ( GetModuleHandleExA( 0, library, &library_handle ) ) {
            if ( resolve_symbols( library_handle, descriptors, required ) )
                return library_handle;
            else
                FreeLibrary( library_handle );
        }
        return 0;
    }
    #else
    static dynamic_link_handle pin_symbols( dynamic_link_descriptor desc, const dynamic_link_descriptor descriptors[], size_t required ) {
        dynamic_link_handle library_handle;
        Dl_info info;
        if ( dladdr( (void*)*desc.handler, &info ) ) {
            library_handle = dlopen( info.dli_fname, RTLD_LAZY );
            if ( library_handle ) {
                if ( !resolve_symbols( library_handle, descriptors, required ) ) {
                    dynamic_unlink(library_handle);
                    library_handle = 0;
                }
            } else {
                char const * err = dlerror();
                DYNAMIC_LINK_WARNING( dl_lib_not_found, info.dli_fname, err );
            }
        }
        else {
            library_handle = 0;
        }
        return library_handle;
    }

    static dynamic_link_handle global_symbols_link( const char*, const dynamic_link_descriptor descriptors[], size_t required ) {
    #if __TBB_WEAK_SYMBOLS_PRESENT
        if ( !dlopen ) return 0;
    #endif
        dynamic_link_handle library_handle = dlopen( NULL, RTLD_LAZY );
    #if __ANDROID__
        if ( !library_handle )
            return 0;
    #endif
        pointer_to_handler handler;
        dynamic_link_descriptor desc = { descriptors[0].name, &handler };
        if ( resolve_symbols( library_handle, &desc, 1 ) )
                return pin_symbols( desc, descriptors, required );
        return 0;
    }
    #endif

    static void save_library_handle( dynamic_link_handle src, dynamic_link_handle *dst ) {
        if ( dst )
            *dst = src;
        else
            handles.add_handle( src );
    }

    dynamic_link_handle dynamic_load( const char* library, const dynamic_link_descriptor descriptors[], size_t required ) {
    #if __TBB_DYNAMIC_LOAD_ENABLED
    #if _XBOX
        return LoadLibrary (library);
    #else
        size_t const len = PATH_MAX + 1;
        char path[ len ];
        size_t rc = abs_path( library, path, len );
        if ( 0 < rc && rc < len ) {
    #if _WIN32
            UINT prev_mode = SetErrorMode (SEM_FAILCRITICALERRORS);
    #endif
    #if __TBB_WEAK_SYMBOLS_PRESENT
        if ( !dlopen ) return 0;
    #endif
            dynamic_link_handle library_handle = dlopen( path, RTLD_LAZY );
    #if _WIN32
            SetErrorMode (prev_mode);
    #endif
            if( library_handle ) {
                if( !resolve_symbols( library_handle, descriptors, required ) ) {
                    dynamic_unlink( library_handle );
                    library_handle = NULL;
                }
            } else
                DYNAMIC_LINK_WARNING( dl_lib_not_found, path, dlerror() );
            return library_handle;
        } else if ( rc>=len )
                DYNAMIC_LINK_WARNING( dl_buff_too_small );
    #endif
    #endif
        return 0;
    }

    bool dynamic_link( const char* library, const dynamic_link_descriptor descriptors[], size_t required, dynamic_link_handle *handle, int flags ) {
        dynamic_link_handle library_handle = ( flags & DYNAMIC_LINK_GLOBAL ) ? global_symbols_link( library, descriptors, required ) : 0;

        if ( !library_handle && ( flags & DYNAMIC_LINK_LOAD ) )
            library_handle = dynamic_load( library, descriptors, required );

        if ( !library_handle && ( flags & DYNAMIC_LINK_WEAK ) )
            return weak_symbol_link( descriptors, required );

        save_library_handle( library_handle, handle );
        return true;
    }

#endif
#else
    bool dynamic_link( const char*, const dynamic_link_descriptor*, size_t, dynamic_link_handle *handle, int ) {
        if ( handle )
            *handle=0;
        return false;
    }

    void dynamic_unlink( dynamic_link_handle ) {
    }

    void dynamic_unlink_all() {
    }
#endif

CLOSE_INTERNAL_NAMESPACE
