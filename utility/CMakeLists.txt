file(GLOB SOURCES ${CMAKE_SOURCE_DIR}/src/utility/*.cpp)
add_library(UtilityLib STATIC ${SOURCES})

target_include_directories(UtilityLib PUBLIC ${CMAKE_SOURCE_DIR}/include)
target_link_libraries(UtilityLib PRIVATE zookeeper_mt)