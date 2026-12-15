# RADIO WATCH BATTLE ROYALE X

a little game i made: two smartwatches duelling over literal radio waves. tilt your wrist, hit the target before the other watch does.

- **networked over LoRa**: two LilyGo T-Watch S3s, peer-to-peer at 915 MHz. no wifi, no bluetooth, no server
- **your wrist is the controller**: tilt to swing a ring of 16 spikes onto the target arc before your opponent does
- **its own tiny protocol**: 13-byte checksummed packets, auto-pairing, heartbeats, retries

Made during a short hackathon to test out LoRa communication and some embedded development.

## Quickstart

You need [PlatformIO](https://platformio.org/) and two T-Watch S3 devices with SX1262 LoRa.

```bash
pio run -e twatchs3               # build
pio run -e twatchs3 -t upload     # flash, then plug in the second watch and repeat
pio device monitor -b 115200      # optional: watch the pairing happen over serial
```

Power both watches on and they start searching for each other on their own. The default frequency is 915 MHz; change `frequency` in `src/NetworkManager.h` if your region uses a different band.

## How It Works

1. **Discovery**: both devices broadcast discovery messages every 500 ms until they hear each other
2. **Pairing**: each watch picks a random ID at boot; the higher ID sends the pairing offer and becomes the host
3. **Ready**: both players signal ready
4. **Game loop**:
   - the host generates a random target angle and sends it over
   - both players tilt to line their spikes up with the target (within about 17 degrees)
   - first hit scores a point
   - about 2 seconds later the host starts a new round

Once connected, the watches exchange a heartbeat every second and drop back to discovery after 5 seconds of silence.

### On screen

- **Green spikes**: your accelerometer-controlled spikes
- **Cyan spikes**: you are close to the target
- **Orange arc**: the target (20 degrees wide), turns yellow when you hit it
- **Cyan ring**: the body of your pet
- **Magenta pulse**: appears while the z-axis reading is high
- **Scores**: `You` top left, `Opp` top right

## Technical Details

### LoRa configuration

Defaults from `LoRaConfig` in `src/NetworkManager.h`:

| setting | value |
| --- | --- |
| frequency | 915 MHz |
| bandwidth | 125 kHz |
| spreading factor | 7 |
| coding rate | 4/5 |
| sync word | 0x42 |
| tx power | 10 dBm |

### Message protocol

One packed struct for everything (`src/MessageTypes.h`): version, type, sender ID, sequence number, 8 bytes of payload, checksum.

```cpp
enum MessageType : uint8_t {
    MSG_DISCOVER   = 0x01,  // Broadcast to find players
    MSG_OFFER      = 0x02,  // Offer to pair with specific player
    MSG_ACCEPT     = 0x03,  // Accept pairing offer
    MSG_READY      = 0x04,  // Player ready to start
    MSG_TARGET     = 0x05,  // New target angle
    MSG_HIT        = 0x06,  // Player hit target
    MSG_HEARTBEAT  = 0x07,  // Keep connection alive
    MSG_DISCONNECT = 0x08,  // Clean disconnect
    MSG_SYNC       = 0x09   // Full state sync
};
```

Angles go over the air as tenths of a degree in a `uint16_t`. Pairing offers and accepts are retried up to 3 times, 500 ms apart.

### Code layout

Everything lives in `src/`:

1. **`MessageTypes.h`**: protocol definitions and message structures
2. **`NetworkManager`**: all LoRa communication and the connection state machine
3. **`GameManager`**: game state, rounds, scoring
4. **`UIManager`**: all LVGL rendering
5. **`main.cpp`**: wires the managers together and reads the accelerometer

### LoRa pins (T-Watch S3)

From `variants/lilygo_twatch_s3/pins_arduino.h`:

| SCK | MISO | MOSI | CS | RST | BUSY | IRQ |
| --- | --- | --- | --- | --- | --- | --- |
| GPIO 3 | GPIO 4 | GPIO 1 | GPIO 5 | GPIO 8 | GPIO 7 | GPIO 9 |

## More

- [MULTIPLAYER_ARCHITECTURE.md](MULTIPLAYER_ARCHITECTURE.md): longer write-up of the components and connection flow
- [TROUBLESHOOTING.md](TROUBLESHOOTING.md): what to check when the watches won't pair

## Ideas for later

- RSSI display for signal strength
- power saving modes
- more game modes
- more than 2 players (it is called battle royale, after all)
- configurable difficulty
