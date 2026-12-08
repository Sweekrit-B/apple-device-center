#include "IBluetoothConnector.h" // Include the IBluetoothConnector header file for using the IBluetoothConnector interface

namespace apple::transport {
    BluetoothConnectorTransport::BluetoothConnectorTransport(std::unique_ptr<IBluetoothConnector> connector) {
        _ownedconnector = std::move(connector); // Move the unique pointer to the owned connector
        _connector = _ownedconnector.get(); // Get the raw pointer from the unique pointer
    } // This is the constructor for the BluetoothConnectorTransport class

    BluetoothConnectorTransport::BluetoothConnectorTransport(IBluetoothConnector* connector) {
        _connector = connector; // Assign the raw pointer to the connector
    } // This is another constructor for the BluetoothConnectorTransport class

    BluetoothConnectorTransport::~BluetoothConnectorTransport() = default; // Default destructor for the BluetoothConnectorTransport class

    // Next we need to implement the pure virtual functions that will delegate the calls

    void BluetoothConnectorTransport::connect(const DeviceAddress& address) {
        _connector->connect(address); // Delegate the connect call to the underlying connector
    };

    void BluetoothConnectorTransport::disconnect() noexcept {
        _connector->disconnect(); // Delegate the disconnect call to the underlying connector
    };

    void BluetoothConnectorTransport::cancelPending() noexcept {
        _connector->cancelPending(); // Delegate the cancelPending call to the underlying connector
    };

    [[nodiscard]] bool BluetoothConnectorTransport::isConnected() const noexcept {
        return _connector->isConnected(); // Delegate the isConnected call to the underlying connector
    };

    size_t BluetoothConnectorTransport::send(std::span<const std::byte> data) {
        return _connector->send(data); // Delegate the send call to the underlying connector
    };

    size_t BluetoothConnectorTransport::receive(std::span<std::byte> data) {
        return _connector->receive(data); // Delegate the receive call to the underlying connector
    };

    [[nodiscard]] IBluetoothConnector* BluetoothConnectorTransport::connector() const noexcept {
        return _connector; // Return the raw pointer to the underlying connector
    };

    BluetoothConnectorDiscovery::BluetoothConnectorDiscovery(std::unique_ptr<IBluetoothConnector> connector) {
        _ownedconnector = std::move(connector); // Move the unique pointer to the owned connector
        _connector = _ownedconnector.get(); // Get the raw pointer from the unique pointer
    } // This is the constructor for the BluetoothConnectorDiscovery class

    BluetoothConnectorDiscovery::BluetoothConnectorDiscovery(IBluetoothConnector* connector) {
        _connector = connector; // Assign the raw pointer to the connector
    } // This is another constructor for the BluetoothConnectorDiscovery class

    BluetoothConnectorDiscovery::~BluetoothConnectorDiscovery() = default; // Default destructor for the BluetoothConnectorDiscovery class

    std::vector<DiscoveredDevice> BluetoothConnectorDiscovery::discover() {
        return _connector->discover(); // Delegate the discover call to the underlying connector
    };
}