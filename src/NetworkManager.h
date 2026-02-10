#ifndef NETWORK_MANAGER_H
#define NETWORK_MANAGER_H

#include "MessageTypes.h"
#include <functional>
#include <RadioLib.h>
#include <SPI.h>

// Forward declaration
class SX1262;

// LoRa Configuration
struct LoRaConfig {
    float frequency = 915.0;        // MHz
    float bandwidth = 125.0;        // kHz
    uint8_t spreadingFactor = 7;    
    uint8_t codingRate = 5;         
    uint8_t syncWord = 0x42;        
    int8_t txPower = 10;            // dBm
};

// Network event callbacks
using MessageCallback = std::function<void(const GameMessage&)>;
using ConnectionCallback = std::function<void(bool connected, uint8_t playerId)>;

class NetworkManager {
public:
    NetworkManager();
    ~NetworkManager();
    
    // Initialize LoRa with configuration
    bool initialize(const LoRaConfig& config = LoRaConfig());
    
    // Connection management
    void startDiscovery();
    void stopDiscovery();
    void disconnect();
    bool isConnected() const { return remotePlayer.connState == CONN_ESTABLISHED; }
    uint8_t getRemotePlayerId() const { return remotePlayer.id; }
    
    // Message handling
    void sendMessage(MessageType type, const void* data = nullptr, size_t dataSize = 0);
    void sendReliableMessage(MessageType type, const void* data = nullptr, size_t dataSize = 0);
    
    // Update loop - call frequently
    void update();
    
    // Callbacks
    void setMessageCallback(MessageCallback cb) { onMessage = cb; }
    void setConnectionCallback(ConnectionCallback cb) { onConnection = cb; }
    
    // Get local player ID
    uint8_t getLocalPlayerId() const { return localPlayerId; }
    
private:
    // Radio instance
    SX1262* radio;
    SPIClass* loraspi;
    
    LoRaConfig config;
    
    // Player information
    uint8_t localPlayerId;
    uint8_t messageSequence;
    PlayerInfo remotePlayer;
    
    // Connection state
    ConnectionState connectionState;
    uint32_t lastDiscoveryTime;
    uint32_t lastHeartbeatTime;
    uint32_t connectionTimeout;
    
    // Reliable messaging
    struct PendingMessage {
        GameMessage msg;
        uint32_t sentTime;
        uint8_t retryCount;
    };
    PendingMessage pendingMessage;
    bool hasPendingMessage;
    
    // Callbacks
    MessageCallback onMessage;
    ConnectionCallback onConnection;
    
    // Internal methods
    void handleIncomingMessage();
    void processMessage(const GameMessage& msg);
    void handleDiscoveryMessage(const GameMessage& msg);
    void handleConnectionMessage(const GameMessage& msg);
    void handleGameMessage(const GameMessage& msg);
    void checkConnectionTimeout();
    void retryPendingMessage();
    
    // LoRa helpers
    bool transmitMessage(const GameMessage& msg);
    void startReceiving();
};

#endif // NETWORK_MANAGER_H 