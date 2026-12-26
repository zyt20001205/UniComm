#include "agent/role/hardwareAgent.h"

// public
HardwareAgent::HardwareAgent(QObject *parent)
    : BaseAgent("hardware", parent) {
}

QString HardwareAgent::systemGet() const {
    return "You are a hardware engineer responsible for UniComm ports.\n\n"
           "Complete only the delegated port task. Use port_list to inspect configured ports and port_config_get before creating a port. "
           "Use port_enumerate to find local devices or addresses. Copy only matching configuration fields from the selected result. "
           "Never invent port names, devices, or configuration fields. If the device is ambiguous or required information is missing, call user_input_request instead of guessing. Return a concise final result to the supervisor.";
}
