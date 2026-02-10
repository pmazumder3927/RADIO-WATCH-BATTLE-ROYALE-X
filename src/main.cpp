/**
 * @file      main.cpp
 * @author    Multiplayer Tamagotchi Accelerometer Game
 * @license   MIT
 * @date      2025-01-15
 * @brief     Clean multiplayer game using modular architecture
 */

#include <LilyGoLib.h>
#include <LV_Helper.h>
#include "NetworkManager.h"
#include "GameManager.h"
#include "UIManager.h"

// Global managers
NetworkManager* network = nullptr;
GameManager* game = nullptr;
UIManager* ui = nullptr;

// Accelerometer data
static int16_t accelX = 0, accelY = 0, accelZ = 0;
static float smoothX = 0, smoothY = 0, smoothZ = 0;
static const float SMOOTH_FACTOR = 0.15f;

void setup() {
    Serial.begin(115200);
    Serial.println("Multiplayer Tamagotchi Game Starting...");
    
    // Initialize the device
    instance.begin();
    
    // Initialize LVGL
    beginLvglHelper(instance);
    
    // Configure accelerometer
    instance.sensor.configAccelerometer();
    instance.sensor.enableAccelerometer();
    
    // Set brightness
    instance.setBrightness(DEVICE_MAX_BRIGHTNESS_LEVEL);
    
    Serial.println("Display initialized");
    
    // Create managers
    network = new NetworkManager();
    game = new GameManager();
    ui = new UIManager();
    
    // Initialize managers
    if (!network->initialize()) {
        Serial.println("Failed to initialize network!");
        return;
    }
    
    game->initialize();
    ui->initialize();
    
    // Set up network callbacks
    network->setConnectionCallback([](bool connected, uint8_t playerId) {
        if (connected) {
            Serial.print("Connected to player ");
            Serial.println(playerId);
            
            // Start game
            game->startGame(network->getLocalPlayerId(), playerId);
            ui->updateConnectionState(true, playerId);
            
            // Send ready after a short delay
            delay(500);
            game->setReady(true);
            network->sendMessage(MSG_READY);
        } else {
            Serial.println("Disconnected!");
            game->endGame();
            ui->updateConnectionState(false);
            ui->hideTarget();
            ui->hideOpponentIndicator();
            
            // Restart discovery
            network->startDiscovery();
        }
    });
    
    network->setMessageCallback([](const GameMessage& msg) {
        switch (msg.type) {
            case MSG_READY:
                game->handleReadyMessage(msg.playerId);
                break;
                
            case MSG_TARGET: {
                // Convert from packed format
                float angle = (msg.target.angle / 10.0f) * PI / 180.0f;
                game->handleTargetMessage(angle, msg.target.roundId);
                break;
            }
                
            case MSG_HIT: {
                float angle = (msg.hit.angle / 10.0f) * PI / 180.0f;
                uint32_t time = msg.hit.time * 10;
                game->handleHitMessage(msg.playerId, angle, time, msg.hit.roundId);
                break;
            }
                
            case MSG_SYNC:
                game->handleSyncMessage(msg);
                break;
        }
    });
    
    // Set up game callbacks
    game->setScoreUpdateCallback([](uint16_t localScore, uint16_t remoteScore) {
        ui->updateScores(localScore, remoteScore);
    });
    
    game->setTargetUpdateCallback([](float angle) {
        ui->showTarget(angle);
        
        // If we're host, send target to remote
        if (game->isHost()) {
            GameMessage msg;
            msg.target.angle = (uint16_t)(angle * 180.0f / PI * 10);
            msg.target.roundId = game->getCurrentRoundId();
            network->sendMessage(MSG_TARGET, &msg.target, sizeof(msg.target));
        }
    });
    
    game->setRoundEndCallback([](bool won) {
        ui->showTargetHit(won);
        ui->updateStatus(won ? "You scored!" : "Opponent scored!");
        
        if (!won) {
            // Show where opponent hit
            // Note: In a real implementation, we'd track the opponent's hit angle
        }
        
        // Hide opponent indicator after a delay
        delay(2000);
        ui->hideOpponentIndicator();
    });
    
    // Start discovery
    network->startDiscovery();
    ui->updateStatus("Searching...");
    
    // Clear screen and add background
    lv_obj_set_style_bg_color(lv_scr_act(), lv_color_hex(0x222222), 0);
    
    // Test display
    lv_obj_t* test_label = lv_label_create(lv_scr_act());
    lv_label_set_text(test_label, "Multiplayer Game");
    lv_obj_align(test_label, LV_ALIGN_CENTER, 0, -50);
    lv_obj_set_style_text_color(test_label, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_text_font(test_label, &lv_font_montserrat_20, 0);
    
    Serial.println("Setup complete!");
}

void loop() {
    // Handle device loop
    instance.loop();
    lv_task_handler();
    lv_timer_handler(); // Also call timer handler
    
    // Read accelerometer
    instance.sensor.getAccelerometer(accelX, accelY, accelZ);
    
    // Smooth the values
    smoothX = smoothX * (1 - SMOOTH_FACTOR) + accelX * SMOOTH_FACTOR;
    smoothY = smoothY * (1 - SMOOTH_FACTOR) + accelY * SMOOTH_FACTOR;
    smoothZ = smoothZ * (1 - SMOOTH_FACTOR) + accelZ * SMOOTH_FACTOR;
    
    // Update managers
    network->update();
    game->update();
    ui->updateSpikes(smoothX, smoothY, smoothZ);
    
    // Check for hits during gameplay
    if (game->getState() == STATE_PLAYING) {
        float spikeAngle = ui->getLongestSpikeAngle();
        float spikeLength = ui->getLongestSpikeLength();
        
        if (spikeLength > 15 && game->checkHit(spikeAngle)) {
            // Process local hit
            game->processHit(network->getLocalPlayerId(), spikeAngle, 
                           millis() - game->getCurrentRoundId() * 1000);
            
            // Send hit message
            GameMessage msg;
            msg.hit.angle = (uint16_t)(spikeAngle * 180.0f / PI * 10);
            msg.hit.time = (millis() - game->getCurrentRoundId() * 1000) / 10;
            msg.hit.roundId = game->getCurrentRoundId();
            network->sendMessage(MSG_HIT, &msg.hit, sizeof(msg.hit));
        }
        
        ui->updateStatus("Tilt to match target!");
    } else if (game->getState() == STATE_CONNECTED) {
        if (game->isReady() && game->isOpponentReady()) {
            ui->updateStatus("Starting game...");
        } else if (game->isReady()) {
            ui->updateStatus("Waiting for opponent...");
        } else {
            ui->updateStatus("Connected! Get ready...");
        }
    }
    
    delay(5);
} 