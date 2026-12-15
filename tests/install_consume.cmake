# Installs ring to a scratch prefix, then configures, builds and runs a find_package consumer.
# Arguments: BUILD_DIR SOURCE_DIR GENERATOR CXX CXX_FLAGS INCLUDEDIR LIBDIR
set(prefix "${BUILD_DIR}/install-test")
set(consumer_build "${BUILD_DIR}/consumer-build")
file(REMOVE_RECURSE "${prefix}" "${consumer_build}")

execute_process(COMMAND "${CMAKE_COMMAND}" --install "${BUILD_DIR}" --prefix "${prefix}"
    COMMAND_ERROR_IS_FATAL ANY)

foreach(f "${INCLUDEDIR}/ring/buffer.hpp"
          "${LIBDIR}/cmake/ring/ring-targets.cmake"
          "${LIBDIR}/cmake/ring/ring-config.cmake"
          "${LIBDIR}/cmake/ring/ring-config-version.cmake")
    if(NOT EXISTS "${prefix}/${f}")
        message(FATAL_ERROR "install did not place ${f}")
    endif()
endforeach()

execute_process(COMMAND "${CMAKE_COMMAND}" -S "${SOURCE_DIR}/tests/consumer" -B "${consumer_build}"
    -G "${GENERATOR}" "-DCMAKE_PREFIX_PATH=${prefix}" "-DCMAKE_CXX_COMPILER=${CXX}"
    "-DCMAKE_CXX_FLAGS=${CXX_FLAGS}"
    COMMAND_ERROR_IS_FATAL ANY)
execute_process(COMMAND "${CMAKE_COMMAND}" --build "${consumer_build}" COMMAND_ERROR_IS_FATAL ANY)
execute_process(COMMAND "${consumer_build}/consumer" COMMAND_ERROR_IS_FATAL ANY)
