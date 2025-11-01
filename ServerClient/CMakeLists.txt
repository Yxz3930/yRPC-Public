
set(EXECUTABLE_OUTPUT_PATH ${CMAKE_CURRENT_SOURCE_DIR}/output)


add_executable(server server.cpp)
target_link_libraries(server PRIVATE LoggerLib RPCLib ProtoLib UtilityLib
                    ${MY_NET_LIB}
                    ${MY_TIMER_LIB}
                    ${MY_COMMON_LIB}
                    ${MY_LOGGER_LIB}
)
find_package(fmt REQUIRED)
target_link_libraries(server PRIVATE fmt::fmt)

add_executable(client client.cpp)
target_link_libraries(client PRIVATE LoggerLib RPCLib ProtoLib UtilityLib
                    ${MY_NET_LIB}
                    ${MY_TIMER_LIB}
                    ${MY_COMMON_LIB}
                    ${MY_LOGGER_LIB}
)
target_link_libraries(client PRIVATE fmt::fmt)