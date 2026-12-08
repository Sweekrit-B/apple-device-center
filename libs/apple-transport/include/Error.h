#pragma once

#include <stdexcept>
#include <string>
#include <string_view>

namespace apple {
    enum class AppleError {
        DeviceNotFound,
        PairingRemoved,
        ConnectionFailed,
        ConnectionNotFound,
        ConnectionTimedOut,
        NoDeviceFound,
        HandshakeFailed,
        FeatureFlagsNotSupported,
        NotificationFailed,
        ProximityFailed,
        StemPressureFailed,
        DiscoveryFailed,
    };

    enum class L2CAPError {
        L2CAPSocketCreationFailed,
        L2CAPSocketConnectionFailed,
        L2CAPSocketTimedOut,
        L2CAPPeerDisconnected,
        L2CAPSendChannelClosed,
        L2CAPStreamNotConnected,
        L2CAPReadError,
    };

    enum class BluetoothError {
        BluetoothUnavailable,
        BluetoothAdapterNotFound,
    };

    [[nodiscard]] constexpr std::string_view to_string(AppleError error) noexcept {
        switch (error) {
            case AppleError::DeviceNotFound: return "Device not found";
            case AppleError::PairingRemoved: return "Pairing removed";
            case AppleError::ConnectionFailed: return "Connection failed";
            case AppleError::ConnectionNotFound: return "Connection not found";
            case AppleError::ConnectionTimedOut: return "Connection timed out";
            case AppleError::NoDeviceFound: return "No device found";
            case AppleError::HandshakeFailed: return "Handshake failed";
            case AppleError::FeatureFlagsNotSupported: return "Feature flags not supported";
            case AppleError::NotificationFailed: return "Notification failed";
            case AppleError::ProximityFailed: return "Proximity failed";
            case AppleError::StemPressureFailed: return "Stem pressure failed";
            case AppleError::DiscoveryFailed: return "Discovery failed";
        }
        return "Unknown error"; // Fallback for unhandled cases
    }

    [[nodiscard]] constexpr std::string_view to_string(L2CAPError error) noexcept {
        switch (error) {
            case L2CAPError::L2CAPSocketCreationFailed: return "L2CAP socket creation failed";
            case L2CAPError::L2CAPSocketConnectionFailed: return "L2CAP socket connection failed";
            case L2CAPError::L2CAPSocketTimedOut: return "L2CAP socket timed out";
            case L2CAPError::L2CAPPeerDisconnected: return "L2CAP peer disconnected";
            case L2CAPError::L2CAPSendChannelClosed: return "L2CAP send channel closed";
            case L2CAPError::L2CAPStreamNotConnected: return "L2CAP stream not connected";
            case L2CAPError::L2CAPReadError: return "L2CAP read error";
        }
        return "Unknown error"; // Fallback for unhandled cases
    }

    [[nodiscard]] constexpr std::string_view to_string(BluetoothError error) noexcept {
        switch (error) {
            case BluetoothError::BluetoothUnavailable: return "Bluetooth unavailable";
            case BluetoothError::BluetoothAdapterNotFound: return "Bluetooth adapter not found";
        }
        return "Unknown error"; // Fallback for unhandled cases
    }

    // One exception type per error enum, so each carries its own error code.
    template <typename Error>
    class BasicException : public std::runtime_error {
        public:
            explicit BasicException(Error error, const std::string& message) : std::runtime_error(message), _error(error) {}
            explicit BasicException(Error error) : std::runtime_error(std::string(to_string(error))), _error(error) {}

            [[nodiscard]] Error error() const noexcept { return _error; }

        private:
            Error _error;
    };

    using AppleException = BasicException<AppleError>;
    using L2CAPException = BasicException<L2CAPError>;
    using BluetoothException = BasicException<BluetoothError>;
} // namespace apple