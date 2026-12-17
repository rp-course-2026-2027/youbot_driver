/****************************************************************
 *
 * Copyright (c) 2011
 * All rights reserved.
 *
 * Hochschule Bonn-Rhein-Sieg
 * University of Applied Sciences
 * Computer Science Department
 *
 * +++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
 *
 * Author:
 * Jan Paulus, Nico Hochgeschwender, Michael Reckhaus, Azamat Shakhimardanov
 * Supervised by:
 * Gerhard K. Kraetzschmar
 *
 * +++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
 *
 * This sofware is published under a dual-license: GNU Lesser General Public 
 * License LGPL 2.1 and BSD license. The dual-license implies that users of this
 * code may choose which terms they prefer.
 *
 * +++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 *     * Redistributions of source code must retain the above copyright
 *       notice, this list of conditions and the following disclaimer.
 *     * Redistributions in binary form must reproduce the above copyright
 *       notice, this list of conditions and the following disclaimer in the
 *       documentation and/or other materials provided with the distribution.
 *     * Neither the name of the Hochschule Bonn-Rhein-Sieg nor the names of its
 *       contributors may be used to endorse or promote products derived from
 *       this software without specific prior written permission.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU Lesser General Public License LGPL as
 * published by the Free Software Foundation, either version 2.1 of the
 * License, or (at your option) any later version or the BSD license.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU Lesser General Public License LGPL and the BSD license for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License LGPL and BSD license along with this program.
 *
 ****************************************************************/
#include "youbot/EthercatMailbox.hpp"
#include "youbot/EthercatMasterWithThread.hpp"
#include "youbot/DataTrace.hpp"
#include <algorithm>

namespace youbot {

EthercatMasterWithThread::EthercatMasterWithThread(const std::string& configFile, const std::string& configFilePath) {
  // Bouml preserved body begin 00041171

    ethernetDevice = "eth0";
    timeTillNextEthercatUpdate = 1000; //usec
    mailboxTimeout = 4000; //micro sec
    ethercatTimeout = 500; //micro sec
    maxCommunicationErrors = 100;
    this->automaticSendOn = true;
    this->automaticReceiveOn = true;
    this->configFileName = configFile;
    this->configFilepath = configFilePath;
    configfile = NULL;

    //read ethercat parameters form config file
    configfile = new ConfigFile(this->configFileName, this->configFilepath);

    // configfile.setSection("EtherCAT");
    configfile->readInto(ethernetDevice, "EtherCAT", "EthernetDevice");
    configfile->readInto(timeTillNextEthercatUpdate, "EtherCAT", "EtherCATUpdateRate_[usec]");
    configfile->readInto(ethercatTimeout, "EtherCAT", "EtherCATTimeout_[usec]");
    configfile->readInto(mailboxTimeout, "EtherCAT", "MailboxTimeout_[usec]");
    configfile->readInto(maxCommunicationErrors, "EtherCAT", "MaximumNumberOfEtherCATErrors");

    try {
      this->initializeEthercat();
    } catch (...) {
      this->closeEthercat();
      delete configfile;
      throw;
    }


  // Bouml preserved body end 00041171
}

EthercatMasterWithThread::~EthercatMasterWithThread() {
  // Bouml preserved body begin 000411F1
    {
      std::lock_guard<std::mutex> lock(commandMutex);
      stopThread.store(true);
    }
    retryWakeup.notify_one();
    if (workerThread.joinable()) {
      workerThread.join();
    }
    this->closeEthercat();
    if (configfile != NULL)
      delete configfile;
  // Bouml preserved body end 000411F1
}

bool EthercatMasterWithThread::isThreadActive() {
  // Bouml preserved body begin 000E6AF1
    return true;
  // Bouml preserved body end 000E6AF1
}

///return the quantity of ethercat slave which have an input/output buffer
unsigned int EthercatMasterWithThread::getNumberOfSlaves() const {
  // Bouml preserved body begin 00044A71
    return this->nrOfSlaves;
  // Bouml preserved body end 00044A71
}

void EthercatMasterWithThread::AutomaticSendOn(const bool enableAutomaticSend) {
  // Bouml preserved body begin 000775F1
    std::lock_guard<std::mutex> lock(commandMutex);
    this->automaticSendOn = enableAutomaticSend;

    if (this->automaticSendOn == true) {
      unsigned int slaveNo = 0;

      for (unsigned int i = 0; i < automaticSendOffBufferVector.size(); i++) {
        slaveNo = automaticSendOffBufferVector[i].jointNumber - 1;
        slaveMessages[slaveNo].stctInput.Set(automaticSendOffBufferVector[i].stctInput);
        slaveMessages[slaveNo].stctOutput.Set(automaticSendOffBufferVector[i].stctOutput);
        slaveMessages[slaveNo].jointNumber.Set(automaticSendOffBufferVector[i].jointNumber);
      }

      automaticSendOffBufferVector.clear();
    } else {
      return;
    }
    return;
  // Bouml preserved body end 000775F1
}

void EthercatMasterWithThread::AutomaticReceiveOn(const bool enableAutomaticReceive) {
  // Bouml preserved body begin 0008FB71
    std::lock_guard<std::mutex> lock(commandMutex);
    this->automaticReceiveOn = enableAutomaticReceive;


    if (this->automaticReceiveOn == false) {
      

      for (unsigned int i = 0; i < slaveMessages.size(); i++) {
        slaveMessages[i].stctInput.Get(automaticReceiveOffBufferVector[i].stctInput);
        slaveMessages[i].stctOutput.Get(automaticReceiveOffBufferVector[i].stctOutput);
        slaveMessages[i].jointNumber.Get(automaticReceiveOffBufferVector[i].jointNumber);
      }
    }

    return;
  // Bouml preserved body end 0008FB71
}

///provides all ethercat slave informations from the SOEM driver
///@param ethercatSlaveInfos ethercat slave informations
void EthercatMasterWithThread::getEthercatDiagnosticInformation(std::vector<ec_slavet>& ethercatSlaveInfos) {
  // Bouml preserved body begin 00061EF1
    ethercatSlaveInfos = this->ethercatSlaveInfo;
    for (unsigned int i = 0; i < ethercatSlaveInfos.size(); i++) {
      ethercatSlaveInfos[i].inputs = NULL;
      ethercatSlaveInfos[i].outputs = NULL;
    }
  // Bouml preserved body end 00061EF1
}

///sends ethercat messages to the motor controllers
/// returns a true if everything it OK and returns false if something fail
bool EthercatMasterWithThread::sendProcessData() {
  // Bouml preserved body begin 000E68F1
    throw std::runtime_error("When using the EthercatMaster with thread there is not need to send process data manual.");
    return false;
  // Bouml preserved body end 000E68F1
}

/// receives ethercat messages from the motor controllers
/// returns a true if everything it OK and returns false if something fail
bool EthercatMasterWithThread::receiveProcessData() {
  // Bouml preserved body begin 000E6971
    throw std::runtime_error("When using the EthercatMaster with thread there is not need to receive process data manual");
    return false;
  // Bouml preserved body end 000E6971
}

/// checks if an error has occurred in the soem driver
/// returns a true if an error has occurred
bool EthercatMasterWithThread::isErrorInSoemDriver() {
  // Bouml preserved body begin 000E69F1

    return soemError.load();

  // Bouml preserved body end 000E69F1
}

void EthercatMasterWithThread::registerJointTrajectoryController(JointTrajectoryController* object, const unsigned int JointNumber) {
  // Bouml preserved body begin 000EBCF1
    std::lock_guard<std::mutex> lock(commandMutex);
    {
      std::lock_guard<std::mutex> trajectoryControllerMutex(trajectoryControllerVectorMutex);
      if ((JointNumber - 1) >= trajectoryControllers.size())
        throw std::out_of_range("Invalid joint number");
      if (trajectoryControllers[JointNumber - 1])
        throw std::runtime_error("A joint trajectory controller is already registered for this joint");

      if (object)
        object->setMotionAllowed(motionEnabled);
      trajectoryControllers[JointNumber - 1] = object;
    }
    LOG(debug) << "register joint trajectory controller for joint: " << JointNumber;
  // Bouml preserved body end 000EBCF1
}

void EthercatMasterWithThread::deleteJointTrajectoryControllerRegistration(const unsigned int JointNumber) {
  // Bouml preserved body begin 000F06F1
    {
      std::lock_guard<std::mutex> trajectoryControllerMutex(trajectoryControllerVectorMutex);
      if ((JointNumber - 1) >= this->trajectoryControllers.size())
        throw std::out_of_range("Invalid joint number");

      if (auto* controller = trajectoryControllers[JointNumber - 1])
        controller->setMotionAllowed(false);
      trajectoryControllers[JointNumber - 1] = nullptr;
    }
    LOG(debug) << "delete joint trajectory controller registration for joint: " << JointNumber;
  // Bouml preserved body end 000F06F1
}

unsigned int EthercatMasterWithThread::getNumberOfThreadCyclesPerSecond() {
  // Bouml preserved body begin 000F41F1

    return static_cast<unsigned int> (1.0 / ((double) timeTillNextEthercatUpdate / 1000 / 1000));
  // Bouml preserved body end 000F41F1
}

bool EthercatMasterWithThread::isEtherCATConnectionEstablished() {
  // Bouml preserved body begin 000F7771
    return ethercatConnectionEstablished.load();
  // Bouml preserved body end 000F7771
}

void EthercatMasterWithThread::registerJointLimitMonitor(JointLimitMonitor* object, const unsigned int JointNumber) {
  // Bouml preserved body begin 000FB071
    {
      std::lock_guard<std::mutex> limitMonitorMutex(jointLimitMonitorVectorMutex);
      if (this->jointLimitMonitors[JointNumber - 1] != NULL)
        LOG(warning) << "A joint limit monitor is already register for this joint!";
      if ((JointNumber - 1) >= this->jointLimitMonitors.size())
        throw std::out_of_range("Invalid joint number");

      this->jointLimitMonitors[JointNumber - 1] = object;
    }
    LOG(debug) << "register a joint limit monitor for joint: " << JointNumber;
  // Bouml preserved body end 000FB071
}

void EthercatMasterWithThread::registerDataTrace(void* object, const unsigned int JointNumber) {
  // Bouml preserved body begin 00105871
    {
      std::lock_guard<std::mutex> datatraceM(dataTracesMutex);
      if (this->dataTraces[JointNumber - 1] != NULL)
        throw std::runtime_error("A data trace is already register for this joint!");
      if ((JointNumber - 1) >= this->dataTraces.size())
        throw std::out_of_range("Invalid joint number");

      this->dataTraces[JointNumber - 1] = (DataTrace*)object;
    }
    LOG(debug) << "register a data trace for joint: " << JointNumber;
  // Bouml preserved body end 00105871
}

void EthercatMasterWithThread::deleteDataTraceRegistration(const unsigned int JointNumber) {
  // Bouml preserved body begin 001058F1
    {
      std::lock_guard<std::mutex> datatraceM(dataTracesMutex);
      if ((JointNumber - 1) >= this->dataTraces.size())
        throw std::out_of_range("Invalid joint number");

      this->dataTraces[JointNumber - 1] = NULL;

    }
    LOG(debug) << "removed data trace for joint: " << JointNumber;
  // Bouml preserved body end 001058F1
}

///establishes the ethercat connection
void EthercatMasterWithThread::initializeEthercat() {
  // Bouml preserved body begin 000410F1

    /* initialise SOEM, bind socket to ifname */
    socketOpen = true;
    if (ecx_init(&context, ethernetDevice.c_str()) > 0) {
      LOG(info) << "Initializing EtherCAT on " << ethernetDevice << " with communication thread";
      /* find and auto-config slaves */
      if (ecx_config_init(&context) > 0) {
        const int mappedBytes = ecx_config_map_group(&context, IOmap_.data(), 0);
        if (mappedBytes <= 0 || static_cast<std::size_t>(mappedBytes) > IOmap_.size()) {
          throw std::runtime_error("Invalid EtherCAT process data size.");
        }

        // SOEM 2.0.1 can leave mbx_l/mbx_rl at 0 for some slaves (e.g. TMCM-1632)
        // even though the mailbox offsets are valid. Infer the size from the
        // offset gap and rewrite the mailbox sync managers.
        detail::fixupMailboxSizes(context);

        LOG(trace) << context.slavecount << " EtherCAT slaves found and configured.";

        /* wait for all slaves to reach SAFE_OP state */
        ecx_statecheck(&context, 0, EC_STATE_SAFE_OP, EC_TIMEOUTSTATE);
        if (context.slavelist[0].state != EC_STATE_SAFE_OP) {
          LOG(warning) << "Not all EtherCAT slaves reached safe operational state.";
          ecx_readstate(&context);
          //If not all slaves operational find out which one
          for (int i = 1; i <= context.slavecount; i++) {
            if (context.slavelist[i].state != EC_STATE_SAFE_OP) {
              LOG(info) << "Slave " << i << " State=" << context.slavelist[i].state << " StatusCode=" << context.slavelist[i].ALstatuscode << " : " << ec_ALstatuscode2string(context.slavelist[i].ALstatuscode);

            }
          }
        }


      } else {
        throw std::runtime_error("No EtherCAT slaves found!");
      }

    } else {
      throw std::runtime_error("No socket connection on " + ethernetDevice + "\nExcecute as root");
    }


    std::string baseJointControllerName = "TMCM-174";
    std::string baseJointControllerNameAlternative = "TMCM-1632";
    std::string manipulatorJointControllerName = "TMCM-174";
    std::string ManipulatorJointControllerNameAlternative = "TMCM-1610";
    std::string actualSlaveName;
    nrOfSlaves = 0;
    YouBotSlaveMsgThreadSafe emptySlaveMsgThreadSafe;

    configfile->readInto(baseJointControllerName, "BaseJointControllerName");
    configfile->readInto(baseJointControllerNameAlternative, "BaseJointControllerNameAlternative");
    configfile->readInto(manipulatorJointControllerName, "ManipulatorJointControllerName");
    configfile->readInto(ManipulatorJointControllerNameAlternative, "ManipulatorJointControllerNameAlternative");

    //reserve memory for all slave with a input/output buffer
    for (int cnt = 1; cnt <= context.slavecount; cnt++) {
           LOG(trace) << "Slave: " << cnt  << " Name: " << context.slavelist[cnt].name  << " Output size: " << context.slavelist[cnt].Obits
                   << "bits Input size: " << context.slavelist[cnt].Ibits << "bits State: " << context.slavelist[cnt].state
                   << " delay: " << context.slavelist[cnt].pdelay; //<< " has dclock: " << (bool)context.slavelist[cnt].hasdc;

      actualSlaveName = context.slavelist[cnt].name;
      if ((actualSlaveName == baseJointControllerName || actualSlaveName == baseJointControllerNameAlternative || 
              actualSlaveName == manipulatorJointControllerName || actualSlaveName == ManipulatorJointControllerNameAlternative
              ) && context.slavelist[cnt].Obits > 0 && context.slavelist[cnt].Ibits > 0) {
        const auto& slave = context.slavelist[cnt];
        if (!slave.outputs || !slave.inputs || slave.Ostartbit != 0 || slave.Istartbit != 0 ||
            slave.Obits < sizeof(SlaveMessageOutput) * 8 ||
            slave.Ibits < sizeof(SlaveMessageInput) * 8) {
          throw std::runtime_error("Invalid PDO layout for youBot controller " + actualSlaveName);
        }
        nrOfSlaves++;
        ethercatOutputBufferVector.push_back((SlaveMessageOutput*) (context.slavelist[cnt].outputs));
        ethercatInputBufferVector.push_back((SlaveMessageInput*) (context.slavelist[cnt].inputs));
        YouBotSlaveMailboxMsgThreadSafe emptyMailboxSlaveMsg(cnt);
        mailboxMessages.push_back(emptyMailboxSlaveMsg);
        pendingMailboxMsgsReply.push_back(false);
        discardMailboxReply.push_back(false);
        trajectoryControllers.push_back(NULL);
        jointLimitMonitors.push_back(NULL);
        slaveMessages.push_back(emptySlaveMsgThreadSafe);
        outstandingMailboxMsgFlag.push_back(false);
        newInputMailboxMsgFlag.push_back(false);
        dataTraces.push_back(NULL);
      }
    }
    automaticReceiveOffBufferVector.resize(slaveMessages.size());

    if (nrOfSlaves == 0) {
      throw std::runtime_error("No EtherCAT slave could be found");
    }
    LOG(info) << nrOfSlaves << " EtherCAT slaves found";

    LOG(trace) << "Request operational state for all EtherCAT slaves";
    // Send stopped outputs before requesting OP.
    for (auto* output : ethercatOutputBufferVector) {
      *output = SlaveMessageOutput{};
      output->controllerMode = MOTOR_STOP;
    }
    ecx_send_processdata(&context);
    ecx_receive_processdata(&context, EC_TIMEOUTRET);
    context.slavelist[0].state = EC_STATE_OPERATIONAL;
    ecx_writestate(&context, 0);
    if (ecx_statecheck(&context, 0, EC_STATE_OPERATIONAL, EC_TIMEOUTSTATE) != EC_STATE_OPERATIONAL) {
      throw std::runtime_error("Not all EtherCAT slaves reached operational state.");
    }
    LOG(trace) << "Operational state reached for all EtherCAT slaves.";

    for (int slave = 1; slave <= context.slavecount; ++slave) {
      ethercatSlaveInfo.push_back(context.slavelist[slave]);
    }

    ethercatConnectionEstablished.store(true);
    workerThread = std::thread(&EthercatMasterWithThread::updateSensorActorValues, this);
    return;
  // Bouml preserved body end 000410F1
}

///closes the ethercat connection
bool EthercatMasterWithThread::closeEthercat() {
  // Bouml preserved body begin 00041271

    this->ethercatConnectionEstablished = false;
    if (socketOpen) {
      if (context.slavecount > 0) {
        context.slavelist[0].state = EC_STATE_SAFE_OP;
        ecx_writestate(&context, 0);
      }
      ecx_close(&context);
      socketOpen = false;
    }

    return true;
  // Bouml preserved body end 00041271
}

///stores a ethercat message to the buffer
///@param msgBuffer ethercat message
///@param jointNumber joint number of the sender joint
void EthercatMasterWithThread::setMsgBuffer(const YouBotSlaveMsg& msgBuffer, const unsigned int jointNumber) {
  // Bouml preserved body begin 000414F1
    std::lock_guard<std::mutex> lock(commandMutex);

    if (!motionEnabled)
      return;

    if (this->automaticSendOn == true) {
      slaveMessages[jointNumber - 1].stctOutput.Set(msgBuffer.stctOutput);
    } else {
      YouBotSlaveMsg localMsg;
      localMsg.stctInput = msgBuffer.stctInput;
      localMsg.stctOutput = msgBuffer.stctOutput;
      localMsg.jointNumber = jointNumber;
      automaticSendOffBufferVector.push_back(localMsg);
    }

  // Bouml preserved body end 000414F1
}

///get a ethercat message form the buffer
///@param msgBuffer ethercat message
///@param jointNumber joint number of the receiver joint
void EthercatMasterWithThread::getMsgBuffer(const unsigned int jointNumber, YouBotSlaveMsg& returnMsg) {
  // Bouml preserved body begin 00041571
    std::lock_guard<std::mutex> lock(commandMutex);

    if (this->automaticReceiveOn == true) {
      slaveMessages[jointNumber - 1].stctInput.Get(returnMsg.stctInput);
      slaveMessages[jointNumber - 1].stctOutput.Get(returnMsg.stctOutput);
      slaveMessages[jointNumber - 1].jointNumber.Get(returnMsg.jointNumber);
    } else {
      returnMsg = this->automaticReceiveOffBufferVector[jointNumber - 1];
    }

  // Bouml preserved body end 00041571
}

///stores a mailbox message in a buffer which will be sent to the motor controllers
///@param msgBuffer ethercat mailbox message
///@param jointNumber joint number of the sender joint
void EthercatMasterWithThread::setMailboxMsgBuffer(const YouBotSlaveMailboxMsg& msgBuffer, const unsigned int jointNumber) {
  // Bouml preserved body begin 00049D71
    std::lock_guard<std::mutex> lock(commandMutex);
    const auto& output = msgBuffer.stctOutput;
    const bool readOnly = output.commandNumber == GAP || output.commandNumber == GGP ||
                          output.commandNumber == GIO || output.commandNumber == GCO ||
                          output.commandNumber == FIRMWARE_VERSION ||
                          (output.commandNumber == RFS && output.typeNumber == RFS_STATUS);
    if (!ethercatConnectionEstablished.load() || (!motionEnabled && !readOnly))
      return;

    this->mailboxMessages[jointNumber - 1].stctOutput.Set(output);
    outstandingMailboxMsgFlag[jointNumber - 1] = true;
    return;
  // Bouml preserved body end 00049D71
}

///gets a mailbox message form the buffer which came form the motor controllers
///@param msgBuffer ethercat mailbox message
///@param jointNumber joint number of the receiver joint
bool EthercatMasterWithThread::getMailboxMsgBuffer(YouBotSlaveMailboxMsg& mailboxMsg, const unsigned int jointNumber) {
  // Bouml preserved body begin 00049DF1
    std::lock_guard<std::mutex> lock(commandMutex);
    if (newInputMailboxMsgFlag[jointNumber - 1] == true) {
      this->mailboxMessages[jointNumber - 1].stctInput.Get(mailboxMsg.stctInput);
      newInputMailboxMsgFlag[jointNumber - 1] = false;
      return true;
    }
    return false;
  // Bouml preserved body end 00049DF1
}

///sends the mailbox Messages which have been stored in the buffer
///@param mailboxMsg ethercat mailbox message
bool EthercatMasterWithThread::sendMailboxMessage(const YouBotSlaveMailboxMsg& mailboxMsg) {
  return detail::sendTmclMailbox(context, mailboxMsg, mailboxTimeout);
}

///receives mailbox messages and stores them in the buffer
///@param mailboxMsg ethercat mailbox message
bool EthercatMasterWithThread::receiveMailboxMessage(YouBotSlaveMailboxMsg& mailboxMsg) {
  return detail::receiveTmclMailbox(context, mailboxMsg, mailboxTimeout);
}

void EthercatMasterWithThread::setEmergencyStopActive(bool active) {
  std::lock_guard<std::mutex> lock(commandMutex);
  if (active && !emergencyStopActive && ethercatConnectionEstablished.load())
    blockMotion();
  emergencyStopActive = active;
}

bool EthercatMasterWithThread::isMotionEnabled() {
  std::lock_guard<std::mutex> lock(commandMutex);
  return motionEnabled;
}

bool EthercatMasterWithThread::enableMotion() {
  std::lock_guard<std::mutex> lock(commandMutex);
  if (emergencyStopActive || !ethercatConnectionEstablished.load())
    return false;

  motionEnabled = true;
  std::lock_guard<std::mutex> trajectoryLock(trajectoryControllerVectorMutex);
  for (auto* controller : trajectoryControllers) {
    if (controller)
      controller->setMotionAllowed(true);
  }
  return true;
}

// Called with commandMutex held. The next PDO exchange sends MOTOR_STOP.
void EthercatMasterWithThread::blockMotion() {
  motionEnabled = false;
  SlaveMessageOutput stop;
  stop.controllerMode = MOTOR_STOP;
  automaticSendOffBufferVector.clear();
  for (unsigned int i = 0; i < nrOfSlaves; ++i) {
    *ethercatOutputBufferVector[i] = stop;
    slaveMessages[i].stctOutput.Set(stop);
    automaticReceiveOffBufferVector[i].stctOutput = stop;
    discardMailboxReply[i] = discardMailboxReply[i] || pendingMailboxMsgsReply[i];
    pendingMailboxMsgsReply[i] = false;
    outstandingMailboxMsgFlag[i] = false;
    newInputMailboxMsgFlag[i] = false;
  }

  std::lock_guard<std::mutex> trajectoryLock(trajectoryControllerVectorMutex);
  for (auto* controller : trajectoryControllers) {
    if (controller)
      controller->setMotionAllowed(false);
  }
}

bool EthercatMasterWithThread::exchangeProcessData() {
  const auto& group = context.grouplist[0];
  const int expectedWkc = 2 * group.outputsWKC + group.inputsWKC;
  const int sent = ecx_send_processdata(&context);
  const int wkc = ecx_receive_processdata(&context, ethercatTimeout);
  soemError.store(ecx_iserror(&context));
  const bool ok = sent > 0 && expectedWkc > 0 && wkc >= expectedWkc;
  if (!ok) {
    LOG(warning) << "exchangeProcessData: sent=" << sent << " expectedWkc=" << expectedWkc
                 << " wkc=" << wkc << " outputsWKC=" << group.outputsWKC
                 << " inputsWKC=" << group.inputsWKC;
  }
  return ok;
}

bool EthercatMasterWithThread::allSlavesOperational() {
  ecx_readstate(&context);
  for (int i = 1; i <= context.slavecount; ++i) {
    // Slaves without process data (e.g. a mailbox-only gripper controller)
    // cannot transition to OP, so they are not relevant for motion status.
    if (context.slavelist[i].Obits == 0 && context.slavelist[i].Ibits == 0)
      continue;
    if (context.slavelist[i].state != EC_STATE_OPERATIONAL) {
      LOG(warning) << "Slave " << i << " not OP, state=" << context.slavelist[i].state;
      return false;
    }
  }
  return true;
}

bool EthercatMasterWithThread::recoverEthercat() {
  using namespace std::chrono;
  ecx_readstate(&context);
  for (int i = 1; i <= context.slavecount && !stopThread.load(); ++i) {
    auto& slave = context.slavelist[i];
    if (slave.state == EC_STATE_OPERATIONAL)
      continue;

    if (slave.state == EC_STATE_NONE) {
      if (ecx_recover_slave(&context, i, EC_TIMEOUTRET) <= 0)
        continue;
      ecx_statecheck(&context, i, EC_STATE_OPERATIONAL, EC_TIMEOUTRET);
    }

    if (slave.state == (EC_STATE_SAFE_OP | EC_STATE_ERROR)) {
      slave.state = EC_STATE_SAFE_OP | EC_STATE_ACK;
      ecx_writestate(&context, i);
      ecx_statecheck(&context, i, EC_STATE_SAFE_OP, EC_TIMEOUTRET);
    } else if (slave.state != EC_STATE_SAFE_OP && slave.state != EC_STATE_OPERATIONAL) {
      slave.state = ecx_reconfig_slave(&context, i, EC_TIMEOUTRET);
    }

    if (slave.state == EC_STATE_SAFE_OP) {
      exchangeProcessData();
      slave.state = EC_STATE_OPERATIONAL;
      ecx_writestate(&context, i);
    }
  }

  // Feed stopped outputs while the slaves transition to OP. Require three
  // complete exchanges in OP before publishing new input or accepting commands.
  constexpr int requiredGoodCycles = 3;
  const auto deadline = steady_clock::now() + microseconds{EC_TIMEOUTSTATE};
  const auto period = microseconds{timeTillNextEthercatUpdate};
  int goodCycles = 0;
  while (!stopThread.load()) {
    const auto cycleStart = steady_clock::now();
    const bool complete = exchangeProcessData();
    if (complete && allSlavesOperational()) {
      if (++goodCycles == requiredGoodCycles)
        return true;
    } else {
      goodCycles = 0;
      // Failed PDO exchange can also mean a slave is still in SAFE_OP.
      // Stop this probe early if the EtherCAT chain itself is incomplete.
      if (!complete && ecx_readstate(&context) == EC_STATE_NONE)
        return false;
    }
    if (steady_clock::now() >= deadline)
      return false;

    std::unique_lock<std::mutex> lock(commandMutex);
    retryWakeup.wait_until(lock, std::min(cycleStart + period, deadline),
                           [this] { return stopThread.load(); });
  }
  return false;
}

void EthercatMasterWithThread::updateSensorActorValues() {
  using namespace std::chrono;
  using Clock = steady_clock;
  constexpr auto initialRetryDelay = milliseconds{250};
  constexpr auto maxRetryDelay = milliseconds{2000};
  constexpr auto stateCheckInterval = milliseconds{100};
  const auto period = microseconds{timeTillNextEthercatUpdate};
  const auto errorLimit = std::max(1L, maxCommunicationErrors);
  auto nextCycle = Clock::now();
  auto nextStateCheck = nextCycle + stateCheckInterval;
  auto retryDelay = milliseconds::zero();
  long consecutiveFailures = 0;
  YouBotSlaveMailboxMsg mailbox;
  SlaveMessageOutput trajectoryOutput;

  while (!stopThread.load()) {
    std::unique_lock<std::mutex> lock(commandMutex);
    if (retryWakeup.wait_until(lock, nextCycle, [this] { return stopThread.load(); }))
      break;
    const auto cycleStart = Clock::now();
    nextCycle = cycleStart + period;

    if (retryDelay != milliseconds::zero()) {
      lock.unlock();
      const bool recovered = recoverEthercat();
      lock.lock();
      if (!recovered) {
        retryDelay = std::min(retryDelay * 2, maxRetryDelay);
        nextCycle = Clock::now() + retryDelay;
        continue;
      }
      retryDelay = milliseconds::zero();
      consecutiveFailures = 0;
      nextStateCheck = Clock::now() + stateCheckInterval;
      LOG(info) << "EtherCAT exchange restored. Motion is disabled.";
    } else {
      const bool complete = exchangeProcessData();
      bool operational = true;
      if (complete && cycleStart >= nextStateCheck) {
        operational = allSlavesOperational();
        nextStateCheck = cycleStart + stateCheckInterval;
      }

      if (!complete || !operational) {
        if (ethercatConnectionEstablished.exchange(false)) {
          blockMotion();
          LOG(warning) << "Incomplete EtherCAT exchange. Motion is disabled.";
        }
        if (++consecutiveFailures >= errorLimit || !operational) {
          LOG(warning) << "EtherCAT recovery scheduled";
          retryDelay = initialRetryDelay;
          nextCycle = Clock::now() + retryDelay;
        }
        continue;
      }

      if (consecutiveFailures != 0) {
        // Require the same checks after a brief interruption as after a retry.
        retryDelay = initialRetryDelay;
        continue;
      }
    }

    if (automaticReceiveOn || !ethercatConnectionEstablished.load()) {
      for (unsigned int i = 0; i < nrOfSlaves; ++i)
        slaveMessages[i].stctInput.Set(*ethercatInputBufferVector[i]);
    }
    ethercatConnectionEstablished.store(true);

    if (motionEnabled) {
      std::lock_guard<std::mutex> limitLock(jointLimitMonitorVectorMutex);
      for (unsigned int i = 0; i < nrOfSlaves; ++i) {
        auto& output = *ethercatOutputBufferVector[i];
        if (automaticSendOn)
          slaveMessages[i].stctOutput.Get(output);
        if (auto* monitor = jointLimitMonitors[i]) {
          monitor->checkLimitsProcessData(*ethercatInputBufferVector[i], output);
          slaveMessages[i].stctOutput.Set(output);
        }
      }
    }

    for (unsigned int i = 0; i < nrOfSlaves; ++i) {
      if (discardMailboxReply[i] || outstandingMailboxMsgFlag[i] || pendingMailboxMsgsReply[i])
        mailboxMessages[i].slaveNumber.Get(mailbox.slaveNumber);
      if (discardMailboxReply[i]) {
        // A request already sent before the fault may still have a reply.
        detail::receiveTmclMailbox(context, mailbox, 0);
        discardMailboxReply[i] = false;
      }
      if (outstandingMailboxMsgFlag[i]) {
        mailboxMessages[i].stctOutput.Get(mailbox.stctOutput);
        pendingMailboxMsgsReply[i] = sendMailboxMessage(mailbox);
        outstandingMailboxMsgFlag[i] = false;
        discardMailboxReply[i] = !pendingMailboxMsgsReply[i];
      }
      if (pendingMailboxMsgsReply[i] && receiveMailboxMessage(mailbox)) {
        mailboxMessages[i].stctInput.Set(mailbox.stctInput);
        newInputMailboxMsgFlag[i] = true;
        pendingMailboxMsgsReply[i] = false;
      }
    }

    if (motionEnabled) {
      std::lock_guard<std::mutex> trajectoryLock(trajectoryControllerVectorMutex);
      for (unsigned int i = 0; i < nrOfSlaves; ++i) {
        auto* controller = trajectoryControllers[i];
        if (controller && controller->updateTrajectoryController(*ethercatInputBufferVector[i], trajectoryOutput)) {
          *ethercatOutputBufferVector[i] = trajectoryOutput;
          slaveMessages[i].stctOutput.Set(trajectoryOutput);
        }
      }
    }

    lock.unlock();
    for (unsigned int i = 0; i < nrOfSlaves; ++i) {
      std::lock_guard<std::mutex> traceLock(dataTracesMutex);
      if (dataTraces[i])
        static_cast<DataTrace*>(dataTraces[i])->updateTrace();
    }
  }
}

void EthercatMasterWithThread::parseYouBotErrorFlags(const YouBotSlaveMsg& messageBuffer) {
  // Bouml preserved body begin 000A9E71
    std::stringstream errorMessageStream;
    errorMessageStream << " ";
    std::string errorMessage;
    errorMessage = errorMessageStream.str();


    if (messageBuffer.stctInput.errorFlags & OVER_CURRENT) {
      LOG(error) << errorMessage << "got over current";
      //    throw JointErrorException(errorMessage + "got over current");
    }

    if (messageBuffer.stctInput.errorFlags & UNDER_VOLTAGE) {
      LOG(error) << errorMessage << "got under voltage";
      //    throw JointErrorException(errorMessage + "got under voltage");
    }

    if (messageBuffer.stctInput.errorFlags & OVER_VOLTAGE) {
      LOG(error) << errorMessage << "got over voltage";
      //   throw JointErrorException(errorMessage + "got over voltage");
    }

    if (messageBuffer.stctInput.errorFlags & OVER_TEMPERATURE) {
      LOG(error) << errorMessage << "got over temperature";
      //   throw JointErrorException(errorMessage + "got over temperature");
    }

    if (messageBuffer.stctInput.errorFlags & MOTOR_HALTED) {
      //   LOG(info) << errorMessage << "is halted";
      //   throw JointErrorException(errorMessage + "is halted");
    }

    if (messageBuffer.stctInput.errorFlags & HALL_SENSOR_ERROR) {
      LOG(error) << errorMessage << "got hall sensor problem";
      //   throw JointErrorException(errorMessage + "got hall sensor problem");
    }

    //    if (messageBuffer.stctInput.errorFlags & ENCODER_ERROR) {
    //      LOG(error) << errorMessage << "got encoder problem";
    //      //   throw JointErrorException(errorMessage + "got encoder problem");
    //    }
    //
    //     if (messageBuffer.stctInput.errorFlags & INITIALIZATION_ERROR) {
    //      LOG(error) << errorMessage << "got inizialization problem";
    //      //   throw JointErrorException(errorMessage + "got motor winding problem");
    //    }

//    if (messageBuffer.stctInput.errorFlags & PWM_MODE_ACTIVE) {
    //  LOG(error) << errorMessage << "has PWM mode active";
      //   throw JointErrorException(errorMessage + "the cycle time is violated");
//    }

    if (messageBuffer.stctInput.errorFlags & VELOCITY_MODE) {
      //   LOG(info) << errorMessage << "has velocity mode active";
      //   throw JointErrorException(errorMessage + "need to initialize the sinus commutation");
    }

    if (messageBuffer.stctInput.errorFlags & POSITION_MODE) {
      //   LOG(info) << errorMessage << "has position mode active";
      //   throw JointErrorException(errorMessage + "need to initialize the sinus commutation");
    }

    if (messageBuffer.stctInput.errorFlags & TORQUE_MODE) {
      //   LOG(info) << errorMessage << "has torque mode active";
      //   throw JointErrorException(errorMessage + "need to initialize the sinus commutation");
    }

    //    if (messageBuffer.stctInput.errorFlags & EMERGENCY_STOP) {
    //      LOG(info) << errorMessage << "has emergency stop active";
    //      //   throw JointErrorException(errorMessage + "need to initialize the sinus commutation");
    //    }
    //
    //    if (messageBuffer.stctInput.errorFlags & FREERUNNING) {
    //   //   LOG(info) << errorMessage << "has freerunning active";
    //      //   throw JointErrorException(errorMessage + "need to initialize the sinus commutation");
    //    }

    if (messageBuffer.stctInput.errorFlags & POSITION_REACHED) {
      //    LOG(info) << errorMessage << "has position reached";
      //   throw JointErrorException(errorMessage + "need to initialize the sinus commutation");
    }

    if (messageBuffer.stctInput.errorFlags & INITIALIZED) {
      //  LOG(info) << errorMessage << "is initialized";
      //   throw JointErrorException(errorMessage + "need to initialize the sinus commutation");
    }

    if (messageBuffer.stctInput.errorFlags & TIMEOUT) {
      LOG(error) << errorMessage << "has a timeout";
      //   throw JointErrorException(errorMessage + "need to initialize the sinus commutation");
    }

    if (messageBuffer.stctInput.errorFlags & I2T_EXCEEDED) {
      LOG(error) << errorMessage << "exceeded I2t";
      //   throw JointErrorException(errorMessage + "need to initialize the sinus commutation");
    }

  // Bouml preserved body end 000A9E71
}

std::string EthercatMasterWithThread::configFileName;

std::string EthercatMasterWithThread::configFilepath;


} // namespace youbot
