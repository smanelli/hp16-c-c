# HP 16C Programmer's Calculator - C Implementation

A C implementation of the legendary **HP 16C** programmer's calculator with a GTK4 GUI.

![C](https://img.shields.io/badge/C-99-blue.svg)
![GTK4](https://img.shields.io/badge/GTK-4-green.svg)
![License](https://img.shields.io/badge/License-MIT-yellow.svg)

## Features

- **RPN Stack**: 4-level stack (X, Y, Z, T) with Last X
- **Base Conversion**: HEX, DEC, OCT, BIN
- **Word Sizes**: 8, 16, 32, 64-bit operations
- **Bitwise**: AND, OR, XOR, NOT
- **Shifts**: SL, SR, RL, RR, RLC, RRC, ASR
- **Bit Manipulation**: Set/Clear/Test bit, Count bits, Masks
- **Programming Mode**: Labels, jumps, conditionals

## Build

### Prerequisites
- GCC
- GTK4 development libraries

```bash
# Arch Linux
sudo pacman -S gtk4

# Ubuntu/Debian
sudo apt install libgtk-4-dev

# Fedora
sudo dnf install gtk4-devel
```

### Compile & Run

```bash
make
./hp16c
```

## Project Structure

```
c-hp16c/
├── Makefile
├── src/
│   ├── engine.h      # Calculator API
│   ├── engine.c      # Core implementation
│   └── main.c        # GTK4 GUI
```

## License

MIT License
