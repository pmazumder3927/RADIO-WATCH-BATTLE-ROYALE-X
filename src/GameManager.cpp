#include "GameManager.h"
#include <Arduino.h>
#include <math.h>

GameManager::GameManager()
    : gameState(STATE_IDLE)
    , localPlayerId(0)
    , remotePlayerId(0)
    , isGameHost(false)
    , localReady(false)
    , remoteReady(false)
    , localScore(0)
    , remoteScore(0)
    , currentRoundId(0)
    , targetAngle(0)
    , roundActive(false)
    , localHit(false)
    , roundStartTime(0)
    , roundEndTime(0) {
}

void GameManager::initialize(const GameConfig& cfg) {
    config = cfg;
    resetGame();
}

void GameManager::startGame(uint8_t localId, uint8_t remoteId) {
    localPlayerId = localId;
    remotePlayerId = remoteId;
    isGameHost = localId > remoteId; // Higher ID is host
    
    resetGame();
    gameState = STATE_CONNECTED;
    
    Serial.print("Game started! Local: ");
    Serial.print(localId);
    Serial.print(" Remote: ");
    Serial.print(remoteId);
    Serial.print(" Host: ");
    Serial.println(isGameHost ? "YES" : "NO");
}

void GameManager::endGame() {
    gameState = STATE_IDLE;
    resetGame();
}

void GameManager::resetGame() {
    localReady = false;
    remoteReady = false;
    localScore = 0;
    remoteScore = 0;
    currentRoundId = 0;
    targetAngle = 0;
    roundActive = false;
    localHit = false;
}

void GameManager::setReady(bool ready) {
    localReady = ready;
    
    if (localReady && remoteReady && gameState == STATE_CONNECTED) {
        gameState = STATE_PLAYING;
        Serial.println("Both players ready! Game starting...");
        
        // Host starts first round
        if (isGameHost) {
            generateNewRound();
        }
    }
}

bool GameManager::canStartRound() const {
    return gameState == STATE_PLAYING && 
           !roundActive && 
           isGameHost &&
           (roundEndTime == 0 || millis() - roundEndTime > config.roundEndDelay);
}

void GameManager::generateNewRound() {
    if (!canStartRound()) {
        return;
    }
    
    // Generate random target angle
    float angle = ((float)random(0, 360) / 180.0f) * PI;
    currentRoundId++;
    
    startRound(angle, currentRoundId);
    
    Serial.print("Generated round ");
    Serial.print(currentRoundId);
    Serial.print(" with target: ");
    Serial.println(angle * 180 / PI);
}

void GameManager::startRound(float angle, uint16_t roundId) {
    targetAngle = angle;
    currentRoundId = roundId;
    roundActive = true;
    localHit = false;
    roundStartTime = millis();
    roundEndTime = 0;
    
    if (onTargetUpdate) {
        onTargetUpdate(targetAngle);
    }
}

void GameManager::processHit(uint8_t playerId, float angle, uint32_t time) {
    if (!roundActive || localHit) {
        return;
    }
    
    bool isLocal = (playerId == localPlayerId);
    
    if (isLocal && checkHit(angle)) {
        localHit = true;
        localScore++;
        endRound(true);
        
        Serial.print("Local hit! Score: ");
        Serial.println(localScore);
    }
}

bool GameManager::checkHit(float angle) const {
    if (!roundActive || targetAngle == 0) {
        return false;
    }
    
    float diff = abs(angle - targetAngle);
    
    // Handle angle wrap-around
    if (diff > PI) {
        diff = 2 * PI - diff;
    }
    
    return diff < config.targetTolerance;
}

void GameManager::endRound(bool localWon) {
    roundActive = false;
    roundEndTime = millis();
    gameState = STATE_ROUND_END;
    
    updateScores();
    
    if (onRoundEnd) {
        onRoundEnd(localWon);
    }
    
    // Schedule next round
    if (isGameHost) {
        // Will start new round after delay
        gameState = STATE_PLAYING;
    }
}

void GameManager::updateScores() {
    if (onScoreUpdate) {
        onScoreUpdate(localScore, remoteScore);
    }
}

void GameManager::handleTargetMessage(float angle, uint16_t roundId) {
    if (isGameHost) {
        return; // Host doesn't receive target messages
    }
    
    startRound(angle, roundId);
    
    Serial.print("Received target for round ");
    Serial.print(roundId);
    Serial.print(": ");
    Serial.println(angle * 180 / PI);
}

void GameManager::handleHitMessage(uint8_t playerId, float angle, uint32_t time, uint16_t roundId) {
    if (roundId != currentRoundId || !roundActive) {
        return;
    }
    
    if (playerId == remotePlayerId) {
        // Remote player hit
        remoteScore++;
        endRound(false);
        
        Serial.print("Remote hit! Their score: ");
        Serial.println(remoteScore);
    }
}

void GameManager::handleReadyMessage(uint8_t playerId) {
    if (playerId == remotePlayerId) {
        remoteReady = true;
        
        Serial.println("Remote player ready!");
        
        // Check if we can start
        if (localReady && remoteReady && gameState == STATE_CONNECTED) {
            gameState = STATE_PLAYING;
            Serial.println("Both players ready! Game starting...");
            
            // Host starts first round
            if (isGameHost) {
                generateNewRound();
            }
        }
    }
}

void GameManager::handleSyncMessage(const GameMessage& msg) {
    // Update scores from sync
    if (msg.playerId == remotePlayerId) {
        remoteScore = msg.sync.score1;
        // Our score from their perspective
        uint16_t theirViewOfOurScore = msg.sync.score2;
        
        // If scores don't match, trust the host
        if (theirViewOfOurScore != localScore && !isGameHost) {
            localScore = theirViewOfOurScore;
        }
        
        updateScores();
    }
}

void GameManager::update() {
    // Auto-generate new rounds after delay
    if (canStartRound()) {
        generateNewRound();
    }
    
    // Handle ready timeout
    if (gameState == STATE_CONNECTED && localReady && !remoteReady) {
        // Could add timeout handling here
    }
} 