# PocketQuest Core S3

A browser-first fantasy RPG hosted by the **M5Stack CoreS3**. Explore the Sunlit Forest, fight turn-based battles, and return to Oakwood. The handheld screen shows your potion pouch, HP, XP, focus, and journey status while you play in the browser.

## Play

1. Install the firmware from the [releases page](https://github.com/Withphildev/PocketQuest-Core-S3/releases).
2. Join the Wi-Fi network shown on the CoreS3. Use the password displayed on the handheld.
3. Open [http://192.168.4.1/play](http://192.168.4.1/play) on the connected phone or computer.

Press **Start** or tap the bottom of the CoreS3 screen to switch between the connection screen and inventory. Use **Up**, **Down**, or touch to inspect potion slots. Use potions in browser battles.

Use **Nova appearance** above the game to choose either Nova, including during battles and in fullscreen. The choice is cosmetic and the browser remembers it when local storage is available.

The adventure, art, music, and saves run locally. A microSD card and Internet access are optional for the device. The firmware targets the 16 MB CoreS3 with quad PSRAM. The inventory controls support Faces Gamepad3 and the CoreS3 touchscreen.

## Firmware files

| Download | Flash address | When to use it |
|---|---|---|
| `PocketQuest-Core-S3-v0.1.0-factory.bin` | `0x0000` | First installation. Includes the bootloader and partition table. **Overwrites existing internal settings and saves.** Back up the device first. |
| `PocketQuest-Core-S3-v0.1.0-app.bin` | `0x10000` | Update an existing PocketQuest Core S3 companion installation with the same partition layout. Writes the app partition and preserves its NVS save. |

In esptool, preserve the image's flash parameters. Use the address that matches the selected file. The game uses its own NVS save and starts a new journey on first launch.

## Build from source

Install PlatformIO and run:

```sh
pio run -e m5stack-cores3
```

The project pins the Arduino platform, M5Unified, and M5GFX in `platformio.ini`. It includes the MIT-licensed Core S3 SDK v0.2.0 source used by this build. Generated web headers are checked in so a normal build needs no browser assets from another repository. To rebuild the browser page after editing `web/route/index.html` or `web/route/app.js`, run:

```sh
python3 tools/build-browser-page.py
```

## Credits and scope

The browser engine, game rules, illustrations, and original *The Gentle Glade* recording come from [PocketQuest Mini v1.0.0](https://github.com/Withphildev/PocketQuestMini-S3/tree/v1.0.0). Some Mini and StickS3 labels remain in the early build. A Mini save import is outside this release. See [third-party and asset notices](THIRD_PARTY_NOTICES.md).
