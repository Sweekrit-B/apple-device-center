#pragma once

#include "ITransport.h" // Include the ITransport header file for using the ITransport interface
#include "IDeviceDiscovery.h" // Include the IDeviceDiscovery header file for using the IDeviceDiscovery interface
#include "Error.h" // Include the Error header file for using error handling and error types
#include <memory> // Allows for the use of std::unique_ptr
#include <string> // Allows for the use of std::string for string manipulation

namespace apple::transport {
    class IBluetoothConnector {
        public:
            virtual ~IBluetoothConnector() = default; // Virtual destructor for proper cleanup of derived classes
            virtual void connect(const DeviceAddress& address) = 0; // Pure virtual function to connect to a device using its address
            virtual void disconnect() noexcept = 0; // Pure virtual function to disconnect from a device
            virtual void cancelPending() noexcept = 0; // Pure virtual function to cancel any pending operations
            [[nodiscard]] virtual bool isConnected() const noexcept = 0; // Pure virtual function to check if the connector is connected
            virtual size_t send(std::span<const std::byte> data) = 0; // Pure virtual function to send data over the connector
            virtual size_t receive(std::span<std::byte> data) = 0; // Pure virtual function to receive data from the connector
            virtual std::vector<DiscoveredDevice> discover() = 0; // Pure virtual function to discover devices, returning a vector of DiscoveredDevice objects
    };
    
    class BluetoothConnectorTransport: public ITransport {
        public:
            explicit BluetoothConnectorTransport(std::unique_ptr<IBluetoothConnector> connector); // Constructor that takes a unique pointer to an IBluetoothConnector
            explicit BluetoothConnectorTransport(IBluetoothConnector* connector); // Constructor that takes a raw pointer to an IBluetoothConnector
            ~BluetoothConnectorTransport() override; // Destructor

            void connect(const DeviceAddress& address) override; // Connect to a device using its address
            void disconnect() noexcept override; // Disconnect from the device
            void cancelPending() noexcept override; // Cancel any pending operations
            [[nodiscard]] bool isConnected() const noexcept override; // Check if the transport is connected
            size_t send(std::span<const std::byte> data) override; // Send data
            size_t receive(std::span<std::byte> data) override; // Receive data

            [[nodiscard]] IBluetoothConnector* connector() const noexcept; // Get the underlying IBluetoothConnector
        
        private:
            std::unique_ptr<IBluetoothConnector> _ownedconnector; // Unique pointer to the IBluetoothConnector instance
            IBluetoothConnector* _connector{nullptr}; // Raw pointer to the IBluetoothConnector instance
    };

    class BluetoothConnectorDiscovery: public IDeviceDiscovery {
        public:
            explicit BluetoothConnectorDiscovery(std::unique_ptr<IBluetoothConnector> connector); // Constructor that takes a unique pointer to an IBluetoothConnector
            explicit BluetoothConnectorDiscovery(IBluetoothConnector* connector); // Constructor that takes a raw pointer to an IBluetoothConnector
            ~BluetoothConnectorDiscovery() override; // Destructor

            std::vector<DiscoveredDevice> discover() override; // Discover devices and return a vector of DiscoveredDevice objects
        
        private:
            std::unique_ptr<IBluetoothConnector> _ownedconnector; // Unique pointer to the IBluetoothConnector instance
            IBluetoothConnector* _connector{nullptr}; // Raw pointer to the IBluetoothConnector instance
    };
}
