#!/bin/bash

echo "Updating ESP32 Core to latest version..."

# Update the index first
echo "Updating package index..."
arduino-cli core update-index --additional-urls https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json

# Check current version
echo "Current ESP32 core versions:"
arduino-cli core list | grep esp32

# Try to upgrade with retry logic
echo "Attempting to upgrade ESP32 core..."
for i in {1..3}; do
    echo "Attempt $i of 3..."
    if arduino-cli core upgrade esp32:esp32 --additional-urls https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json; then
        echo "Successfully upgraded ESP32 core!"
        break
    else
        echo "Attempt $i failed. Retrying..."
        sleep 5
    fi
done

# Check final version
echo "Final ESP32 core versions:"
arduino-cli core list | grep esp32

echo "Update complete!" 