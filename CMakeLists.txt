cmake_minimum_required(VERSION 3.10)

set(EXECUTABLE_OUTPUT_PATH ${CMAKE_CURRENT_SOURCE_DIR}/output)
set(LIBRARY_OUTPUT_PATH ${CMAKE_CURRENT_SOURCE_DIR}/lib)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Debug)
endif()

project(yRPC)

set(MYMUDUO_INSTALL_DIR ~/my_libs/mymuduo CACHE PATH "Path to mymuduo install")
find_library(MY_NET_LIB NetLib HINTS ${MYMUDUO_INSTALL_DIR}/lib)
find_library(MY_TIMER_LIB TimerLib HINTS ${MYMUDUO_INSTALL_DIR}/lib)
find_library(MY_COMMON_LIB CommonLib HINTS ${MYMUDUO_INSTALL_DIR}/lib)
find_library(MY_LOGGER_LIB LoggerLib HINTS ${MYMUDUO_INSTALL_DIR}/lib)
find_library(MY_MEMPOOL_LIB MemoryPoolLib HINTS ${MYMUDUO_INSTALL_DIR}/lib)

# 添加库(添加子文件夹)
add_subdirectory(protoFiles)
add_subdirectory(logger)
add_subdirectory(rpcFiles)
add_subdirectory(utility)
add_subdirectory(ServerClient)

add_subdirectory(test)