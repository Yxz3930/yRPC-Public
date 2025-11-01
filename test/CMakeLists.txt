
set(EXECUTABLE_OUTPUT_PATH ${CMAKE_CURRENT_SOURCE_DIR}/output)

add_executable(test test.cpp)
target_include_directories(test PRIVATE ${CMAKE_SOURCE_DIR}/include)
target_link_libraries(test PRIVATE LoggerLib RPCLib ProtoLib UtilityLib
                    ${MY_NET_LIB}
                    ${MY_TIMER_LIB}
                    ${MY_COMMON_LIB}
                    ${MY_LOGGER_LIB}
)
find_package(fmt REQUIRED)
target_link_libraries(test PRIVATE fmt::fmt)