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
#include "youbot/EthercatMasterWithoutThread.hpp"

namespace youbot {

EthercatMasterWithoutThread::EthercatMasterWithoutThread(const std::string& configFile, const std::string& configFilePath) {
  // Bouml preserved body begin 000D1AF1

		this->ethercatConnectionEstablished = false;
    ethernetDevice = "eth0";
    mailboxTimeout = 4000; //micro sec
    ethercatTimeout = 500; //micro sec
    configfile = NULL;
    this->configFileName = configFile;
    this->configFilepath = configFilePath;

    //read ethercat parameters form config file
    configfile = new ConfigFile(this->configFileName, this->configFilepath);

    // configfile.setSection("EtherCAT");
    configfile->readInto(ethernetDevice, "EtherCAT", "EthernetDevice");
    configfile->readInto(ethercatTimeout, "EtherCAT", "EtherCATTimeout_[usec]");
    configfile->readInto(mailboxTimeout, "EtherCAT", "MailboxTimeout_[usec]");

    try {
      this->initializeEthercat();
    } catch (...) {
      this->closeEthercat();
      delete configfile;
      throw;
    }

  // Bouml preserved body end 000D1AF1
}

EthercatMasterWithoutThread::~EthercatMasterWithoutThread() {
  // Bouml preserved body begin 000D1BF1
    this->closeEthercat();
    if (configfile != NULL)
      delete configfile;
  // Bouml preserved body end 000D1BF1
}

bool EthercatMasterWithoutThread::isThreadActive() {
  // Bouml preserved body begin 000E6B71
  return false;
  // Bouml preserved body end 000E6B71
}

///return the quantity of ethercat slave which have an input/output buffer
unsigned int EthercatMasterWithoutThread::getNumberOfSlaves() const {
  // Bouml preserved body begin 000D1D71
    return this->nrOfSlaves;
  // Bouml preserved body end 000D1D71
}

void EthercatMasterWithoutThread::AutomaticSendOn(const bool enableAutomaticSend) {
  // Bouml preserved body begin 000D1DF1
    LOG(trace) << "automatic send is not possible if the EtherCAT master has no thread";

    return;
  // Bouml preserved body end 000D1DF1
}

void EthercatMasterWithoutThread::AutomaticReceiveOn(const bool enableAutomaticReceive) {
  // Bouml preserved body begin 000D1E71
    LOG(trace) << "automatic receive is not possible if the EtherCAT master has no thread";
    return;
  // Bouml preserved body end 000D1E71
}

///provides all ethercat slave informations from the SOEM driver
///@param ethercatSlaveInfos ethercat slave informations
void EthercatMasterWithoutThread::getEthercatDiagnosticInformation(std::vector<ec_slavet>& ethercatSlaveInfos) {
  // Bouml preserved body begin 000D1EF1
    ethercatSlaveInfos = this->ethercatSlaveInfo;
    for (unsigned int i = 0; i < ethercatSlaveInfos.size(); i++) {
      ethercatSlaveInfos[i].inputs = NULL;
      ethercatSlaveInfos[i].outputs = NULL;
    }
  // Bouml preserved body end 000D1EF1
}

///sends ethercat messages to the motor controllers
/// returns a true if everything it OK and returns false if something fail
bool EthercatMasterWithoutThread::sendProcessData() {
  // Bouml preserved body begin 000D2471

    for (unsigned int i = 0; i < processDataBuffer.size(); i++) {
      //fill output buffer (send data)
      *(ethercatOutputBufferVector[i]) = (processDataBuffer[i]).stctOutput;
    }

    //send data to ethercat
    if (ecx_send_processdata(&context) == 0) {
      return false;
    }
    
    return true;

  // Bouml preserved body end 000D2471
}

/// receives ethercat messages from the motor controllers
/// returns a true if everything it OK and returns false if something fail
bool EthercatMasterWithoutThread::receiveProcessData() {
  // Bouml preserved body begin 000D5D71

    //receive data from ethercat
    if (ecx_receive_processdata(&context, this->ethercatTimeout) <= 0) {
      return false;
    }

    for (unsigned int i = 0; i < processDataBuffer.size(); i++) {
      //fill input buffer (receive data)
      (processDataBuffer[i]).stctInput = *(ethercatInputBufferVector[i]);
    }

    return true;

  // Bouml preserved body end 000D5D71
}

/// checks if an error has occurred in the soem driver
/// returns a true if an error has occurred
bool EthercatMasterWithoutThread::isErrorInSoemDriver() {
  // Bouml preserved body begin 000D5DF1
   
    return ecx_iserror(&context);

  // Bouml preserved body end 000D5DF1
}

bool EthercatMasterWithoutThread::isEtherCATConnectionEstablished() {
  // Bouml preserved body begin 000F77F1
	return this->ethercatConnectionEstablished;
  // Bouml preserved body end 000F77F1
}

void EthercatMasterWithoutThread::registerJointLimitMonitor(JointLimitMonitor* object, const unsigned int JointNumber) {
  // Bouml preserved body begin 000FB0F1

  // Bouml preserved body end 000FB0F1
}

///establishes the ethercat connection
void EthercatMasterWithoutThread::initializeEthercat() {
  // Bouml preserved body begin 000D1F71

    /* initialise SOEM, bind socket to ifname */
    socketOpen = true;
    if (ecx_init(&context, ethernetDevice.c_str()) > 0) {
      LOG(info) << "Initializing EtherCAT on " << ethernetDevice << " without communication thread";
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
    YouBotSlaveMsg emptySlaveMsg;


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
        processDataBuffer.push_back(emptySlaveMsg);
        ethercatOutputBufferVector.push_back((SlaveMessageOutput*) (context.slavelist[cnt].outputs));
        ethercatInputBufferVector.push_back((SlaveMessageInput*) (context.slavelist[cnt].inputs));
        YouBotSlaveMailboxMsg emptyMailboxSlaveMsg(cnt);
        firstMailboxBufferVector.push_back(emptyMailboxSlaveMsg);
      }
    }


    if (nrOfSlaves == 0) {
      throw std::runtime_error("No EtherCAT slave could be found");
    }
    LOG(info) << nrOfSlaves << " EtherCAT slaves found";

    LOG(trace) << "Request operational state for all EtherCAT slaves";
    // Send initial process data before requesting OP.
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
    this->ethercatConnectionEstablished = true;


    return;
  // Bouml preserved body end 000D1F71
}

///closes the ethercat connection
bool EthercatMasterWithoutThread::closeEthercat() {
  // Bouml preserved body begin 000D2071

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
  // Bouml preserved body end 000D2071
}

///stores a ethercat message to the buffer
///@param msgBuffer ethercat message
///@param jointNumber joint number of the sender joint
void EthercatMasterWithoutThread::setMsgBuffer(const YouBotSlaveMsg& msgBuffer, const unsigned int jointNumber) {
  // Bouml preserved body begin 000D20F1

    processDataBuffer[jointNumber - 1].stctOutput = msgBuffer.stctOutput;

  // Bouml preserved body end 000D20F1
}

///get a ethercat message form the buffer
///@param msgBuffer ethercat message
///@param jointNumber joint number of the receiver joint
void EthercatMasterWithoutThread::getMsgBuffer(const unsigned int jointNumber, YouBotSlaveMsg& returnMsg) {
  // Bouml preserved body begin 000D2171
  
    returnMsg = processDataBuffer[jointNumber - 1];
    
  // Bouml preserved body end 000D2171
}

///stores a mailbox message in a buffer which will be sent to the motor controllers
///@param msgBuffer ethercat mailbox message
///@param jointNumber joint number of the sender joint
void EthercatMasterWithoutThread::setMailboxMsgBuffer(const YouBotSlaveMailboxMsg& msgBuffer, const unsigned int jointNumber) {
  // Bouml preserved body begin 000D21F1
  
    firstMailboxBufferVector[jointNumber - 1].stctOutput = msgBuffer.stctOutput;
    sendMailboxMessage(firstMailboxBufferVector[jointNumber - 1]);
    return;
  // Bouml preserved body end 000D21F1
}

///gets a mailbox message form the buffer which came form the motor controllers
///@param msgBuffer ethercat mailbox message
///@param jointNumber joint number of the receiver joint
bool EthercatMasterWithoutThread::getMailboxMsgBuffer(YouBotSlaveMailboxMsg& mailboxMsg, const unsigned int jointNumber) {
  // Bouml preserved body begin 000D2271
    bool returnvalue = receiveMailboxMessage(firstMailboxBufferVector[jointNumber - 1]);
    mailboxMsg.stctInput = firstMailboxBufferVector[jointNumber - 1].stctInput;
    return returnvalue;
  // Bouml preserved body end 000D2271
}

///sends the mailbox Messages which have been stored in the buffer
///@param mailboxMsg ethercat mailbox message
bool EthercatMasterWithoutThread::sendMailboxMessage(const YouBotSlaveMailboxMsg& mailboxMsg) {
  return detail::sendTmclMailbox(context, mailboxMsg, mailboxTimeout);
}

///receives mailbox messages and stores them in the buffer
///@param mailboxMsg ethercat mailbox message
bool EthercatMasterWithoutThread::receiveMailboxMessage(YouBotSlaveMailboxMsg& mailboxMsg) {
  return detail::receiveTmclMailbox(context, mailboxMsg, mailboxTimeout);
}

void EthercatMasterWithoutThread::parseYouBotErrorFlags(const YouBotSlaveMsg& messageBuffer) {
  // Bouml preserved body begin 000D24F1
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

  // Bouml preserved body end 000D24F1
}

std::string EthercatMasterWithoutThread::configFileName;

std::string EthercatMasterWithoutThread::configFilepath;


} // namespace youbot
