# deploy_fix.cmake
set(SRC_FILE "${CMAKE_ARGV3}")
set(DST_FILE "${CMAKE_ARGV4}")

if(EXISTS "${SRC_FILE}")
    execute_process(COMMAND ${CMAKE_COMMAND} -E copy_if_different "${SRC_FILE}" "${DST_FILE}")
else()
    message(STATUS "Warning: ${SRC_FILE} not found, skipping translation copy.")
endif()