# Multiplayer LoRa Game Troubleshooting Guide

## Setup Issues

### "No radio available!" or Compilation Errors

The T-Watch-S3 requires an external SX1262 LoRa module. The radio is initialized in NetworkManager with these pins:

- SCK: GPIO 3
- MISO: GPIO 4
- MOSI: GPIO 1
- CS: GPIO 5
- RST: GPIO 8
- BUSY: GPIO 7
- IRQ: GPIO 9

Make sure your LoRa module is properly connected to these pins.

## Connection Issues

### One device shows "Connected! Waiting" while the other is "Searching"

This usually means the acknowledgment message wasn't received. Try these steps:

1. **Reset both devices** - Power cycle both watches
2. **Check serial output** - Use `pio device monitor -b 115200` to see debug messages
3. **Verify player IDs** - Each device should show different player IDs
4. **Look for pairing messages**:
   - Device 1 should show: "Paired with player X, I am HOST/CLIENT"
   - Device 2 should show: "Paired with player Y, I am CLIENT/HOST"

### Both devices stuck at "Connected! Waiting"

This means they paired but ready messages aren't being exchanged:

1. **Check for "Sent READY message"** in serial output
2. **Check for "Received READY from player X"** messages
3. **Look for "Both players ready! Starting game..."** message

### Connection drops frequently

1. **Reduce distance** between devices
2. **Check antenna connections**
3. **Monitor RSSI** if available
4. **Check for interference** on 915 MHz

## Debug Serial Messages

### Successful Connection Flow

```
Device 1 (ID: 114):
- Local Player ID: 114
- Paired with player 152
- I am CLIENT
- Sent READY message
- Received READY from player 152
- Both players ready! Starting game...
- Received target angle: 45

Device 2 (ID: 152):
- Local Player ID: 152
- Paired with player 114
- I am HOST
- Sent READY message
- Received READY from player 114
- Both players ready! Starting game...
- Host generating first target...
- New target generated at angle: 45
```

### Common Issues

1. **Missing ACK**: If you see "Paired with player X" on one device but not the other, the ACK was lost
2. **Ready timeout**: If ready messages aren't received within 5 seconds, connection times out
3. **Wrong frequency**: Ensure both devices use same frequency (915 MHz default)

## Testing Tips

1. **Start with devices close together** (within 1 meter)
2. **Upload to one device at a time** to avoid confusion
3. **Use different USB ports** for monitoring both devices
4. **Clear and consistent power-on sequence**:
   - Power off both devices
   - Power on Device 1
   - Wait 2 seconds
   - Power on Device 2

## LoRa Settings

Current optimized settings for low latency:

- Bandwidth: 250 kHz
- Spreading Factor: 7
- Coding Rate: 4/5

For longer range (but higher latency):

- Bandwidth: 125 kHz
- Spreading Factor: 9
- Coding Rate: 4/7

## Additional Debugging

Add these defines to platformio.ini for more debug output:

```ini
build_flags =
    -D RADIOLIB_DEBUG
    -D RADIOLIB_VERBOSE
```

This will show detailed LoRa transmission information.
