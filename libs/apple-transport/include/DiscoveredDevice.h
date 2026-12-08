#pragma once
#include <optional>

#include "DeviceAddress.h" // Include the DeviceAddress header file for using the DeviceAddress class
#include <string>

namespace apple::transport {
    struct DiscoveredDevice {
        std::string name;
        DeviceAddress address;
        std::optional<bool> paired;
        std::optional<bool> connected;

        bool operator==(const DiscoveredDevice& other) const = default; // Default equality operator for comparing DiscoveredDevice objects
    };
} // namespace apple::transport