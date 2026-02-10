#ifndef UI_MANAGER_H
#define UI_MANAGER_H

#include <lvgl.h>
#include "MessageTypes.h"

// UI Configuration
struct UIConfig {
    int centerX = 120;
    int centerY = 120;
    int baseRadius = 40;
    int maxSpikeLength = 30;
    int numSpikes = 16;
    int targetRadius = 55;
    int targetArcWidth = 20;  // degrees
};

class UIManager {
public:
    UIManager();
    ~UIManager();
    
    // Initialize UI
    void initialize(const UIConfig& config = UIConfig());
    
    // Update methods
    void updateSpikes(float accelX, float accelY, float accelZ);
    void updateScores(uint16_t localScore, uint16_t remoteScore);
    void updateStatus(const char* status);
    void updateConnectionState(bool connected, uint8_t remoteId = 0);
    
    // Target management
    void showTarget(float angle);
    void hideTarget();
    void showTargetHit(bool localHit);
    
    // Visual feedback
    void showOpponentHit(float angle);
    void hideOpponentIndicator();
    void showPulseEffect(bool show);
    
    // Get spike info
    float getLongestSpikeAngle() const { return longestSpikeAngle; }
    float getLongestSpikeLength() const { return longestSpikeLength; }
    
private:
    UIConfig config;
    
    // Main UI elements
    lv_obj_t* container;
    lv_obj_t* circle;
    lv_obj_t* pulseCircle;
    lv_obj_t* targetArc;
    lv_obj_t* opponentIndicator;
    
    // Spike elements
    lv_obj_t** spikeLines;
    lv_point_precise_t** spikePoints;
    
    // Labels
    lv_obj_t* localScoreLabel;
    lv_obj_t* remoteScoreLabel;
    lv_obj_t* statusLabel;
    
    // Styles
    lv_style_t styleSpike;
    lv_style_t styleSpikeActive;
    lv_style_t styleSpikeOpponent;
    lv_style_t styleCircle;
    lv_style_t stylePulse;
    lv_style_t styleTarget;
    lv_style_t styleTargetHit;
    lv_style_t styleOpponent;
    
    // State tracking
    float currentTargetAngle;
    float longestSpikeAngle;
    float longestSpikeLength;
    bool targetVisible;
    
    // Helper methods
    void createStyles();
    void createUIElements();
    void createSpikes();
    float calculateSpikeLength(int index, float ax, float ay) const;
    float normalizeAngle(float angle) const;
    float angleToLvgl(float angle) const;
};

#endif // UI_MANAGER_H 