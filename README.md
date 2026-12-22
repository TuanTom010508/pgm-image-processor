# Raw PGM Image Processor & Matrix Manipulator

## Build (VS Code / MinGW GCC)
gcc -Wall -Wextra -Wpedantic -std=c11 -g main.c memory.c io.c transform.c -o pgm

## Usage
./pgm <input.pgm> <output.pgm> <operation> [value]

Operations: invert, flip_h, flip_v, rotate_cw, rotate_ccw, brightness <delta>, contrast <factor>.

## Notes
- Supports P2 (ASCII) and P5 (binary) with `#` comments and header validation.
- Dynamic 2D `unsigned char**` allocation/deallocation with rollback on failure.