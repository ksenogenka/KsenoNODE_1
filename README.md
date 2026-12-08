# KsenoNODE 1

KsenoNODE is an ESP32-based DIY multifunction device project.

This repository contains the firmware source code and supporting project files for the first generation of KsenoNODE.

## Project status

The project is under development. Features, hardware support, and setup instructions will be documented here as the firmware is prepared for release.

## Build environment

The project uses PlatformIO with the Arduino framework for ESP32.

Open the repository in VS Code with the PlatformIO extension and build the `esp32dev` environment.

## Repository layout

- `src/` — main firmware source code and application modules.
- `MicroApps/` — *(removed; its contents were already included in the main firmware source).*
- `platformio.ini` — PlatformIO project configuration.
- `.pio/` — project-local PlatformIO files, including customized libraries.

## Notes

Some libraries in `.pio/libdeps` contain local modifications, including added Russian font support. Keep these files when working with this repository.
