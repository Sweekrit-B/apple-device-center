#pragma once
#include "IBluetoothConnector.h" // Include the IBluetoothConnector header file for using the IBluetoothConnector interface
#include <memory>
#include <atomic>

namespace apple::transport {
    std::unique_ptr<IBluetoothConnector> createLinuxL2CAPConnector(); // Factory function to create a unique pointer to a LinuxL2CAPConnector instance
}