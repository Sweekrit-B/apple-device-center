#include "IBluetoothConnector.h" // Include the IBluetoothConnector header file for using the IBluetoothConnector interface
#include <bluetooth/bluetooth.h> // Include the Bluetooth header file for using Bluetooth-related functions and structures
#include <bluetooth/l2cap.h> // Include the L2CAP header file for using L2CAP-related functions and structures
#include <sys/socket.h> // Include the socket header file for using socket-related functions and structures
#include <unistd.h> // Include the unistd header file for using POSIX operating system API functions
#include <print> // Include the print header file for using the std::println function for printing messages to the console
#include <iostream> // Include the iostream header file for using input/output stream objects
#include <fcntl.h> // Include the fcntl header file for using file control options and functions
#include <poll.h> // Include the poll header file for using the poll function to monitor multiple file descriptors
#include <cerrno> // Include the cerrno header file for using the errno variable to check error codes
#include <sys/eventfd.h> // Include the eventfd header file for using event file descriptors
#include <cstdint> // Include the cstdint header file for using fixed-width integer types
#include <atomic> // Include the atomic header file for using atomic operations and types

namespace apple::transport {
    class LinuxL2CAPConnector final : public IBluetoothConnector {
        public:

            LinuxL2CAPConnector(): _cancelFd(eventfd(0, EFD_NONBLOCK | EFD_CLOEXEC)) { // Constructor that initializes the cancel file descriptor for event notification
                if (_cancelFd < 0) { // Check if the eventfd creation failed
                    throw L2CAPException(L2CAPError::L2CAPSocketCreationFailed); // Throw an exception if eventfd creation fails
                }
            }

            ~LinuxL2CAPConnector() override {
                disconnect();
                close(_cancelFd); // Close the cancel file descriptor to release resources
            } // Destructor that ensures disconnection when the object is destroyed

            static constexpr int ConnectTimoutMs = 10'000; // Timeout for the connect operation in milliseconds (10 seconds)

            void connect(const DeviceAddress& address) override {
                uint64_t drained;
                while (read(_cancelFd, &drained, sizeof(drained)) > 0) {} // Drain the cancel event file descriptor to clear any pending events

                std::println("AACP connecting to device: {}", address.address()); // Print a message indicating the device address being connected to

                // Step 1: Create a Bluetooth L2CAP socket
                _fd = socket(AF_BLUETOOTH, SOCK_SEQPACKET, BTPROTO_L2CAP); // Create a Bluetooth L2CAP socket
                if (_fd < 0) {
                    throw L2CAPException(L2CAPError::L2CAPSocketCreationFailed); // Throw an exception if socket creation fails
                }
                
                // Step 2: Set up the sockaddr_l2 structure with the device address and PSM
                sockaddr_l2 addr{}; // Create a sockaddr_l2 structure to hold the address information
                addr.l2_family = AF_BLUETOOTH; // Set the address family to Bluetooth
                addr.l2_psm = htobs(0x1001); // Set the PSM (Protocol/Service Multiplexer) to 0x1001, converting to Bluetooth byte order
                str2ba(address.address().c_str(), &addr.l2_bdaddr); // Convert the string representation of the Bluetooth address to a bdaddr_t structure
                
                // Step 3: Attempt to connect without blocking
                int flags = fcntl(_fd, F_GETFL, 0); // Get the current file status flags for the socket
                fcntl(_fd, F_SETFL, flags | O_NONBLOCK); // Set the socket to non-blocking mode

                if (::connect(_fd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0 && errno != EINPROGRESS) {
                    disconnect(); // Disconnect if the connect operation fails immediately
                    throw L2CAPException(L2CAPError::L2CAPSocketConnectionFailed); // Throw an exception if socket connection fails
                }

                pollfd pdfs[2] = {
                    {_fd, POLLOUT, 0}, // Monitor the socket for write readiness
                    {_cancelFd, POLLIN, 0} // Monitor the cancel file descriptor for read readiness
                };
                int ready = poll(pdfs, 2, ConnectTimoutMs); // Poll the socket and cancel file descriptor for events with the specified timeout duration
                if (ready <= 0) {
                    disconnect(); // Disconnect if the poll operation times out or fails
                    throw L2CAPException(L2CAPError::L2CAPSocketTimedOut); // Throw an exception if the socket connection times out
                }
                if (pdfs[1].revents & POLLIN) { // Check if the cancel file descriptor has a read event
                    disconnect(); // Disconnect if a cancel event is detected
                    throw L2CAPException(L2CAPError::L2CAPSocketConnectionFailed); // Throw an exception indicating that the connection was canceled
                }

                int err = 0; // Variable to hold the error status
                socklen_t errlen = sizeof(err); // Variable to hold the length of the error
                if (getsockopt(_fd, SOL_SOCKET, SO_ERROR, &err, &errlen) < 0 || err != 0) {
                    disconnect(); // Disconnect if there is an error in the socket options or if the error status is non-zero
                    throw L2CAPException(L2CAPError::L2CAPSocketConnectionFailed); // Throw an exception if socket connection fails due to an error
                }

                fcntl(_fd, F_SETFL, flags); // Restore the original file status flags for the socket

                // Step 4: Connection successful, the socket is now connected to the device
                std::println("AACP connected to device: {}", address.address()); // Print a message indicating successful connection to the device
            }

            void disconnect() noexcept override {
                if (_fd >= 0) { // Check if the socket file descriptor is valid
                    close(_fd); // Close the socket to disconnect from the device
                    _fd = -1; // Reset the file descriptor to indicate no active connection
                    std::println("AACP disconnected"); // Only print when a socket was actually closed
                }
            }

            void cancelPending() noexcept override {
                uint64_t value = 1; // Value to write to the cancel event file descriptor to signal cancellation
                write(_cancelFd, &value, sizeof(value)); // Write to the cancel event file descriptor to signal cancellation of any pending operations
                if (_fd >= 0) { // Check if the socket file descriptor is valid
                    shutdown(_fd, SHUT_RDWR); // Shutdown the socket to cancel any pending operations
                }
                std::println("AACP pending operations canceled"); // Print a message indicating that pending operations have been canceled
            }

            bool isConnected() const noexcept override {
                return _fd >= 0; // Return true if the socket file descriptor is valid, indicating an active connection
            }

            size_t send(std::span<const std::byte> data) override {
                if (_fd < 0) { // Check if the socket file descriptor is valid
                    throw L2CAPException(L2CAPError::L2CAPStreamNotConnected); // Throw an exception if the stream is not connected
                }
                ssize_t bytesSent = ::send(_fd, data.data(), data.size(), 0); // Send data over the socket
                if (bytesSent < 0) { // Check if the send operation failed
                    disconnect(); // Disconnect if the send operation fails
                    throw L2CAPException(L2CAPError::L2CAPSendChannelClosed); // Throw an exception if the send channel is closed
                }
                return static_cast<size_t>(bytesSent); // Return the number of bytes sent
            }

            size_t receive(std::span<std::byte> data) override {
                if (_fd < 0) { // Check if the socket file descriptor is valid
                    throw L2CAPException(L2CAPError::L2CAPStreamNotConnected); // Throw an exception if the stream is not connected
                }
                ssize_t bytesRead = ::recv(_fd, data.data(), data.size(), 0); // Receive data from the socket
                if (bytesRead < 0) { // Check if the receive operation failed
                    disconnect(); // Disconnect if the receive operation fails
                    throw L2CAPException(L2CAPError::L2CAPReadError); // Throw an exception if there was a read error
                }
                if (bytesRead == 0) { // Check if the peer has closed the connection
                    disconnect(); // Disconnect if the peer has closed the connection
                    throw L2CAPException(L2CAPError::L2CAPPeerDisconnected); // Throw an exception if the peer has disconnected
                }
                return static_cast<size_t>(bytesRead); // Return the number of bytes read
            }

            std::vector<DiscoveredDevice> discover() override {
                // Device discovery is not implemented in this connector
                std::println("AACP device discovery is not implemented"); // Print a message indicating that device discovery is not implemented
                return {};
            }

        private:
            std::atomic<int> _fd{-1}; // File descriptor for the L2CAP socket, initialized to -1 indicating no connection
            int _cancelFd{-1}; // File descriptor for the cancel event, initialized to -1 indicating no cancellation
    };

    std::unique_ptr<IBluetoothConnector> createLinuxL2CAPConnector() {
        return std::make_unique<LinuxL2CAPConnector>(); // Create and return a unique pointer to a new LinuxL2CAPConnector instance
    }
}