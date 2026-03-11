# ESP32 TFT JPG Viewer

Display JPG images from an SD card on a TFT screen using an ESP32-S3. This PlatformIO project uses `TFT_eSPI` and `JPEGDecoder` to load JPEG images from a `/fruits` folder on the SD card and show them as a slideshow, changing image every 5 seconds.

## Features

- Runs on `ESP32-S3-DevKitC-1`
- Displays JPG images on a TFT screen
- Reads image files from SD card
- Automatically cycles through images every 5 seconds
- Uses shared SPI lines for TFT and SD card

## Hardware

- ESP32-S3
- SPI TFT display
- SD card module or TFT with SD card slot

## TFT Wiring

The TFT pins are configured in `TFT_eSPI/User_Setup.h` as:

| TFT Signal | ESP32-S3 Pin |
| --- | --- |
| `TFT_MISO` | `13` |
| `TFT_MOSI` | `11` |
| `TFT_SCLK` | `12` |
| `TFT_CS` | `37` |
| `TFT_DC` | `38` |
| `TFT_RST` | `39` |
| `TFT_LED` | `3V3` |

The TFT backlight LED is connected directly to `3V3`.

## SD Card Wiring

The SD card shares the same SPI bus as the TFT:

| SD Signal | ESP32-S3 Pin |
| --- | --- |
| `MISO` | `13` |
| `MOSI` | `11` |
| `SCLK` | `12` |
| `CS` | `10` |

## Software

- Framework: `Arduino`
- Platform: `espressif32`
- Board: `esp32-s3-devkitc-1`
- Libraries:
  - `bodmer/TFT_eSPI`
  - `bodmer/JPEGDecoder`

## SD Card Folder Layout

Create a folder named `fruits` on the SD card and place your JPG files inside it:

```text
/fruits/APPLE.jpg
/fruits/GRAPES.jpg
/fruits/ORANGE.jpg
```

The project scans the `/fruits` folder, stores the filenames in an array, builds the full path for each file, and displays them one by one on the TFT.

## Build And Upload

1. Open the project in PlatformIO.
2. Insert the SD card with JPG files inside the `/fruits` folder.
3. Connect the ESP32-S3 board.
4. Build and upload the project.
5. Open the serial monitor if you want to see debug output and loaded filenames.

## Notes

- This project is set up for JPG images.
- The slideshow interval is currently set to `5000` ms.
- If you want to use a different folder name or image interval, update `src/main.cpp`.
