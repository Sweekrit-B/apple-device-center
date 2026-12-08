#pragma once

#include "DiscoveredDevice.h" // Include the DiscoveredDevice header file for using the DiscoveredDevice class
#include <vector>

namespace apple::transport {
    class IDeviceDiscovery {
        public:
            virtual ~IDeviceDiscovery() = default; // Virtual destructor
            virtual std::vector<DiscoveredDevice> discover() = 0; // Pure virtual function to discover devices, returning a vector of DiscoveredDevice objects
    };
}