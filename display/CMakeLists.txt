add_executable(displayIpAddress DisplayIpAddress.cpp)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(displayIpAddress PRIVATE -Wall)
endif()

install(TARGETS displayIpAddress RUNTIME DESTINATION bin)
