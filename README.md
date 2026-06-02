# Remap

A lightweight Linux utility that converts vendor-specific device buttons into standard keyboard events.

Originally created to restore functionality of special keys on a Huion graphics tablet after official driver updates broke their integration with Linux.

## Features

- Reads input events from supported devices
- Maps vendor-specific buttons to standard keyboard keys
- Works with graphics tablets and similar HID devices
- No desktop environment integration required
- Lightweight and dependency-free

## Use Case

Many devices expose extra buttons (volume, zoom, shortcuts, etc.) that are not recognized correctly by Linux applications or desktop environments.

Remap listens for those device-specific events and re-emits them as regular keyboard input, making them usable everywhere.

## Installation

```bash
git clone https://github.com/heli-82/device-remap
cd device-remap
chmod +x install.sh
./install.sh
```

## Running

As it is ment to be like driver, install script will add program to your `~/.local/bin` and its systemctl unit to `~/.config/systemd/user`, starting and enabling it  

## Supported Devices

Currently tested with Huion graphics tablets.

Support for additional devices can be added by extending the input mapping definitions.

## Why?

An update of the official Huion Linux driver caused the tablet's express keys to stop working.

Instead of relying on vendor software, this project provides a simple native Linux solution.

## License

MIT
