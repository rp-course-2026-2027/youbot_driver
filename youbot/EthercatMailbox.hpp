#pragma once

#include <soem/soem.h>

#include "youbot/YouBotSlaveMailboxMsg.hpp"

namespace youbot::detail {

void fixupMailboxSizes(ecx_contextt& context);
bool sendTmclMailbox(ecx_contextt& context, const YouBotSlaveMailboxMsg& message, int timeout);
bool receiveTmclMailbox(ecx_contextt& context, YouBotSlaveMailboxMsg& message, int timeout);

} // namespace youbot::detail
