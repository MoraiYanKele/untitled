# FOC Motor Driver Upper Computer — Phase 1: Serial Communication

**Date:** 2026-03-28
**Scope:** Basic serial communication between Qt upper computer and FOC motor driver board

---

## Context

- Platform: Qt 6.11, Qt Widgets, QSerialPort, MinGW 64-bit, Windows
- Hardware: STM32 + USB-to-serial chip (CH340/CP2102)
- Developer background: C language, learning C++ through this project
- Target baud rate: 115200+, state reporting at 50–100 Hz

---

## Communication Protocol

### Frame Structure

```
+-------+-------+-----+-----+-----------+------+
| 0xAA  | 0x55  | CMD | LEN | DATA[LEN] | CRC8 |
+-------+-------+-----+-----+-----------+------+
```

- **Header**: Fixed `0xAA 0x55`, used to locate frame start in byte stream
- **CMD**: Command type, 1 byte
- **LEN**: Length of DATA section, 1 byte (0–255)
- **DATA**: Payload, variable length
- **CRC8**: Checksum over CMD + LEN + DATA bytes

### Command Table (initial)

| CMD    | Direction | Description         | DATA layout                          |
|--------|-----------|---------------------|--------------------------------------|
| `0x01` | PC → MCU  | Set target RPM      | `int32_t rpm` (4 bytes)              |
| `0x02` | PC → MCU  | Set target torque   | `float torque` (4 bytes)             |
| `0x03` | PC → MCU  | Enable/disable motor| `uint8_t enable` (1 byte, 0 or 1)   |
| `0x10` | PC → MCU  | Read config param   | `uint8_t param_id` (1 byte)          |
| `0x11` | PC → MCU  | Write config param  | `uint8_t param_id + float value` (5 bytes) |
| `0x81` | MCU → PC  | Realtime status     | `float rpm, float current, float temp` (12 bytes) |
| `0x82` | MCU → PC  | Config param reply  | `uint8_t param_id + float value` (5 bytes) |
| `0xFF` | MCU → PC  | Fault report        | `uint8_t fault_code` (1 byte)        |

Additional data fields (e.g. d/q axis currents, bus voltage, encoder angle) will be added in later phases.

### CRC8 Algorithm

Standard CRC8 (polynomial 0x07). Computed over CMD + LEN + DATA.

---

## Software Architecture

```
untitled/
├── main.cpp              # Qt entry point, unchanged
├── mainwindow.h/.cpp     # UI interaction logic
├── protocol.h/.cpp       # Frame packing, parsing, CRC8
└── serialworker.h/.cpp   # QSerialPort open/close/send/receive
```

### Module Responsibilities

**protocol**
- Stateless utility functions
- `buildFrame(cmd, data) → QByteArray`: pack a command into a byte frame
- `parseFrame(bytes) → ParsedFrame`: extract fields from a received byte buffer
- `crc8(data) → uint8_t`: compute checksum
- No Qt serial or UI dependencies — logic is reusable on STM32 side

**serialworker**
- Owns the `QSerialPort` instance
- Exposes `open(port, baud)`, `close()`, `sendFrame(QByteArray)`
- On data received: accumulates bytes, calls protocol to parse complete frames
- Emits Qt signals when a frame is parsed or an error occurs

**mainwindow**
- Owns the `SerialWorker` instance
- Reads UI controls (port, baud, cmd, data inputs)
- Connects button clicks to serialworker calls via Qt slots
- Connects serialworker signals to UI update slots (display received frames)

---

## UI Layout (Phase 1 — minimal)

```
┌─────────────────────────────────────────────────┐
│  FOC Motor Driver - Upper Computer               │
├──────────────────┬──────────────────────────────┤
│  Serial Config   │                              │
│  Port: [COM3 ▼]  │                              │
│  Baud: [115200▼] │   Receive area (read-only)   │
│  [Open]          │   Shows parsed frame content  │
│  [Close]         │                              │
├──────────────────┤                              │
│  Send            │                              │
│  CMD: [0x01  ]   │                              │
│  Data:[      ]   ├──────────────────────────────┤
│  [Send]          │   Status bar: connection state│
└──────────────────┴──────────────────────────────┘
```

Controls:
- Port combo box (auto-populated with available ports)
- Baud rate combo box (common values: 9600, 115200, 230400, 460800)
- Open / Close buttons
- CMD hex input field
- Data hex input field (space-separated bytes, e.g. `01 00 00 00`)
- Send button
- Receive text area (append-only log)
- Status bar showing connected/disconnected

---

## C++ Learning Points (integrated into implementation)

Concepts introduced naturally while building these three classes:

1. **Header/implementation file split** — `.h` declares, `.cpp` defines (same as C `.h`/`.c` but with class methods)
2. **Qt Signal & Slot** — Qt's callback mechanism; replaces function pointers; compiler-checked
3. **QByteArray** — Qt's byte buffer; more ergonomic than `uint8_t[]`
4. **RAII via constructors/destructors** — resource acquisition/release tied to object lifetime
5. **`std::vector` / `QVector`** — dynamic arrays

---

## Out of Scope (Phase 1)

- Real-time waveform plotting
- PID parameter tuning UI
- Data logging to file
- Multiple simultaneous connections
