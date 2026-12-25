macro(cppsort_add_warnings target)
    if (MSVC)
        target_compile_options(${target} PRIVATE /W2)
    else()
        target_compile_options(${target} PRIVATE
            -Wall -Wextra -Wcast-align -Wmissing-declarations -Wmissing-include-dirs
            -Wnon-virtual-dtor -Wodr -Wpedantic -Wredundant-decls -Wundef -Wunreachable-code
            $<$<CXX_COMPILER_ID:GNU>:-Wlogical-op -Wuseless-cast -Wzero-as-null-pointer-constant>
            $<$<CXX_COMPILER_ID:Clang>:-Wno-missing-braces>
        )
    endif()
endmacro()

function(mark_system_library target)
    get_target_property(
        TARGET_INCLUDE_DIR
        ${target}
        INTERFACE_INCLUDE_DIRECTORIES
    )
    set_target_properties(
        ${target}
        PROPERTIES
            INTERFACE_SYSTEM_INCLUDE_DIRECTORIES "${TARGET_INCLUDE_DIR}"
    )
endfunction()
