# Modo: Detailed Schematics and Component Selection

## Power Architecture Schematic

### Recommended Power Solution (Option 2: Direct 3.3V)

```
┌─────────────────────────────────────────────────────────────┐
│                    MODO VEHICLE POWER SYSTEM                │
└─────────────────────────────────────────────────────────────┘

┌─────────────────┐    ┌─────────────────┐    ┌─────────────────┐
│   Li-ion        │    │   Buck          │    │   Power         │
│   Battery       │───►│   Converter     │───►│   Distribution  │
│   3.7V 1000mAh  │    │   3.7V→3.3V     │    │   Bus           │
└─────────────────┘    └─────────────────┘    └─────────────────┘
         │                       │                       │
         │                       │                       │
         ▼                       ▼                       ▼
┌─────────────────┐    ┌─────────────────┐    ┌─────────────────┐
│   Battery       │    │   Protection    │    │   Grill Module  │
│   Management    │    │   Circuit       │    │   ESP32-S3-LCD  │
│   & Charging    │    │   (OVP/UVP)     │    │   3.3V Input    │
└─────────────────┘    └─────────────────┘    └─────────────────┘
         │                       │                       │
         │                       │                       │
         ▼                       ▼                       ▼
┌─────────────────┐    ┌─────────────────┐    ┌─────────────────┐
│   USB-C         │    │   Voltage       │    │   Bonnet Module │
│   Charging      │    │   Monitoring    │    │   ESP32-S3 Dev  │
│   Circuit       │    │   & Control     │    │   3.3V Input    │
└─────────────────┘    └─────────────────┘    └─────────────────┘
```

## Component Specifications

### 1. Battery Management System

#### Recommended Components:
- **Battery**: 3.7V Li-ion 1000mAh (18650 or pouch cell)
- **Protection IC**: DW01A or similar (overcharge/overdischarge protection)
- **Charging IC**: TP4056 or MCP73831 (USB-C charging)
- **Buck Converter**: LM317 or MP2307 (3.7V → 3.3V)

#### Schematic:
```
Battery Management Circuit:
┌─────────────────────────────────────────────────────────────┐
│  USB-C Input (5V)                                           │
│         │                                                   │
│         ▼                                                   │
│  ┌─────────────┐    ┌─────────────┐    ┌─────────────┐     │
│  │   Charging  │───►│   Battery   │───►│   Protection│     │
│  │     IC      │    │   (3.7V)    │    │     IC      │     │
│  └─────────────┘    └─────────────┘    └─────────────┘     │
│         │                   │                   │           │
│         │                   │                   │           │
│         ▼                   ▼                   ▼           │
│  ┌─────────────┐    ┌─────────────┐    ┌─────────────┐     │
│  │   Status    │    │   Voltage   │    │   Buck      │     │
│  │     LED     │    │   Monitor   │    │ Converter   │     │
│  └─────────────┘    └─────────────┘    └─────────────┘     │
│                                                   │         │
│                                                   ▼         │
│                                            ┌─────────────┐  │
│                                            │   3.3V      │  │
│                                            │   Output    │  │
│                                            └─────────────┘  │
└─────────────────────────────────────────────────────────────┘
```

### 2. ESP32-S3-LCD-1.47B Power Interface

#### Power Connection Options:

**Option A: Direct 3.3V (if available)**
```
3.3V Power Bus ──► ESP32-S3-LCD-1.47B 3.3V Pin
GND ────────────► ESP32-S3-LCD-1.47B GND Pin
```

**Option B: USB-C Power (fallback)**
```
3.7V Battery ──► Boost Converter (5V) ──► USB-C Connector ──► ESP32-S3-LCD-1.47B
```

#### Pinout for Power Connection:
```
ESP32-S3-LCD-1.47B Power Pins:
┌─────────────────────────────────────┐
│  Power Input Options:               │
│                                     │
│  Option A (Direct 3.3V):            │
│  - 3.3V_IN (if available)           │
│  - GND                              │
│                                     │
│  Option B (USB-C):                  │
│  - USB-C VBUS (5V)                  │
│  - USB-C GND                        │
│                                     │
│  Power Output:                      │
│  - 3.3V_OUT (regulated)             │
│  - GND                              │
└─────────────────────────────────────┘
```

### 3. ESP32-S3 Development Board Power Interface

#### Standard Power Connection:
```
3.3V Power Bus ──► ESP32-S3 Dev Board VIN (3.3V)
GND ────────────► ESP32-S3 Dev Board GND
```

#### Pinout:
```
ESP32-S3 Development Board Power Pins:
┌─────────────────────────────────────┐
│  Power Input:                       │
│  - VIN (3.3V-5V input)              │
│  - 3.3V (regulated output)          │
│  - GND                              │
│                                     │
│  Programming:                       │
│  - USB-C (5V for programming)       │
│  - USB-C GND                        │
└─────────────────────────────────────┘
```

## Inter-Module Communication Schematic

### BLE Communication (Primary)
```
┌─────────────────────────────────────────────────────────────┐
│                    BLE COMMUNICATION                        │
└─────────────────────────────────────────────────────────────┘

┌─────────────────┐                    ┌─────────────────┐
│   Grill Module  │                    │   Bonnet Module │
│   ESP32-S3-LCD  │                    │   ESP32-S3 Dev  │
│                 │                    │                 │
│  ┌─────────────┐│                    │┌─────────────┐  │
│  │   BLE       ││◄──────────────────►││   BLE       │  │
│  │   Radio     ││                    ││   Radio     │  │
│  └─────────────┘│                    │└─────────────┘  │
└─────────────────┘                    └─────────────────┘
```

### UART Communication (Backup)
```
┌─────────────────────────────────────────────────────────────┐
│                    UART COMMUNICATION                       │
└─────────────────────────────────────────────────────────────┘

┌─────────────────┐                    ┌─────────────────┐
│   Grill Module  │                    │   Bonnet Module │
│   ESP32-S3-LCD  │                    │   ESP32-S3 Dev  │
│                 │                    │                 │
│  ┌─────────────┐│                    │┌─────────────┐  │
│  │   UART TX   ││───────────────────►││   UART RX   │  │
│  │   UART RX   ││◄───────────────────││   UART TX   │  │
│  │   GND       ││───────────────────►││   GND       │  │
│  └─────────────┘│                    │└─────────────┘  │
└─────────────────┘                    └─────────────────┘
```

## Component Recommendations

### Power Management Components:

#### 1. Buck Converter
- **Part**: MP2307DN-LF-Z or LM317
- **Input**: 3.7V
- **Output**: 3.3V
- **Current**: 1A
- **Efficiency**: >90%

#### 2. Battery Protection
- **Part**: DW01A + 8205A
- **Overcharge**: 4.25V
- **Overdischarge**: 2.5V
- **Overcurrent**: 3A

#### 3. Charging Circuit
- **Part**: TP4056 or MCP73831
- **Input**: USB-C 5V
- **Output**: 4.2V (Li-ion charging)
- **Current**: 1A

#### 4. Connectors
- **Power**: JST XH 2-pin
- **Data**: JST XH 4-pin
- **USB**: USB-C receptacle

### Cost Breakdown for Power System:
- **Buck Converter**: $1.50
- **Battery Protection**: $0.80
- **Charging Circuit**: $1.20
- **Connectors**: $1.00
- **PCB & Assembly**: $3.00
- **Total**: $7.50

## Integration Notes

### Critical Design Considerations:

1. **Power Sequencing**: Ensure proper startup sequence
2. **Ground Isolation**: Common ground between modules
3. **EMI Protection**: Filtering for BLE communication
4. **Thermal Management**: Heat dissipation for buck converter
5. **Safety**: Overcurrent protection and thermal shutdown

### Testing Points:
- **Battery Voltage**: Monitor at battery terminals
- **3.3V Rail**: Verify stable 3.3V output
- **Current Draw**: Measure power consumption
- **Communication**: Test BLE and UART links
- **Charging**: Verify USB-C charging functionality

## Next Steps for Implementation:

1. **Verify ESP32-S3-LCD-1.47B 3.3V Input Capability**
2. **Select Specific ESP32-S3 Development Board Model**
3. **Design PCB for Power Management Circuit**
4. **Prototype Power System Integration**
5. **Test Power Efficiency and Battery Life**
6. **Validate Communication Reliability** 