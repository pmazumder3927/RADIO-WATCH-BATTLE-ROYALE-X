#ifndef GAME_MANAGER_H
#define GAME_MANAGER_H

#include "MessageTypes.h"
#include <functional>

// Game configuration
struct GameConfig {
    float targetTolerance = 0.3f;      // Radians (~17 degrees)
    uint32_t roundEndDelay = 2000;     // ms
    uint32_t readyTimeout = 10000;     // ms
};

// Game callbacks
using ScoreUpdateCallback = std::function<void(uint16_t localScore, uint16_t remoteScore)>;
using TargetUpdateCallback = std::function<void(float angle)>;
using RoundEndCallback = std::function<void(bool won)>;

class GameManager {
public:
    GameManager();
    
    // Initialize with configuration
    void initialize(const GameConfig& config = GameConfig());
    
    // Game flow
    void startGame(uint8_t localId, uint8_t remoteId);
    void endGame();
    void setReady(bool ready);
    bool isReady() const { return localReady; }
    bool isOpponentReady() const { return remoteReady; }
    
    // Game state
    GameState getState() const { return gameState; }
    bool isHost() const { return isGameHost; }
    bool canStartRound() const;
    
    // Round management
    void generateNewRound();
    void processHit(uint8_t playerId, float angle, uint32_t time);
    bool checkHit(float angle) const;
    float getCurrentTarget() const { return targetAngle; }
    uint16_t getCurrentRoundId() const { return currentRoundId; }
    
    // Score management
    uint16_t getLocalScore() const { return localScore; }
    uint16_t getRemoteScore() const { return remoteScore; }
    
    // Message handling
    void handleTargetMessage(float angle, uint16_t roundId);
    void handleHitMessage(uint8_t playerId, float angle, uint32_t time, uint16_t roundId);
    void handleReadyMessage(uint8_t playerId);
    void handleSyncMessage(const GameMessage& msg);
    
    // Update loop
    void update();
    
    // Callbacks
    void setScoreUpdateCallback(ScoreUpdateCallback cb) { onScoreUpdate = cb; }
    void setTargetUpdateCallback(TargetUpdateCallback cb) { onTargetUpdate = cb; }
    void setRoundEndCallback(RoundEndCallback cb) { onRoundEnd = cb; }
    
private:
    GameConfig config;
    GameState gameState;
    
    // Player info
    uint8_t localPlayerId;
    uint8_t remotePlayerId;
    bool isGameHost;
    bool localReady;
    bool remoteReady;
    
    // Score tracking
    uint16_t localScore;
    uint16_t remoteScore;
    
    // Round state
    uint16_t currentRoundId;
    float targetAngle;
    bool roundActive;
    bool localHit;
    uint32_t roundStartTime;
    uint32_t roundEndTime;
    
    // Callbacks
    ScoreUpdateCallback onScoreUpdate;
    TargetUpdateCallback onTargetUpdate;
    RoundEndCallback onRoundEnd;
    
    // Internal methods
    void resetGame();
    void startRound(float angle, uint16_t roundId);
    void endRound(bool localWon);
    void updateScores();
};

#endif // GAME_MANAGER_H 