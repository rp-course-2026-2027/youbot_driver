cmake_minimum_required(VERSION 3.28)
project(YouBot_Driver LANGUAGES C CXX)

list(PREPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake-modules")
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/lib")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/lib")
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/bin")

option(YOUBOT_BUILD_HARDWARE_TESTS "Build the youBot hardware tests" ON)

find_package(Boost REQUIRED CONFIG)
include(UseDoxygen)

########### Simple Open EtherCAT Master Library ###########
add_subdirectory(SOEM)
set_target_properties(soem PROPERTIES POSITION_INDEPENDENT_CODE ON)

include_directories(${PROJECT_SOURCE_DIR})

########### youBot display example application ###########
add_subdirectory(display)


set(YOUBOT_DRIVER_SRC
  ${PROJECT_SOURCE_DIR}/youbot/EthercatMailbox.cpp
  ${PROJECT_SOURCE_DIR}/youbot/EthercatMaster.cpp
  ${PROJECT_SOURCE_DIR}/youbot/EthercatMasterWithThread.cpp
  ${PROJECT_SOURCE_DIR}/youbot/EthercatMasterWithoutThread.cpp
  ${PROJECT_SOURCE_DIR}/generic/Logger.cpp
  ${PROJECT_SOURCE_DIR}/generic/Time.cpp
  ${PROJECT_SOURCE_DIR}/generic/ConfigFile.cpp
  ${PROJECT_SOURCE_DIR}/generic/PidController.cpp
  ${PROJECT_SOURCE_DIR}/generic-joint/JointData.cpp
  ${PROJECT_SOURCE_DIR}/generic-joint/JointTrajectory.cpp
  ${PROJECT_SOURCE_DIR}/youbot/YouBotJoint.cpp
  ${PROJECT_SOURCE_DIR}/youbot/JointLimitMonitor.cpp
  ${PROJECT_SOURCE_DIR}/youbot/YouBotBase.cpp
  ${PROJECT_SOURCE_DIR}/youbot/YouBotManipulator.cpp
  ${PROJECT_SOURCE_DIR}/youbot/YouBotGripper.cpp
  ${PROJECT_SOURCE_DIR}/youbot/YouBotGripperBar.cpp
  ${PROJECT_SOURCE_DIR}/youbot/YouBotGripperParameter.cpp
  ${PROJECT_SOURCE_DIR}/youbot/DataTrace.cpp
  ${PROJECT_SOURCE_DIR}/youbot/GripperDataTrace.cpp
  ${PROJECT_SOURCE_DIR}/youbot/YouBotJointParameter.cpp
  ${PROJECT_SOURCE_DIR}/youbot/YouBotJointParameterReadOnly.cpp
  ${PROJECT_SOURCE_DIR}/youbot/YouBotJointParameterPasswordProtected.cpp
  ${PROJECT_SOURCE_DIR}/youbot/JointTrajectoryController.cpp
  ${PROJECT_SOURCE_DIR}/base-kinematic/FourSwedishWheelOmniBaseKinematic.cpp
  ${PROJECT_SOURCE_DIR}/base-kinematic/FourSwedishWheelOmniBaseKinematicConfiguration.cpp
)


set(YOUBOT_DRIVER_HEADERS
  youbot/EthercatMaster.hpp
  youbot/EthercatMasterInterface.hpp
  youbot/EthercatMasterWithThread.hpp
  youbot/EthercatMasterWithoutThread.hpp
  youbot/YouBotGripper.hpp
  youbot/YouBotGripperBar.hpp
  youbot/YouBotGripperParameter.hpp
  youbot/YouBotBase.hpp
  youbot/YouBotManipulator.hpp
  youbot/YouBotJoint.hpp
  youbot/JointLimitMonitor.hpp
  youbot/YouBotJointParameterReadOnly.hpp
	youbot/YouBotJointParameterPasswordProtected.hpp
  youbot/YouBotJointParameter.hpp
  youbot/YouBotSlaveMailboxMsg.hpp
  youbot/YouBotSlaveMsg.hpp
  youbot/ProtocolDefinitions.hpp
  youbot/YouBotJointStorage.hpp
  youbot/DataTrace.hpp
  youbot/GripperDataTrace.hpp
  youbot/JointTrajectoryController.hpp
  base-kinematic/FourSwedishWheelOmniBaseKinematic.hpp
  base-kinematic/FourSwedishWheelOmniBaseKinematicConfiguration.hpp
  base-kinematic/WheeledBaseKinematic.hpp
  generic/Exceptions.hpp
  generic/Logger.hpp
  generic/Time.hpp
  generic/Units.hpp
  generic/ConfigFile.hpp
  generic/PidController.hpp
  generic/dataobjectlockfree/DataObjectLockFree.hpp
  generic/dataobjectlockfree/target.hpp
  generic/dataobjectlockfree/os/oro_arch.h
  generic/dataobjectlockfree/os/oro_gcc/oro_arch.h
  generic/dataobjectlockfree/os/oro_i386/oro_arch.h
  generic/dataobjectlockfree/os/oro_msvc/oro_arch.h
  generic/dataobjectlockfree/os/oro_powerpc/oro_arch.h
  generic/dataobjectlockfree/os/oro_powerpc/oro_atomic.h  
  generic/dataobjectlockfree/os/oro_powerpc/oro_system.h
  generic/dataobjectlockfree/os/oro_x86_64/oro_arch.h
  generic-gripper/Gripper.hpp
  generic-gripper/GripperData.hpp
  generic-gripper/GripperParameter.hpp
  generic-joint/Joint.hpp
  generic-joint/JointData.hpp
  generic-joint/JointTrajectory.hpp
  generic-joint/JointParameter.hpp
  one-dof-gripper/OneDOFGripper.hpp
  one-dof-gripper/OneDOFGripperData.hpp
)

set(YOUBOT_DRIVER_CONFIG
  ${PROJECT_SOURCE_DIR}/config/youbot-ethercat.cfg
  ${PROJECT_SOURCE_DIR}/config/youbot-base.cfg
  ${PROJECT_SOURCE_DIR}/config/youbot-manipulator.cfg
)


add_library(YouBotDriver SHARED ${YOUBOT_DRIVER_SRC})

target_compile_features(YouBotDriver PUBLIC cxx_std_17)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(YouBotDriver PRIVATE -Wall)
endif()

target_link_libraries(YouBotDriver PUBLIC
  soem
)

add_executable(check_recovery EXCLUDE_FROM_ALL examples/check_recovery.cpp)
target_link_libraries(check_recovery PRIVATE YouBotDriver)

add_executable(check_motion EXCLUDE_FROM_ALL examples/check_motion.cpp)
target_link_libraries(check_motion PRIVATE YouBotDriver)

if(YOUBOT_BUILD_HARDWARE_TESTS)
  find_package(PkgConfig REQUIRED)
  pkg_check_modules(CPPUNIT REQUIRED IMPORTED_TARGET cppunit>=1.12.0)
  add_subdirectory(testing)
endif()

macro(install_headers_with_directory HEADER_LIST)
  foreach(HEADER IN LISTS ${HEADER_LIST})
    get_filename_component(HEADER_DIR "${HEADER}" DIRECTORY)
    install(FILES "${HEADER}" DESTINATION include/youbot/youbot/${HEADER_DIR})
  endforeach()
endmacro()

install_headers_with_directory(YOUBOT_DRIVER_HEADERS)
install(FILES ${YOUBOT_DRIVER_CONFIG} DESTINATION config)
install(TARGETS YouBotDriver RUNTIME DESTINATION bin LIBRARY DESTINATION lib ARCHIVE DESTINATION lib)
