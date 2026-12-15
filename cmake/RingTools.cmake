# Locates clang-format and clang-tidy and provides format-check and ring_enable_tidy().
set(RING_LLVM_ROOT "" CACHE PATH "LLVM install root for clang-format/clang-tidy")

set(_ring_llvm_hints
    /opt/homebrew/opt/llvm@22/bin
    /opt/homebrew/opt/llvm/bin
    /usr/local/opt/llvm/bin)

function(_ring_find_tool var name)
    if(RING_LLVM_ROOT)
        # The override wins over every other location, including a path cached by an earlier configure.
        unset(${var} CACHE)
        find_program(${var} ${name} PATHS "${RING_LLVM_ROOT}/bin" NO_DEFAULT_PATH)
        if(NOT ${var})
            message(FATAL_ERROR "${name} not found under RING_LLVM_ROOT=${RING_LLVM_ROOT}/bin; fix or clear RING_LLVM_ROOT")
        endif()
    endif()
    find_program(${var} ${name} HINTS ${_ring_llvm_hints})
    if(NOT ${var})
        message(FATAL_ERROR "${name} not found; set RING_LLVM_ROOT to an LLVM install prefix")
    endif()
endfunction()

_ring_find_tool(RING_CLANG_FORMAT clang-format)
_ring_find_tool(RING_CLANG_TIDY clang-tidy)

file(GLOB_RECURSE RING_FORMAT_FILES CONFIGURE_DEPENDS
    "${CMAKE_SOURCE_DIR}/include/*.hpp" "${CMAKE_SOURCE_DIR}/include/*.cpp"
    "${CMAKE_SOURCE_DIR}/tests/*.hpp" "${CMAKE_SOURCE_DIR}/tests/*.cpp"
    "${CMAKE_SOURCE_DIR}/example/*.hpp" "${CMAKE_SOURCE_DIR}/example/*.cpp")

add_custom_target(format-check
    COMMAND ${RING_CLANG_FORMAT} --dry-run --Werror ${RING_FORMAT_FILES}
    WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
    VERBATIM)

set(RING_CLANG_TIDY_COMMAND "${RING_CLANG_TIDY}" "--config-file=${CMAKE_SOURCE_DIR}/.clang-tidy")

# Runs clang-tidy while building one target, without leaking to Catch2 or consumers.
function(ring_enable_tidy target)
    set_target_properties(${target} PROPERTIES CXX_CLANG_TIDY "${RING_CLANG_TIDY_COMMAND}")
endfunction()
