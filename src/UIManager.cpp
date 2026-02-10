#include "UIManager.h"
#include <Arduino.h>
#include <math.h>

UIManager::UIManager()
    : container(nullptr)
    , circle(nullptr)
    , pulseCircle(nullptr)
    , targetArc(nullptr)
    , opponentIndicator(nullptr)
    , spikeLines(nullptr)
    , spikePoints(nullptr)
    , localScoreLabel(nullptr)
    , remoteScoreLabel(nullptr)
    , statusLabel(nullptr)
    , currentTargetAngle(0)
    , longestSpikeAngle(0)
    , longestSpikeLength(0)
    , targetVisible(false) {
}

UIManager::~UIManager() {
    // Clean up dynamic allocations
    if (spikeLines) {
        delete[] spikeLines;
    }
    if (spikePoints) {
        for (int i = 0; i < config.numSpikes; i++) {
            delete[] spikePoints[i];
        }
        delete[] spikePoints;
    }
}

void UIManager::initialize(const UIConfig& cfg) {
    config = cfg;
    
    createStyles();
    createUIElements();
    createSpikes();
}

void UIManager::createStyles() {
    // Spike styles
    lv_style_init(&styleSpike);
    lv_style_set_line_width(&styleSpike, 2);
    lv_style_set_line_color(&styleSpike, lv_color_hex(0x00FF00)); // Green
    lv_style_set_line_rounded(&styleSpike, true);
    
    lv_style_init(&styleSpikeActive);
    lv_style_set_line_width(&styleSpikeActive, 4);
    lv_style_set_line_color(&styleSpikeActive, lv_color_hex(0x00FFFF)); // Cyan
    
    lv_style_init(&styleSpikeOpponent);
    lv_style_set_line_width(&styleSpikeOpponent, 3);
    lv_style_set_line_color(&styleSpikeOpponent, lv_color_hex(0xFF00FF)); // Magenta
    
    // Circle styles
    lv_style_init(&styleCircle);
    lv_style_set_arc_width(&styleCircle, 8); // Thinner arc
    lv_style_set_arc_color(&styleCircle, lv_color_hex(0x00FFFF)); // Cyan
    
    lv_style_init(&stylePulse);
    lv_style_set_arc_width(&stylePulse, 4);
    lv_style_set_arc_color(&stylePulse, lv_color_hex(0xFF00FF)); // Magenta
    
    // Target styles
    lv_style_init(&styleTarget);
    lv_style_set_arc_width(&styleTarget, 10);
    lv_style_set_arc_color(&styleTarget, lv_color_hex(0xFFAA00)); // Orange
    
    lv_style_init(&styleTargetHit);
    lv_style_set_arc_width(&styleTargetHit, 14);
    lv_style_set_arc_color(&styleTargetHit, lv_color_hex(0xFFFF00)); // Yellow
    
    // Opponent style
    lv_style_init(&styleOpponent);
    lv_style_set_arc_width(&styleOpponent, 3);
    lv_style_set_arc_color(&styleOpponent, lv_color_hex(0xFF0000)); // Red
}

void UIManager::createUIElements() {
    Serial.println("Creating UI elements...");
    
    // Create container
    container = lv_obj_create(lv_scr_act());
    lv_obj_set_size(container, 240, 240);
    lv_obj_center(container);
    lv_obj_set_style_bg_color(container, lv_color_hex(0x111111), 0); // Dark gray instead of black
    lv_obj_set_style_border_width(container, 0, 0);
    lv_obj_set_style_pad_all(container, 0, 0);
    
    // Create target arc (behind spikes)
    targetArc = lv_arc_create(container);
    lv_obj_set_size(targetArc, config.targetRadius * 2, config.targetRadius * 2);
    lv_obj_center(targetArc);
    lv_obj_remove_style(targetArc, NULL, LV_PART_KNOB);
    lv_obj_clear_flag(targetArc, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_style(targetArc, &styleTarget, LV_PART_INDICATOR);
    lv_obj_set_style_arc_opa(targetArc, LV_OPA_TRANSP, LV_PART_MAIN);
    lv_arc_set_bg_angles(targetArc, 0, 360);
    lv_obj_add_flag(targetArc, LV_OBJ_FLAG_HIDDEN);
    
    // Create main circle
    circle = lv_arc_create(container);
    lv_obj_set_size(circle, config.baseRadius * 2, config.baseRadius * 2);
    lv_obj_center(circle);
    lv_arc_set_bg_angles(circle, 0, 360);
    lv_arc_set_value(circle, 100);
    lv_obj_remove_style(circle, NULL, LV_PART_KNOB);
    lv_obj_clear_flag(circle, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_style(circle, &styleCircle, LV_PART_INDICATOR);
    
    // Create pulse circle
    pulseCircle = lv_arc_create(container);
    lv_obj_set_size(pulseCircle, (config.baseRadius - 10) * 2, (config.baseRadius - 10) * 2);
    lv_obj_center(pulseCircle);
    lv_arc_set_bg_angles(pulseCircle, 0, 360);
    lv_arc_set_value(pulseCircle, 100);
    lv_obj_remove_style(pulseCircle, NULL, LV_PART_KNOB);
    lv_obj_clear_flag(pulseCircle, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_style(pulseCircle, &stylePulse, LV_PART_INDICATOR);
    lv_obj_add_flag(pulseCircle, LV_OBJ_FLAG_HIDDEN);
    
    // Create opponent indicator
    opponentIndicator = lv_arc_create(container);
    lv_obj_set_size(opponentIndicator, (config.baseRadius + 15) * 2, (config.baseRadius + 15) * 2);
    lv_obj_center(opponentIndicator);
    lv_obj_remove_style(opponentIndicator, NULL, LV_PART_KNOB);
    lv_obj_clear_flag(opponentIndicator, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_style(opponentIndicator, &styleOpponent, LV_PART_INDICATOR);
    lv_obj_set_style_arc_opa(opponentIndicator, LV_OPA_TRANSP, LV_PART_MAIN);
    lv_arc_set_bg_angles(opponentIndicator, 0, 360);
    lv_obj_add_flag(opponentIndicator, LV_OBJ_FLAG_HIDDEN);
    
    // Create score labels
    localScoreLabel = lv_label_create(lv_scr_act());
    lv_label_set_text(localScoreLabel, "You: 0");
    lv_obj_align(localScoreLabel, LV_ALIGN_TOP_LEFT, 10, 10);
    lv_obj_set_style_text_color(localScoreLabel, lv_color_hex(0x00FF00), 0);
    
    remoteScoreLabel = lv_label_create(lv_scr_act());
    lv_label_set_text(remoteScoreLabel, "Opp: 0");
    lv_obj_align(remoteScoreLabel, LV_ALIGN_TOP_RIGHT, -10, 10);
    lv_obj_set_style_text_color(remoteScoreLabel, lv_color_hex(0xFF0000), 0);
    
    // Status label
    statusLabel = lv_label_create(lv_scr_act());
    lv_label_set_text(statusLabel, "Searching...");
    lv_obj_align(statusLabel, LV_ALIGN_BOTTOM_MID, 0, -10);
    lv_obj_set_style_text_color(statusLabel, lv_color_hex(0x888888), 0);
    lv_obj_set_style_text_font(statusLabel, &lv_font_montserrat_12, 0);
}

void UIManager::createSpikes() {
    // Allocate spike arrays
    spikeLines = new lv_obj_t*[config.numSpikes];
    spikePoints = new lv_point_precise_t*[config.numSpikes];
    
    for (int i = 0; i < config.numSpikes; i++) {
        spikePoints[i] = new lv_point_precise_t[2];
        
        spikeLines[i] = lv_line_create(container);
        lv_obj_add_style(spikeLines[i], &styleSpike, 0);
        lv_obj_add_flag(spikeLines[i], LV_OBJ_FLAG_HIDDEN);
    }
}

void UIManager::updateSpikes(float accelX, float accelY, float accelZ) {
    float maxLength = 0;
    int maxIndex = -1;
    
    for (int i = 0; i < config.numSpikes; i++) {
        float angle = (i * 2 * PI) / config.numSpikes;
        float spikeLength = calculateSpikeLength(i, accelX, accelY);
        
        // Update spike endpoints
        spikePoints[i][0].x = config.centerX + config.baseRadius * cos(angle);
        spikePoints[i][0].y = config.centerY + config.baseRadius * sin(angle);
        spikePoints[i][1].x = config.centerX + (config.baseRadius + spikeLength) * cos(angle);
        spikePoints[i][1].y = config.centerY + (config.baseRadius + spikeLength) * sin(angle);
        
        // Update the line points
        lv_line_set_points(spikeLines[i], spikePoints[i], 2);
        
        // Show/hide spike based on length
        if (spikeLength > 2) {
            lv_obj_clear_flag(spikeLines[i], LV_OBJ_FLAG_HIDDEN);
            
            // Track longest spike
            if (spikeLength > maxLength) {
                maxLength = spikeLength;
                maxIndex = i;
            }
            
            // Check if near target
            if (targetVisible) {
                float spikeAngle = normalizeAngle(((config.numSpikes - i) * 2 * PI) / config.numSpikes - PI/2);
                float diff = abs(spikeAngle - currentTargetAngle);
                if (diff > PI) diff = 2 * PI - diff;
                
                if (diff < 0.3f && spikeLength > 15) {
                    lv_obj_add_style(spikeLines[i], &styleSpikeActive, 0);
                } else {
                    lv_obj_remove_style(spikeLines[i], &styleSpikeActive, 0);
                }
            }
        } else {
            lv_obj_add_flag(spikeLines[i], LV_OBJ_FLAG_HIDDEN);
        }
    }
    
    // Update longest spike info
    if (maxIndex >= 0) {
        longestSpikeLength = maxLength;
        longestSpikeAngle = normalizeAngle(((config.numSpikes - maxIndex) * 2 * PI) / config.numSpikes - PI/2);
    }
    
    // Update pulse effect
    showPulseEffect(abs(accelZ) > 500);
}

float UIManager::calculateSpikeLength(int index, float ax, float ay) const {
    // Calculate the angle of this spike
    float spikeAngle = (index * 2 * PI) / config.numSpikes;
    
    // Calculate the direction of acceleration
    float accelMagnitude = sqrt(ax * ax + ay * ay);
    if (accelMagnitude < 100) return 0;
    
    // Calculate acceleration angle
    float accelAngle = atan2(ay, ax) - PI/2;
    accelAngle = normalizeAngle(accelAngle);
    
    // Calculate alignment
    float alignment = cos(spikeAngle - accelAngle);
    
    // Map to spike length
    float normalizedMagnitude = min(accelMagnitude / 1000.0f, 1.0f);
    float spikeLength = config.maxSpikeLength * normalizedMagnitude * max(0.0f, alignment);
    
    return spikeLength;
}

void UIManager::updateScores(uint16_t localScore, uint16_t remoteScore) {
    lv_label_set_text_fmt(localScoreLabel, "You: %d", localScore);
    lv_label_set_text_fmt(remoteScoreLabel, "Opp: %d", remoteScore);
}

void UIManager::updateStatus(const char* status) {
    lv_label_set_text(statusLabel, status);
}

void UIManager::updateConnectionState(bool connected, uint8_t remoteId) {
    if (connected) {
        lv_label_set_text_fmt(statusLabel, "Connected to %d", remoteId);
    } else {
        lv_label_set_text(statusLabel, "Searching...");
    }
}

void UIManager::showTarget(float angle) {
    currentTargetAngle = normalizeAngle(angle);
    targetVisible = true;
    
    float lvglAngle = angleToLvgl(currentTargetAngle);
    lv_arc_set_start_angle(targetArc, lvglAngle - config.targetArcWidth/2);
    lv_arc_set_end_angle(targetArc, lvglAngle + config.targetArcWidth/2);
    lv_obj_clear_flag(targetArc, LV_OBJ_FLAG_HIDDEN);
}

void UIManager::hideTarget() {
    targetVisible = false;
    lv_obj_add_flag(targetArc, LV_OBJ_FLAG_HIDDEN);
}

void UIManager::showTargetHit(bool localHit) {
    if (localHit) {
        lv_obj_add_style(targetArc, &styleTargetHit, LV_PART_INDICATOR);
    } else {
        lv_obj_remove_style(targetArc, &styleTargetHit, LV_PART_INDICATOR);
    }
}

void UIManager::showOpponentHit(float angle) {
    float lvglAngle = angleToLvgl(normalizeAngle(angle));
    lv_arc_set_start_angle(opponentIndicator, lvglAngle - 5);
    lv_arc_set_end_angle(opponentIndicator, lvglAngle + 5);
    lv_obj_clear_flag(opponentIndicator, LV_OBJ_FLAG_HIDDEN);
}

void UIManager::hideOpponentIndicator() {
    lv_obj_add_flag(opponentIndicator, LV_OBJ_FLAG_HIDDEN);
}

void UIManager::showPulseEffect(bool show) {
    if (show) {
        lv_obj_clear_flag(pulseCircle, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_add_flag(pulseCircle, LV_OBJ_FLAG_HIDDEN);
    }
}

float UIManager::normalizeAngle(float angle) const {
    while (angle < 0) angle += 2 * PI;
    while (angle >= 2 * PI) angle -= 2 * PI;
    return angle;
}

float UIManager::angleToLvgl(float angle) const {
    float degrees = angle * 180.0f / PI;
    float lvglAngle = 270 - degrees;
    if (lvglAngle < 0) lvglAngle += 360;
    return lvglAngle;
} 