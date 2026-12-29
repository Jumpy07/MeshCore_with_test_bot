# MeshCore for the Heltec V3: router, MQTT observer and test bot

One firmware for the **Heltec V3** that does three jobs at once:

- **Router (repeater):** relays MeshCore messages to extend the mesh.
- **MQTT observer:** publishes the packets it hears to MQTT brokers over Wi-Fi.
- **Test bot:** answers "test" messages on the public `#test` channel.

**[Download the latest release](https://github.com/Jumpy07/MeshCore_with_test_bot/releases/latest)**

This is an unofficial build, based on MeshCore 1.19.0 with the MQTT observer.

## The bot

Send a message starting with `test` on `#test`, and the bot replies with who sent it, which node received it and how many hops it took:

> 🤖 Bot: @[sender] received by NODE-NAME, 3 hops

- It replies at most once every 15 seconds, and once a minute to each sender.
- It ignores other bots.
- `bot` shows its state; `bot off` and `bot on` switch it. It is on again after a reboot.

Every node running this firmware answers each "test" it hears, so please don't run several in one area.

## Install

You need a Heltec V3 that already runs MeshCore repeater firmware with the standard 8 MB layout. For a new or blank board, first install the standard MQTT observer repeater firmware from the [MeshCore Observer Flasher](https://observer.gessaman.com/).

You also need [esptool](https://docs.espressif.com/projects/esptool/) 5. Replace `PORT` with your serial port, such as `COM3` or `/dev/ttyUSB0`.

1. Back up the board. The backup holds your passwords and the node's private key, so keep it private.

   ```
   esptool --chip esp32s3 --port PORT read-flash 0 0x800000 backup.bin
   ```

2. Flash the file from the release. Use the address `0x10000` exactly, and do not erase the flash: that keeps your existing settings.

   ```
   esptool --chip esp32s3 --port PORT write-flash 0x10000 heltec-v3-observer-test-bot-1.19.0.bin
   ```

To go back, write your backup to address `0`.

`ota update` installs the standard firmware, which does not have the bot.

## Set up

Skip this if your node is already set up. Otherwise connect over USB serial at 115200 baud.

**Router.** The radio settings must match the rest of your mesh:

```
set name MyNode
password <new admin password>
set radio <freq_MHz>,<bw_kHz>,<sf>,<cr>
```

**Observer:**

```
set wifi.ssid YourWiFiNetwork
set wifi.pwd YourWiFiPassword
set mqtt.iata <3-letter location code>
reboot
```

Then check it with `get mqtt.status`. On a new setup, the first two broker slots publish to Let's Mesh US and EU. Use `set mqtt1.preset none` and `set mqtt2.preset none` to turn them off.

More detail: [MQTT observer guide](./MQTT_IMPLEMENTATION.md) and [all commands](./docs/cli_commands.md).

## Build it yourself

With [PlatformIO](https://platformio.org/), from the `test-reply-bot` branch:

```
pio run -e Heltec_v3_repeater_observer_mqtt_bot
```

The bot is in [`TestBot.h`](./examples/simple_repeater/TestBot.h). The rest of the MeshCore source is here because the build needs it.

## Credits and licence

- [MeshCore](https://github.com/meshcore-dev/MeshCore), the original project
- [agessaman/MeshCore](https://github.com/agessaman/MeshCore), the MQTT observer firmware this is based on

Released under the [MIT License](./license.txt), the same as MeshCore. The bot is not part of those projects, so please don't report problems with it to them.
