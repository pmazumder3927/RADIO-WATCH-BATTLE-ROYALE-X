# Multiplayer Tamagotchi Game Architecture

## Overview

The multiplayer Tamagotchi game has been refactored into a clean, modular architecture that separates concerns and makes the code much more maintainable and reliable.

## Architecture Components

### 1. MessageTypes.h

- **Purpose**: Defines all protocol-related types and structures
- **Key Features**:
  - Protocol versioning for compatibility
  - Packed message structure to minimize LoRa bandwidth
  - Checksum validation for message integrity
  - Clean enum definitions for message types and game states

### 2. NetworkManager

- **Purpose**: Handles all LoRa communication and connection management
- **Key Features**:
  - Robust connection state machine
  - Automatic retry mechanism for reliable messages
  - Connection timeout detection
  - Clean separation of network logic from game logic
  - Callback-based message handling

### 3. GameManager

- **Purpose**: Manages game state and logic
- **Key Features**:
  - Clear game state transitions
  - Host/client role management
  - Score tracking and round management
  - Target generation and hit detection
  - Event callbacks for UI updates

### 4. UIManager

- **Purpose**: Handles all visual elements and user interface
- **Key Features**:
  - Encapsulates all LVGL operations
  - Manages spike animations
  - Target and score display
  - Visual feedback for game events
  - Clean separation from game logic

### 5. Main.cpp

- **Purpose**: Coordinates between all managers
- **Key Features**:
  - Simple setup and loop structure
  - Event handling between components
  - Accelerometer data processing
  - Minimal coupling between components

## Connection Flow

1. **Discovery Phase**:

   - Both devices broadcast MSG_DISCOVER messages
   - Device with higher ID becomes the "initiator"
   - Initiator sends MSG_OFFER to specific device
   - Target device responds with MSG_ACCEPT
   - Connection established

2. **Game Start**:

   - Both players send MSG_READY
   - Host generates first target
   - Target angle sent to client

3. **Gameplay**:

   - Players tilt to match target
   - First to hit sends MSG_HIT
   - Scores updated
   - Host generates next target

4. **Connection Maintenance**:
   - Heartbeat messages every second
   - 5-second timeout detection
   - Automatic reconnection on disconnect

## Key Improvements

### 1. Reliability

- Message checksums prevent corruption
- Retry mechanism for critical messages
- Proper state machine prevents stuck states
- Timeout detection prevents hanging

### 2. Maintainability

- Clear separation of concerns
- Each component has single responsibility
- Easy to test individual components
- Simple to add new features

### 3. Performance

- Optimized message structure
- Reduced LoRa bandwidth usage
- Efficient angle encoding (0.1° precision)
- Minimal processing overhead

### 4. Debugging

- Clear debug output at each stage
- State transitions logged
- Connection events tracked
- Easy to trace message flow

## Message Protocol

### Discovery Messages

- `MSG_DISCOVER`: Broadcast to find players
- `MSG_OFFER`: Directed pairing request
- `MSG_ACCEPT`: Accept pairing

### Game Messages

- `MSG_READY`: Player ready to start
- `MSG_TARGET`: New target angle (host → client)
- `MSG_HIT`: Player hit target
- `MSG_SYNC`: Full state synchronization

### Maintenance Messages

- `MSG_HEARTBEAT`: Keep connection alive
- `MSG_DISCONNECT`: Clean disconnect

## Configuration

### LoRa Settings (in NetworkManager.h)

```cpp
struct LoRaConfig {
    float frequency = 915.0;        // MHz
    float bandwidth = 125.0;        // kHz
    uint8_t spreadingFactor = 7;
    uint8_t codingRate = 5;
    uint8_t syncWord = 0x42;
    int8_t txPower = 10;            // dBm
};
```

### Game Settings (in GameManager.h)

```cpp
struct GameConfig {
    float targetTolerance = 0.3f;      // Radians (~17 degrees)
    uint32_t roundEndDelay = 2000;     // ms
    uint32_t readyTimeout = 10000;     // ms
};
```

### UI Settings (in UIManager.h)

```cpp
struct UIConfig {
    int centerX = 120;
    int centerY = 120;
    int baseRadius = 40;
    int maxSpikeLength = 30;
    int numSpikes = 16;
    int targetRadius = 55;
    int targetArcWidth = 20;  // degrees
};
```

## Testing

To test the multiplayer functionality:

1. **Single Device Testing**:

   - Define `SINGLE_PLAYER_TEST` to show demo target
   - Useful for testing UI and game mechanics

2. **Two Device Testing**:

   - Flash both devices with the same code
   - Monitor serial output on both
   - Devices should auto-connect within seconds

3. **Debug Output**:
   - Connection events logged to serial
   - Message types and contents shown
   - State transitions tracked

## Troubleshooting

### Devices Not Connecting

1. Check LoRa frequency matches your region
2. Ensure both devices have same sync word
3. Verify antennas are connected
4. Check serial output for errors

### Connection Drops

1. Increase connection timeout if needed
2. Check for interference
3. Ensure devices are in range
4. Monitor RSSI values if needed

### Game Issues

1. Check accelerometer calibration
2. Verify target tolerance settings
3. Monitor hit detection logic
4. Check score synchronization

## Future Enhancements

1. **Multiple Players**: Extend to support 3+ players
2. **Game Modes**: Add different gameplay variations
3. **Persistence**: Save high scores
4. **Power Management**: Optimize for battery life
5. **UI Themes**: Add customizable visuals
6. **Sound Effects**: Add audio feedback
