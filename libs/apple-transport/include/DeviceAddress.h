#pragma once

#include <compare> // Allows for the use of the spaceship operator (<=>) for string comparison
#include <string> // Allows for the use of std::string for string manipulation
#include <string_view> // Allows for the use of std::string_view for efficient string handling without copying

// Defining a namespace encapsulates the code to prevent future collisions
namespace apple::transport { 
    class DeviceAddress {
        public:
            DeviceAddress() = default; // Default constructor for DeviceAddress class
            /* implicit */ DeviceAddress(std::string address): _address(std::move(address)) {} // Constructor that initializes the address member variable with a given string
            /* implicit */ DeviceAddress(std::string_view address): _address(address) {} // Constructor that initializes the address member variable with a given string_view
            /* implicit */ DeviceAddress(const char* address): _address(address ? address : "") {} // Constructor that initializes the address member variable with a given C-style string, handling null pointers

            [[nodiscard]] const std::string& address() const { return _address; } // Getter method to retrieve the device address
            [[nodiscard]] bool empty() const noexcept { return _address.empty(); } // Method to check if the device address is empty, marked noexcept for performance

            auto operator<=>(const DeviceAddress&) const = default; // Default spaceship operator for comparing DeviceAddress objects
            bool operator==(const DeviceAddress&) const = default; // Default equality operator for comparing DeviceAddress objects

        private:
            std::string _address; // Member variable to hold the device address as a string
    };
} // namespace apple::transport