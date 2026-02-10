#ifndef MESSAGE_TYPES_H
#define MESSAGE_TYPES_H

#include <stdint.h>
#include <cstddef>

// Protocol version for compatibility checking
#define PROTOCOL_VERSION 1

// Message Types
enum MessageType : uint8_t {
    MSG_DISCOVER = 0x01,      // Broadcast to find players
    MSG_OFFER = 0x02,         // Offer to pair with specific player
    MSG_ACCEPT = 0x03,        // Accept pairing offer
    MSG_READY = 0x04,         // Player ready to start
    MSG_TARGET = 0x05,        // New target angle
    MSG_HIT = 0x06,          // Player hit target
    MSG_HEARTBEAT = 0x07,     // Keep connection alive
    MSG_DISCONNECT = 0x08,    // Clean disconnect
    MSG_SYNC = 0x09          // Full state sync
};

// Game States
enum GameState : uint8_t {
    STATE_IDLE,           // Not connected
    STATE_DISCOVERING,    // Looking for players
    STATE_CONNECTING,     // Establishing connection
    STATE_CONNECTED,      // Connected, waiting to start
    STATE_PLAYING,        // Active game
    STATE_ROUND_END      // Round finished
};

// Connection States
enum ConnectionState : uint8_t {
    CONN_NONE,
    CONN_DISCOVERING,
    CONN_OFFERED,
    CONN_ACCEPTED,
    CONN_ESTABLISHED
};

// Packed message structure (minimize size for LoRa)
#pragma pack(push, 1)
struct GameMessage {
    uint8_t version;      // Protocol version
    uint8_t type;         // Message type
    uint8_t playerId;     // Sender ID
    uint8_t sequence;     // Message sequence number
    
    union {
        // Discovery/pairing
        struct {
            uint8_t targetId;  // For directed messages
        } pair;
        
        // Game data
        struct {
            uint16_t angle;    // Target angle (0-3600 = 0-360 degrees * 10)
            uint16_t roundId;
        } target;
        
        struct {
            uint16_t angle;    // Hit angle
            uint16_t time;     // Time to hit (ms / 10)
            uint16_t roundId;
        } hit;
        
        // State sync
        struct {
            uint8_t state;
            uint16_t score1;
            uint16_t score2;
        } sync;
        
        // Raw data for future use
        uint8_t data[8];
    };
    
    uint8_t checksum;     // Simple checksum
};
#pragma pack(pop)

// Player information
struct PlayerInfo {
    uint8_t id;
    uint16_t score;
    uint32_t lastSeen;
    uint8_t lastSequence;
    ConnectionState connState;
};

// Calculate checksum for message
inline uint8_t calculateChecksum(const GameMessage& msg) {
    const uint8_t* data = (const uint8_t*)&msg;
    uint8_t sum = 0;
    for (size_t i = 0; i < sizeof(GameMessage) - 1; i++) {
        sum += data[i];
    }
    return ~sum;
}

// Verify message checksum
inline bool verifyChecksum(const GameMessage& msg) {
    return calculateChecksum(msg) == msg.checksum;
}

#endif // MESSAGE_TYPES_H 