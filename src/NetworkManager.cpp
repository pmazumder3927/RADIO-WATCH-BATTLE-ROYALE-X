#include "NetworkManager.h"
#include <LilyGoLib.h>
#include <Arduino.h>
#include <RadioLib.h>

// Global flags for interrupt handling
volatile bool loraOperationDone = false;
volatile bool loraTransmitFlag = false;

// Interrupt handler
ICACHE_RAM_ATTR void loraInterruptHandler() {
    loraOperationDone = true;
}

NetworkManager::NetworkManager() 
    : radio(nullptr)
    , loraspi(nullptr)
    , localPlayerId(0)
    , messageSequence(0)
    , remotePlayer{0, 0, 0, 0, CONN_NONE}
    , connectionState(CONN_NONE)
    , lastDiscoveryTime(0)
    , lastHeartbeatTime(0)
    , connectionTimeout(5000)
    , hasPendingMessage(false) {
    
    // Generate random player ID
    randomSeed(analogRead(0) + millis());
    localPlayerId = random(1, 255);
}

NetworkManager::~NetworkManager() {
    disconnect();
    if (radio) {
        delete radio;
    }
    if (loraspi) {
        loraspi->end();
        delete loraspi;
    }
}

bool NetworkManager::initialize(const LoRaConfig& cfg) {
    config = cfg;
    
    Serial.println("Initializing LoRa...");
    
    // Create SPI instance for LoRa
    loraspi = new SPIClass(HSPI);
    loraspi->begin(LORA_SCK, LORA_MISO, LORA_MOSI, LORA_CS);
    
    // Create radio instance
    radio = new SX1262(new Module(LORA_CS, LORA_IRQ, LORA_RST, LORA_BUSY, *loraspi));
    
    // Initialize the radio
    Serial.print("Initializing SX1262... ");
    int state = radio->begin();
    if (state != RADIOLIB_ERR_NONE) {
        Serial.print("Failed, code ");
        Serial.println(state);
        return false;
    }
    Serial.println("Success!");
    
    // Configure LoRa parameters
    if (radio->setFrequency(config.frequency) != RADIOLIB_ERR_NONE) {
        Serial.println("Failed to set frequency!");
        return false;
    }
    
    if (radio->setBandwidth(config.bandwidth) != RADIOLIB_ERR_NONE) {
        Serial.println("Failed to set bandwidth!");
        return false;
    }
    
    if (radio->setSpreadingFactor(config.spreadingFactor) != RADIOLIB_ERR_NONE) {
        Serial.println("Failed to set spreading factor!");
        return false;
    }
    
    if (radio->setCodingRate(config.codingRate) != RADIOLIB_ERR_NONE) {
        Serial.println("Failed to set coding rate!");
        return false;
    }
    
    if (radio->setSyncWord(config.syncWord) != RADIOLIB_ERR_NONE) {
        Serial.println("Failed to set sync word!");
        return false;
    }
    
    if (radio->setOutputPower(config.txPower) != RADIOLIB_ERR_NONE) {
        Serial.println("Failed to set output power!");
        return false;
    }
    
    // Set interrupt handler
    radio->setDio1Action(loraInterruptHandler);
    
    // Start receiving
    startReceiving();
    
    Serial.print("LoRa initialized! Local ID: ");
    Serial.println(localPlayerId);
    
    return true;
}

void NetworkManager::startDiscovery() {
    connectionState = CONN_DISCOVERING;
    remotePlayer = {0, 0, 0, 0, CONN_NONE};
    lastDiscoveryTime = 0;
    Serial.println("Starting discovery...");
}

void NetworkManager::stopDiscovery() {
    connectionState = CONN_NONE;
}

void NetworkManager::disconnect() {
    if (connectionState != CONN_NONE) {
        // Send disconnect message
        sendMessage(MSG_DISCONNECT);
        connectionState = CONN_NONE;
        remotePlayer = {0, 0, 0, 0, CONN_NONE};
        
        if (onConnection) {
            onConnection(false, 0);
        }
    }
}

void NetworkManager::update() {
    // Handle incoming messages
    if (loraOperationDone) {
        handleIncomingMessage();
    }
    
    // State-specific updates
    switch (connectionState) {
        case CONN_DISCOVERING:
            // Send discovery messages periodically
            if (millis() - lastDiscoveryTime > 500) {
                sendMessage(MSG_DISCOVER);
                lastDiscoveryTime = millis();
            }
            break;
            
        case CONN_ESTABLISHED:
            // Send heartbeat
            if (millis() - lastHeartbeatTime > 1000) {
                sendMessage(MSG_HEARTBEAT);
                lastHeartbeatTime = millis();
            }
            
            // Check connection timeout
            checkConnectionTimeout();
            break;
    }
    
    // Retry pending messages
    if (hasPendingMessage) {
        retryPendingMessage();
    }
}

void NetworkManager::sendMessage(MessageType type, const void* data, size_t dataSize) {
    GameMessage msg;
    msg.version = PROTOCOL_VERSION;
    msg.type = type;
    msg.playerId = localPlayerId;
    msg.sequence = messageSequence++;
    
    // Copy data if provided
    if (data && dataSize > 0 && dataSize <= sizeof(msg.data)) {
        memcpy(&msg.data, data, dataSize);
    }
    
    // Calculate checksum
    msg.checksum = calculateChecksum(msg);
    
    // Transmit
    transmitMessage(msg);
}

void NetworkManager::sendReliableMessage(MessageType type, const void* data, size_t dataSize) {
    // Create message
    GameMessage msg;
    msg.version = PROTOCOL_VERSION;
    msg.type = type;
    msg.playerId = localPlayerId;
    msg.sequence = messageSequence++;
    
    if (data && dataSize > 0 && dataSize <= sizeof(msg.data)) {
        memcpy(&msg.data, data, dataSize);
    }
    
    msg.checksum = calculateChecksum(msg);
    
    // Store for retries
    pendingMessage.msg = msg;
    pendingMessage.sentTime = millis();
    pendingMessage.retryCount = 0;
    hasPendingMessage = true;
    
    // Send first attempt
    transmitMessage(msg);
}

void NetworkManager::handleIncomingMessage() {
    loraOperationDone = false;
    
    if (loraTransmitFlag) {
        // Transmission complete
        loraTransmitFlag = false;
        startReceiving();
        return;
    }
    
    // Receive message
    uint8_t buffer[sizeof(GameMessage)];
    int state = radio->readData(buffer, sizeof(buffer));
    
    if (state != RADIOLIB_ERR_NONE) {
        startReceiving();
        return;
    }
    
    // Parse message
    GameMessage msg;
    memcpy(&msg, buffer, sizeof(GameMessage));
    
    // Verify checksum
    if (!verifyChecksum(msg)) {
        Serial.println("Checksum failed!");
        startReceiving();
        return;
    }
    
    // Ignore our own messages
    if (msg.playerId == localPlayerId) {
        startReceiving();
        return;
    }
    
    // Process message
    processMessage(msg);
    
    // Start receiving again
    startReceiving();
}

void NetworkManager::processMessage(const GameMessage& msg) {
    // Check protocol version
    if (msg.version != PROTOCOL_VERSION) {
        Serial.println("Protocol version mismatch!");
        return;
    }
    
    // Update last seen time if from known player
    if (msg.playerId == remotePlayer.id) {
        remotePlayer.lastSeen = millis();
    }
    
    // Handle based on message type
    switch (msg.type) {
        case MSG_DISCOVER:
        case MSG_OFFER:
        case MSG_ACCEPT:
            handleDiscoveryMessage(msg);
            break;
            
        case MSG_READY:
        case MSG_HEARTBEAT:
        case MSG_DISCONNECT:
            handleConnectionMessage(msg);
            break;
            
        case MSG_TARGET:
        case MSG_HIT:
        case MSG_SYNC:
            handleGameMessage(msg);
            break;
    }
}

void NetworkManager::handleDiscoveryMessage(const GameMessage& msg) {
    switch (msg.type) {
        case MSG_DISCOVER:
            if (connectionState == CONN_DISCOVERING) {
                // Someone else is looking for a game
                Serial.print("Discovery from player ");
                Serial.println(msg.playerId);
                
                // Decide who initiates (higher ID initiates)
                if (localPlayerId > msg.playerId) {
                    // We initiate
                    connectionState = CONN_OFFERED;
                    remotePlayer.id = msg.playerId;
                    
                    // Send offer
                    GameMessage offer;
                    offer.pair.targetId = msg.playerId;
                    sendReliableMessage(MSG_OFFER, &offer.pair, sizeof(offer.pair));
                    
                    Serial.println("Sending offer...");
                }
            }
            break;
            
        case MSG_OFFER:
            if (connectionState == CONN_DISCOVERING && msg.pair.targetId == localPlayerId) {
                // Offer is for us
                Serial.print("Offer from player ");
                Serial.println(msg.playerId);
                
                connectionState = CONN_ACCEPTED;
                remotePlayer.id = msg.playerId;
                remotePlayer.lastSeen = millis();
                
                // Send acceptance
                GameMessage accept;
                accept.pair.targetId = msg.playerId;
                sendReliableMessage(MSG_ACCEPT, &accept.pair, sizeof(accept.pair));
                
                Serial.println("Accepting offer...");
            }
            break;
            
        case MSG_ACCEPT:
            if (connectionState == CONN_OFFERED && msg.pair.targetId == localPlayerId) {
                // Our offer was accepted
                Serial.println("Offer accepted!");
                
                connectionState = CONN_ESTABLISHED;
                remotePlayer.connState = CONN_ESTABLISHED;
                remotePlayer.lastSeen = millis();
                hasPendingMessage = false; // Clear pending offer
                
                // Notify connection established
                if (onConnection) {
                    onConnection(true, remotePlayer.id);
                }
            }
            break;
    }
}

void NetworkManager::handleConnectionMessage(const GameMessage& msg) {
    if (msg.playerId != remotePlayer.id) {
        return; // Not from our connected player
    }
    
    switch (msg.type) {
        case MSG_READY:
            // Player is ready
            if (onMessage) {
                onMessage(msg);
            }
            break;
            
        case MSG_HEARTBEAT:
            // Connection keepalive
            break;
            
        case MSG_DISCONNECT:
            // Clean disconnect
            Serial.println("Remote player disconnected");
            connectionState = CONN_NONE;
            remotePlayer = {0, 0, 0, 0, CONN_NONE};
            
            if (onConnection) {
                onConnection(false, 0);
            }
            break;
    }
}

void NetworkManager::handleGameMessage(const GameMessage& msg) {
    if (msg.playerId != remotePlayer.id || connectionState != CONN_ESTABLISHED) {
        return;
    }
    
    // Forward to game logic
    if (onMessage) {
        onMessage(msg);
    }
}

void NetworkManager::checkConnectionTimeout() {
    if (connectionState == CONN_ESTABLISHED && 
        millis() - remotePlayer.lastSeen > connectionTimeout) {
        
        Serial.println("Connection timeout!");
        connectionState = CONN_NONE;
        remotePlayer = {0, 0, 0, 0, CONN_NONE};
        
        if (onConnection) {
            onConnection(false, 0);
        }
    }
}

void NetworkManager::retryPendingMessage() {
    if (millis() - pendingMessage.sentTime > 500) { // Retry after 500ms
        if (pendingMessage.retryCount < 3) {
            pendingMessage.retryCount++;
            pendingMessage.sentTime = millis();
            transmitMessage(pendingMessage.msg);
            
            Serial.print("Retrying message (");
            Serial.print(pendingMessage.retryCount);
            Serial.println("/3)");
        } else {
            // Give up
            hasPendingMessage = false;
            Serial.println("Message retry failed!");
            
            // If it was a connection message, reset state
            if (pendingMessage.msg.type == MSG_OFFER || 
                pendingMessage.msg.type == MSG_ACCEPT) {
                connectionState = CONN_DISCOVERING;
            }
        }
    }
}

bool NetworkManager::transmitMessage(const GameMessage& msg) {
    // Stop receiving
    radio->standby();
    
    // Prepare buffer
    uint8_t buffer[sizeof(GameMessage)];
    memcpy(buffer, &msg, sizeof(GameMessage));
    
    // Start transmission
    int state = radio->startTransmit(buffer, sizeof(buffer));
    if (state == RADIOLIB_ERR_NONE) {
        loraTransmitFlag = true;
        return true;
    }
    
    Serial.print("Transmit failed: ");
    Serial.println(state);
    startReceiving();
    return false;
}

void NetworkManager::startReceiving() {
    radio->startReceive();
} 