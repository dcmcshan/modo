#!/bin/bash

echo "Setting up Arduino libraries for T-Watch S3..."

# Check if Arduino libraries directory exists
ARDUINO_LIBRARIES="$HOME/Documents/Arduino/libraries"

if [ ! -d "$ARDUINO_LIBRARIES" ]; then
    echo "Creating Arduino libraries directory..."
    mkdir -p "$ARDUINO_LIBRARIES"
fi

# Copy all third-party libraries
echo "Copying LilyGoLib-ThirdParty libraries..."
cp -r LilyGoLib-ThirdParty/* "$ARDUINO_LIBRARIES/"

# Copy LilyGoLib if it exists
if [ -d "LilyGoLib" ]; then
    echo "Copying LilyGoLib..."
    cp -r LilyGoLib "$ARDUINO_LIBRARIES/"
fi

# Copy TFT_eSPI setup file
echo "Setting up TFT_eSPI configuration..."
if [ -f "LilyGoLib/extras/Setup212_LilyGo_T_Watch_S3.h" ]; then
    TFT_ESPI_DIR="$ARDUINO_LIBRARIES/TFT_eSPI"
    if [ -d "$TFT_ESPI_DIR" ]; then
        # Create User_Setups directory if it doesn't exist
        mkdir -p "$TFT_ESPI_DIR/User_Setups"
        
        # Copy the setup file
        cp "LilyGoLib/extras/Setup212_LilyGo_T_Watch_S3.h" "$TFT_ESPI_DIR/User_Setups/"
        
        # Update User_Setup_Select.h
        if [ -f "$TFT_ESPI_DIR/User_Setup_Select.h" ]; then
            echo "Updating TFT_eSPI User_Setup_Select.h..."
            # Backup original file
            cp "$TFT_ESPI_DIR/User_Setup_Select.h" "$TFT_ESPI_DIR/User_Setup_Select.h.backup"
            
            # Comment out default setup and add T-Watch S3 setup
            sed -i '' 's/#include <User_Setup.h>/#\/\/#include <User_Setup.h>/' "$TFT_ESPI_DIR/User_Setup_Select.h"
            echo "#include <User_Setups/Setup212_LilyGo_T_Watch_S3.h>  // Setup file for LilyGo T-Watch S3" >> "$TFT_ESPI_DIR/User_Setup_Select.h"
        fi
    else
        echo "Warning: TFT_eSPI library not found. Please install it via Arduino Library Manager."
    fi
fi

echo "Library setup complete!"
echo ""
echo "⚠️  IMPORTANT: Library Version Warning"
echo "The installed libraries are specifically tested versions for T-Watch S3."
echo "DO NOT upgrade these libraries until you confirm the hardware is working."
echo "Arduino IDE will prompt for updates - ignore these until testing is complete."
echo ""
echo "Next steps:"
echo "1. Open Arduino IDE"
echo "2. Add ESP32 board support (version 3.3.0 or later)"
echo "3. Select board: LilyGo T-Watch S3"
echo "4. Upload a test sketch"
echo ""
echo "For detailed instructions, see ARDUINO_SETUP.md" 