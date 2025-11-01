file(GLOB SOURCES ${CMAKE_SOURCE_DIR}/src/rpcFiles/*.cpp)
add_library(RPCLib STATIC ${SOURCES})

target_include_directories(RPCLib 
    PUBLIC 
    ${CMAKE_SOURCE_DIR}/include        # yRPC 的 include
    ${MYMUDUO_INSTALL_DIR}/include     # mymuduo 的 include
)

target_link_libraries(RPCLib PRIVATE 
                        LoggerLib zookeeper_mt 
                        ${MY_NET_LIB}
                        ${MY_TIMER_LIB}
                        )