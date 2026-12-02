add_library(soem STATIC
  src/ethercatbase.c
  src/ethercatcoe.c
  src/ethercatconfig.c
  src/ethercatfoe.c
  src/ethercatsoe.c
  src/ethercatmain.c
  src/ethercatprint.c
  src/nicdrv.c
  src/ethercatdc.c
)

set_target_properties(soem PROPERTIES POSITION_INDEPENDENT_CODE ON)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(soem PRIVATE -Wall)
endif()

set(SOEM_HEADERS
  src/ethercatbase.h
  src/ethercatcoe.h
  src/ethercatconfig.h
  src/ethercatconfiglist.h
  src/ethercatdc.h
  src/ethercatfoe.h
  src/ethercatmain.h
  src/ethercatprint.h
  src/ethercatsoe.h
  src/ethercattype.h
  src/nicdrv.h
)

install(FILES ${SOEM_HEADERS} DESTINATION include/youbot/youbot/src)

install(TARGETS soem ARCHIVE DESTINATION lib)
