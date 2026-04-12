#!/bin/sh
set -e

BIN="$HOME/.local/bin/remap"
SERVICE_DIR="$HOME/.config/systemd/user"
SERVICE="$SERVICE_DIR/remap.service"

gcc -Wall -Wextra -std=c11 -O2 -o remap main.c

echo "Installing $BIN..."
mkdir -p "$HOME/.local/bin"
cp remap "$BIN"

echo "Creating service entry..."
mkdir -p "$SERVICE_DIR"
cp remap.service "$SERVICE"

systemctl --user daemon-reload
systemctl --user enable remap
systemctl --user restart remap
