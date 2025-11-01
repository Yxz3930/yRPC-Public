file(GLOB SOURCES  ${CMAKE_SOURCE_DIR}/src/protoFiles/*.cc)
add_library(ProtoLib STATIC ${SOURCES})

target_include_directories(ProtoLib PUBLIC ${CMAKE_SOURCE_DIR}/include)
target_link_libraries(ProtoLib protobuf)