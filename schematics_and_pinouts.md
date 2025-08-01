# Modo: Schematics and Pinouts

## Component Schematics and Technical Specifications

### 1. ESP32-S3-LCD-1.47B (Grill Module)

#### Power Requirements
- **Input Voltage**: 5V via USB-C
- **Internal Voltage**: 3.3V (regulated internally)
- **Current Draw**: ~200-300mA typical operation
- **Peak Current**: ~500mA during WiFi transmission

#### Pinout Information
Based on typical ESP32-S3 development boards:

```
ESP32-S3-LCD-1.47B Pinout:
┌─────────────────────────────────────┐
│  USB-C Power Input (5V)             │
│                                     │
│  GPIO Pins Available:               │
│  - GPIO0-48 (various functions)     │
│  - SPI: MOSI, MISO, SCK, CS         │
│  - I2C: SDA, SCL                    │
│  - UART: TX, RX                     │
│  - Touch: Capacitive touch pins     │
│                                     │
│  Display Interface:                 │
│  - SPI interface to LCD             │
│  - Touch controller interface       │
│                                     │
│  Power Pins:                        │
│  - 3.3V (regulated output)          │
│  - GND                              │
└─────────────────────────────────────┘
```

#### Alternative Power Connection
If direct 3.3V connection is available:
- **Direct 3.3V Input**: Can bypass USB-C for battery operation
- **Voltage Range**: 3.0V - 3.6V
- **Current**: Same as above

### 2. ESP32-S3 Development Board (Bonnet Module)

#### Power Requirements
- **Input Voltage**: 3.3V - 5V (USB or direct)
- **Operating Voltage**: 3.3V
- **Current Draw**: ~100-200mA typical
- **Sleep Mode**: ~10-50μA

#### Typical Pinout
```
ESP32-S3 Development Board Pinout:
┌─────────────────────────────────────┐
│  Power Input:                       │
│  - VIN (3.3V-5V)                   │
│  - 3.3V (regulated output)          │
│  - GND                              │
│                                     │
│  GPIO Pins:                         │
│  - GPIO0-48 (configurable)          │
│  - Built-in LED (usually GPIO2)     │
│                                     │
│  Communication:                     │
│  - SPI: MOSI, MISO, SCK, CS         │
│  - I2C: SDA, SCL                    │
│  - UART: TX, RX                     │
│                                     │
│  Special Functions:                 │
│  - BOOT button                      │
│  - EN (Reset) button                │
│  - USB-C for programming            │
└─────────────────────────────────────┘
```

## Power Architecture Design

### Option 1: USB-C Power (Current Design)
```
Battery (3.7V) → Boost Converter (5V) → ESP32-S3-LCD-1.47B
                                    ↓
                              ESP32-S3 Dev Board (3.3V)
```

### Option 2: Direct 3.3V Power (Recommended)
```
Battery (3.7V) → Buck Converter (3.3V) → Both Modules
```

### Option 3: Hybrid Approach
```
Battery (3.7V) → Buck Converter (3.3V) → ESP32-S3 Dev Board
                                    ↓
                              ESP32-S3-LCD-1.47B (if 3.3V input available)
```

## Inter-Module Communication

### BLE Communication Pins
```
Module 1 (Grill)          Module 2 (Bonnet)
┌─────────────┐          ┌─────────────┐
│ ESP32-S3    │          │ ESP32-S3    │
│ BLE Radio   │◄────────►│ BLE Radio   │
│ (Internal)  │          │ (Internal)  │
└─────────────┘          └─────────────┘
```

### Optional Direct Communication
```
Module 1 (Grill)          Module 2 (Bonnet)
┌─────────────┐          ┌─────────────┐
│ UART TX     │─────────►│ UART RX     │
│ UART RX     │◄─────────│ UART TX     │
│ GND         │─────────►│ GND         │
└─────────────┘          └─────────────┘
```

## Component Integration Notes

### ESP32-S3-LCD-1.47B
- **Display Interface**: SPI-based LCD controller
- **Touch Interface**: Capacitive touch controller
- **Power Management**: Internal voltage regulation
- **Programming**: USB-C interface
- **Size**: ~40×40mm (approximate)

### ESP32-S3 Development Board
- **Standard Pinout**: Compatible with most ESP32-S3 boards
- **Power Flexibility**: Can accept 3.3V or 5V input
- **Programming**: USB-C interface
- **Size**: ~45×35mm (approximate)

## Recommended Power Solution

### For Production Design:
1. **Use Option 2 (Direct 3.3V)** if ESP32-S3-LCD-1.47B supports it
2. **Single Buck Converter**: 3.7V → 3.3V for both modules
3. **Power Sharing**: Bonnet module can provide power to grill module
4. **Battery Management**: Include protection circuit and charging

### Components Needed:
- **Buck Converter**: 3.7V to 3.3V (e.g., LM317 or switching regulator)
- **Battery Protection**: Overcharge/overdischarge protection
- **Charging Circuit**: USB-C charging for Li-ion battery
- **Power Distribution**: Connectors and wiring

## Next Steps

1. **Verify ESP32-S3-LCD-1.47B 3.3V Input**: Check if direct 3.3V connection is available
2. **Select Specific ESP32-S3 Board**: Choose exact model for bonnet module
3. **Design Power Circuit**: Create detailed power management schematic
4. **Prototype Integration**: Test power sharing between modules
5. **Optimize for Battery Life**: Implement power management strategies

## Resources

- [Waveshare ESP32-S3-LCD-1.47B Documentation](https://www.waveshare.com/esp32-s3-lcd-1.47b.htm)
- [ESP32-S3 Technical Reference Manual](https://www.espressif.com/sites/default/files/documentation/esp32-s3_technical_reference_manual_en.pdf)
- [ESP32-S3 Datasheet](https://www.espressif.com/sites/default/files/documentation/esp32-s3_datasheet_en.pdf) 