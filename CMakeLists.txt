cmake_minimum_required(VERSION 3.20)
project(YouBot_Driver)

########### cmake configuration and compiler flags ###########
set(CMAKE_BUILD_TYPE Release)
set(CMAKE_C_FLAGS_DEBUG "-fPIC -Wall -g")
set(CMAKE_CXX_FLAGS_DEBUG "-fPIC -Wall -g")
set(CMAKE_C_FLAGS_RELEASE "-fPIC -Wall")
set(CMAKE_CXX_FLAGS_RELEASE "-fPIC -Wall")
set(CMAKE_MODULE_PATH "${PROJECT_SOURCE_DIR}/cmake-modules")
set(LIBRARY_OUTPUT_PATH ${PROJECT_SOURCE_DIR}/lib) #static libraries
set(EXECUTABLE_OUTPUT_PATH ${PROJECT_SOURCE_DIR}/bin) #executables
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${PROJECT_SOURCE_DIR}/lib) #dynamic libraries (plugins)

# find required and optional dependencies

########### Boost ###########
set(Boost_ADDITIONAL_VERSIONS "1.39" "1.39.0" "1.40" "1.40.0" "1.41" "1.41.0" "1.42" "1.42.0")
find_package(Boost REQUIRED COMPONENTS thread date_time filesystem)
if (Boost_FOUND)
  message(STATUS "SUCCESSFUL: Boost found")
else (Boost_FOUND)
  message(STATUS "ERROR: Boost not found")
endif (Boost_FOUND)

########### Doxygen ###########
set(DOXYFILE_LATEX "NO")
set(DOXYFILE_OUTPUT_DIR ${PROJECT_SOURCE_DIR}/doc)
include(UseDoxygen)

########### Simple Open EtherCAT Master Library ###########
add_subdirectory(soem)

include_directories(
 ${PROJECT_SOURCE_DIR}
 ${PROJECT_SOURCE_DIR}/soem/src
)

########### CppUnit and tests ###########
find_package(CppUnit)
if(CppUnit_FOUND)
	message(STATUS "SUCCESSFUL: CPP_UNIT found")
  add_subdirectory(testing)
#else(CppUnit_FOUND)
#	message(STATUS "WARNING: CPP_UNIT not found")
endif (CppUnit_FOUND)

########### youBot display example application ###########
add_subdirectory(display)


set(YOUBOT_DRIVER_SRC
  ${PROJECT_SOURCE_DIR}/youbot/EthercatMaster.cpp
  ${PROJECT_SOURCE_DIR}/youbot/EthercatMasterWithThread.cpp
  ${PROJECT_SOURCE_DIR}/youbot/EthercatMasterWithoutThread.cpp
  ${PROJECT_SOURCE_DIR}/generic/Logger.cpp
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
  generic/dataobjectlockfree//os/oro_powerpc/oro_arch.h  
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


# add_library(YouBotDriver ${YOUBOT_DRIVER_SRC})
add_library(YouBotDriver SHARED ${YOUBOT_DRIVER_SRC})

target_link_libraries(YouBotDriver
  Boost::thread
  Boost::date_time
  Boost::filesystem
  soem
)

# add_library(YouBotDriverShared SHARED "")
# set_target_properties(YouBotDriverShared PROPERTIES OUTPUT_NAME "YouBotDriver")
# set_target_properties(YouBotDriverShared PROPERTIES LINKER_LANGUAGE CXX)
# target_link_libraries(YouBotDriverShared -Wl,-whole-archive YouBotDriver soem -Wl,-no-whole-archive)

macro(install_headers_with_directory HEADER_LIST)
  foreach(HEADER ${${HEADER_LIST}})
    string(REGEX MATCH "(.*)[/\\]" DIR ${HEADER})
    install(FILES ${HEADER} DESTINATION include/youbot/youbot/${DIR})
  endforeach(HEADER)
endmacro(install_headers_with_directory)

macro(install_config_with_directory CONFIG_LIST)
  foreach(CONFIG ${${CONFIG_LIST}})
    string(REGEX MATCH "(.*)[/\\]" DIR ${CONFIG})
    install(FILES ${CONFIG} DESTINATION config/${DIR})
  endforeach(CONFIG)
endmacro(install_config_with_directory)

install_headers_with_directory(YOUBOT_DRIVER_HEADERS)
install_config_with_directory(YOUBOT_DRIVER_CONFIG)
install(TARGETS YouBotDriver RUNTIME DESTINATION bin LIBRARY DESTINATION lib ARCHIVE DESTINATION lib)