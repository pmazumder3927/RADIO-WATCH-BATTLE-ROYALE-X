# a little game i made

A little competitive multiplayer game I made during a short hackathon to test out LoRa communication and some embedded development.

It's a simple accelerometer-based game that uses LoRa communication to enable two T-Watch devices to play against each other. Some cool things about this specific project:

- It's a game networked over literal radio waves, using a super resilient protocol that can handle a lot of interference
- Due to the above, despite being peer-to-peer, its range is rather massive, theoretically 1000m+

## Features

- **Peer-to-peer LoRa communication**: Automatic device discovery and pairing
- **Real-time gameplay**: Both players see the same target and compete to hit it first
- **Visual feedback**: Different colors indicate local player, opponent, and game states
- **Score tracking**: Persistent score display for both players
- **Connection management**: Automatic reconnection if connection is lost
- **Low latency**: Optimized LoRa settings for responsive gameplay

## Hardware Requirements

- Two LilyGo T-Watch-S3 devices with SX1262 LoRa modules
- The LoRa module uses the following pins:
  - SCK: GPIO 3
  - MISO: GPIO 4
  - MOSI: GPIO 1
  - CS: GPIO 5
  - RST: GPIO 8
  - BUSY: GPIO 7
  - IRQ: GPIO 9

## How It Works

### Game Flow

1. **Discovery Phase**: Both devices broadcast discovery messages until they find each other
2. **Pairing**: Devices exchange IDs and determine who is the host (higher ID becomes host)
3. **Ready State**: Both players signal they're ready to play
4. **Game Loop**:
   - Host generates a random target angle
   - Both players tilt their devices to align spikes with the target
   - First player to hit the target scores a point
   - After 2 seconds, a new round begins

### Visual Elements

- **Green Spikes**: Your accelerometer-controlled spikes
- **Cyan Spikes**: Indicate you're close to the target (within ~17°)
- **Orange Arc**: The target to hit (20° wide visual indicator at 55px radius)
- **Red Arc**: Shows where opponent hit the target
- **Cyan Circle**: Main body of your pet
- **Magenta Pulse**: Success/activity indicator

## Technical Details

### LoRa Configuration

- **Frequency**: 915 MHz (adjust for your region)
- **Bandwidth**: 125 kHz (balanced for range and speed)
- **Spreading Factor**: 7 (optimized for low latency)
- **Coding Rate**: 4/5 (balanced speed and reliability)
- **Sync Word**: 0x42 (custom for game isolation)
- **TX Power**: 10 dBm

### Message Protocol

The game uses a custom protocol with these message types:

```cpp
enum MessageType {
    MSG_DISCOVER     // Discovery broadcast
    MSG_OFFER        // Pairing offer
    MSG_ACCEPT       // Accept pairing
    MSG_READY        // Player ready signal
    MSG_TARGET       // New target angle
    MSG_HIT          // Target hit notification
    MSG_HEARTBEAT    // Keep-alive
    MSG_DISCONNECT   // Clean disconnect
    MSG_SYNC         // Full state sync
}
```

### Architecture

The code is organized into clean, modular components:

1. **MessageTypes.h** - Protocol definitions and message structures
2. **NetworkManager** - Handles all LoRa communication
3. **GameManager** - Manages game state and logic
4. **UIManager** - Handles all UI rendering
5. **main.cpp** - Coordinates between managers

## Building and Uploading

### Prerequisites

- PlatformIO installed
- Two T-Watch-S3 devices
- USB cables for programming

### Steps

1. **Configure the frequency** for your region in `NetworkManager.h`:

   ```cpp
   float frequency = 915.0; // Adjust for your region
   ```

2. **Build the project**:

   ```bash
   pio run -e twatchs3
   ```

3. **Upload to first device**:

   ```bash
   pio run -t upload -e twatchs3
   ```

4. **Upload to second device** (connect second device and repeat upload)

5. **Monitor serial output** (optional):
   ```bash
   pio device monitor -b 115200
   ```

## Playing the Game

1. **Power on both devices** - They will automatically start searching
2. **Wait for pairing** - Status will show "Connected! Waiting..."
3. **Game starts** - Orange target appears when both players are ready
4. **Tilt to play** - Tilt your wrist to extend spikes toward the target
5. **Score points** - First to align with target scores
6. **Keep playing** - Game continues indefinitely

## Troubleshooting

### Devices won't pair

- Check both devices are using the same frequency
- Ensure LoRa modules are properly connected
- Verify sync word matches (0x42)
- Check serial output for error messages
- Make sure both devices are powered on within 30 seconds of each other

### "No radio available!" error

- The T-Watch-S3 requires external SX1262 module
- Check that the LoRa module is properly connected
- Verify SPI connections

### Connection drops frequently

- Reduce distance between devices
- Check antenna connections
- Monitor RSSI if available
- Check for interference on 915 MHz
- Try adjusting spreading factor for better range

### Serial Debug Messages

Enable serial monitoring at 115200 baud to see:

- Local player ID
- Discovery broadcasts
- Pairing process
- Connection status
- Game state changes
- LoRa transmission errors

## Regional Frequency Settings

Adjust the frequency in NetworkManager.h based on your region:

- **US/Canada**: 915.0 MHz
- **Europe**: 868.0 MHz
- **Asia**: 923.0 MHz
- **Australia**: 915.0 MHz
- **India**: 865.0 MHz

## Known Issues

- Initial pairing may take up to 30 seconds
- Range is limited to about 100-200m in urban environments
- Battery life is approximately 2-3 hours of continuous play

## Future Improvements

- Add RSSI display for signal strength
- Implement power saving modes
- Add more game modes
- Support for more than 2 players
- Configurable difficulty levels
