#pragma once

#include "DeviceAddress.h" // Include the DeviceAddress header file for using the DeviceAddress class
#include <cstddef> // Allows for the use of fixed-width integer types like uint8_t
#include <span> // Allows for the use of std::span for representing a view over a contiguous sequence of objects

namespace apple::transport {
    class ITransport {
        public:
            virtual ~ITransport() = default; // Virtual destructor
            virtual void connect(const DeviceAddress& address) = 0; // Pure virtual function to connect to a device using its address
            virtual void disconnect() noexcept = 0; // Pure virtual function to disconnect from a device
            virtual void cancelPending() noexcept {} // Virtual function to cancel any pending operations
            [[nodiscard]] virtual bool isConnected() const noexcept = 0; // Pure virtual function to check if the transport is connected
            virtual size_t send(std::span<const std::byte> data) = 0; // Pure virtual function to send data over the transport
            virtual size_t receive(std::span<std::byte> data) = 0; // Pure virtual function to receive data from the transport
    };
} // namespace apple::transport