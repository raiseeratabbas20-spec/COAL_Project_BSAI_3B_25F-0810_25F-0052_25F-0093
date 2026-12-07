# SUPER MARIO ENGINE (16-bit x86 Assembly — NASM + DOSBox)

A classic 16-bit Real Mode side-scrolling platform game written from scratch in x86 Assembly for **EL-2003 Computer Organization and Assembly Language** (FAST-NUCES, Chiniot-Faisalabad Campus, Fall 2026).

---

## Team Members (BSAI 3B — Group #02)
| Name | Roll Number | Modules & Source Files |
| :--- | :--- | :--- |
| **Seerat Abbas** | `25F-0810` | Program Skeleton, Memory Allocation, VGA Mode 13h, Frame Buffer, Sprites & 60×12 Level Map (`src/defs.inc`, `src/graphics.inc`, `src/assets.inc`) |
| **Ammar Haider** | `25F-0052` | Custom `INT 08h`/`INT 09h` ISRs, 8.8 Fixed-Point Physics, Axis-Separated Tile Collisions & Scrolling Camera (`src/interrupts.inc`, `src/physics.inc`) |
| **Abdul Wahab** | `25F-0093` | Goomba & Koopa Shell AI, `?` Blocks, Power-Ups, 32-Bit Score/HUD & 9-State Machine (`src/entities.inc`, `src/states.inc`, `src/mario.asm`) |

---

## Repository Structure
```text
COAL_Project_BSAI_3B_25F-0810_25F-0052_25F-0093/
├── src/
│   ├── mario.asm          # Main entry point, memory allocation & main loop
│   ├── defs.inc           # Constants, scan codes, structs & stack macros
│   ├── interrupts.inc     # Custom INT 08h PIT timer & INT 09h keyboard ISRs
│   ├── graphics.inc       # VGA Mode 13h frame buffer, clipping sprite blit & BIOS font
│   ├── physics.inc        # 8.8 fixed-point math, one-axis tile collisions & camera
│   ├── entities.inc       # Goomba, Koopa shells, stomp chains, blocks & mushrooms
│   ├── states.inc         # 32-bit score/HUD, 9-state jump table & UI screens
│   └── assets.inc         # 28-color VGA palette, sprites & 60x12 level layout
├── docs/
│   └── COAL_Project_BSAI_3B_25F-0810_25F-0052_25F-0093.docx
├── screenshots/           # All 14 DOSBox gameplay & milestone captures
├── build.bat              # NASM build script
├── .gitignore
└── README.md
```

---

## Controls
- **Left / Right Arrow:** Walk / Air-steer
- **Left Shift:** Sprint
- **Space / Up / Z / X / Ctrl:** Variable-height Jump
- **P:** Pause / Resume
- **Esc:** Return to Title Menu / Exit to DOS
- **Debug / Verification Keys:** `F1` (Time = 5s), `F2` (Coins = 99), `F3` (Super Mario)

---

## How to Build & Run (DOSBox 0.74-3+)
1. Open **DOSBox** and mount the repository directory:
   ```bat
   MOUNT C C:\COAL_Project_BSAI_3B_25F-0810_25F-0052_25F-0093
   C:
   ```
2. Assemble into a flat 16-bit `.COM` binary using NASM (or run `build.bat`):
   ```bat
   NASM -F BIN SRC\MARIO.ASM -O MARIO.COM
   ```
3. Run the game:
   ```bat
   MARIO.COM
   ```
