file(GLOB SOURCES ${CMAKE_SOURCE_DIR}/src/logger/*.cpp)
add_library(LoggerLib STATIC ${SOURCES})

target_include_directories(LoggerLib PUBLIC ${CMAKE_SOURCE_DIR}/include)
target_link_libraries(LoggerLib PRIVATE glog)