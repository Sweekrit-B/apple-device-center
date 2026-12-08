#include "LinuxL2CAPConnect.h" // Include the LinuxL2CAPConnect header file for using the LinuxL2CAPConnector class
#include <chrono> // Include the chrono header file for using time-related functions and classes
#include <condition_variable> // Include the condition_variable header file for the watchdog's interruptible wait
#include <mutex> // Include the mutex header file for the lock the condition variable needs
#include <print> // Include the print header file for using the std::println function for printing messages to the console
#include <thread> // Include the thread header file for using multithreading and sleep functions
#include <vector> // Include the vector header file for using the std::vector container class

using namespace apple::transport; // Use the apple::transport namespace for convenience
using namespace std::chrono_literals; // Use the std::chrono_literals namespace for convenient time literals

template <size_t N>
void sendBytes(ITransport& transport, const unsigned char (&data)[N]) {
    size_t bytesSent = transport.send(std::as_bytes(std::span(data))); // View the raw bytes as std::byte and send them
    std::println("Sent {} bytes", bytesSent); // Print the number of bytes sent
}

int main(int argc, char** argv) {
    if (argc != 2) { std::println("Usage: {} <device_address>", argv[0]); return 1; } // Check if the correct number of arguments is provided, otherwise print usage and exit

    BluetoothConnectorTransport transport(createLinuxL2CAPConnector()); // Create a BluetoothConnectorTransport instance with a LinuxL2CAPConnector
    transport.connect(argv[1]); // Connect to the device using the provided address

    // Same sequence and delays as the Rust driver (airpods.rs:43-60)
    const unsigned char handshake[] = {0x00,0x00,0x04,0x00,0x01,0x00,0x02,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00};
    const unsigned char featureFlags[] = {0x04,0x00,0x04,0x00, 0x4D,0x00, 0xFF,0x00,0x00,0x00,0x00,0x00,0x00,0x00};
    const unsigned char notifications[] = {0x04,0x00,0x04,0x00, 0x0F,0x00, 0xFF,0xFF,0xFF,0xFF};

    sendBytes(transport, handshake); // Send the handshake data
    std::this_thread::sleep_for(100ms); // Sleep for 100 milliseconds
    sendBytes(transport, featureFlags); // Send the feature flags data
    std::this_thread::sleep_for(100ms); // Sleep for 100 milliseconds
    sendBytes(transport, notifications); // Send the notifications data
    std::this_thread::sleep_for(100ms); // Sleep for 100 milliseconds


    // Watchdog: receive() blocks, so a loop check alone cannot stop it.
    // After ReceiveTimeout, cancelPending() shuts the socket down, which wakes the blocked recv().
    constexpr auto ReceiveTimeout = 15s;
    std::jthread watchdog([&transport, ReceiveTimeout](std::stop_token stop) {
        std::mutex mutex;
        std::unique_lock lock(mutex);
        std::condition_variable_any cv;
        cv.wait_for(lock, stop, ReceiveTimeout, [] { return false; }); // Sleeps until timeout, or until the loop finishes and requests stop
        if (!stop.stop_requested()) {
            std::println("Receive timeout ({}s) reached", ReceiveTimeout.count());
            transport.cancelPending();
        }
    });

    std::vector<std::byte> buffer(4096); // Create a buffer of 4096 bytes to receive data
    size_t offset = 0; // Total bytes received so far
    size_t n = 0; // Bytes received in the latest packet
    try {
        for (offset = 0; offset < 4096; offset += n) {
            n = transport.receive(buffer); // Receive one packet into the buffer
            std::print("Received {} bytes:", n); // Print the packet size
            for (size_t i = 0; i < n; ++i) std::print(" {:02X}", std::to_integer<int>(buffer[i])); // Print only the bytes actually received, in hex
            std::println("");
        }
    } catch (const apple::L2CAPException& e) {
        std::println("Receive stopped: {}", e.what()); // Timeout or AirPods disconnected
    }
    watchdog.request_stop(); // Wake the watchdog early if the byte limit was reached first

    std::println("Disconnecting..."); // Print a message indicating that the transport is disconnecting
    transport.disconnect(); // Disconnect the transport

    std::println("Done."); // Print a message indicating that the program is done
}