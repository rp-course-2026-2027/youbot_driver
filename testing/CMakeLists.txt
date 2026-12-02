ADD_EXECUTABLE(base_arm_gripper_test
  ${PROJECT_SOURCE_DIR}/testing/TestSuite.cpp
  ${PROJECT_SOURCE_DIR}/testing/YouBotBaseTest.cpp
  ${PROJECT_SOURCE_DIR}/testing/YouBotBaseTestWithoutThread.cpp
  ${PROJECT_SOURCE_DIR}/testing/YouBotBaseKinematicsTest.cpp
  ${PROJECT_SOURCE_DIR}/testing/YouBotArmTest.cpp
  ${PROJECT_SOURCE_DIR}/testing/YouBotArmTestWithoutThread.cpp
  ${PROJECT_SOURCE_DIR}/testing/YouBotGripperTest.cpp
)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(base_arm_gripper_test PRIVATE -Wall)
endif()

target_link_libraries(base_arm_gripper_test PRIVATE YouBotDriver PkgConfig::CPPUNIT)

INSTALL(TARGETS base_arm_gripper_test RUNTIME DESTINATION bin LIBRARY DESTINATION lib ARCHIVE DESTINATION lib)

