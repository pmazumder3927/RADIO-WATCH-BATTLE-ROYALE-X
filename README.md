# RADIO WATCH BATTLE ROYALE X

a little game i made during a short hackathon to test out LoRa and some embedded development. two LilyGo T-Watch S3s pair with each other over LoRa (915 MHz, no wifi or bluetooth), then you tilt your wrist to swing a ring of spikes onto a target arc. whoever hits it first gets the point, then a new target shows up.

only 2 players so far, despite the name.

## building

needs [PlatformIO](https://platformio.org/) and two T-Watch S3s with the SX1262 LoRa module.

```bash
pio run -e twatchs3 -t upload     # flash, then plug in the second watch and do it again
pio device monitor -b 115200      # optional, shows pairing over serial
```

turn both on and they find each other. if your region doesn't use 915 MHz, change `frequency` in `src/NetworkManager.h`.

## how it works

both watches broadcast discovery messages until they hear each other. the one with the higher random id becomes host, picks target angles and sends them over. they send heartbeats every second and go back to searching after 5 seconds of silence. the radio settings are in `src/NetworkManager.h` and the packet format is in `src/MessageTypes.h`.
