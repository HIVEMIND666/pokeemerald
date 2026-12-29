#!/usr/bin/env python3
"""Makes x86 lay out the game's structs exactly like the GBA compiler does.

The GBA compiler gives every struct and union an alignment of at least 4, so a
struct of three u8s takes 4 bytes there but 3 on x86. Matching it keeps save
files interchangeable with GBA emulators, and keeps any code that depends on a
struct's size working.

Reads preprocessed C on stdin. System headers are left alone, since they must
match the C library.
"""
import re
import sys

STRUCT = re.compile(r'\b(struct|union)(\s+\w+)?(\s*\{)')
MARKER = re.compile(r'^# \d+ "([^"]*)"')


PACKED = re.compile(r'\s*__attribute__\s*\(\(\s*packed')


def is_packed(text, start):
    """Tells if the struct body that opens before `start` ends in "packed"."""
    depth = 1
    for i in range(start, len(text)):
        if text[i] == '{':
            depth += 1
        elif text[i] == '}':
            depth -= 1
            if depth == 0:
                return PACKED.match(text, i + 1) is not None
    return False


def convert(chunk):
    any_packed = 'packed' in chunk

    def align(match):
        if any_packed and is_packed(chunk, match.end()):
            return match[0]
        return f'{match[1]} __attribute__((aligned(4))){match[2] or ""}{match[3]}'

    return STRUCT.sub(align, chunk)


def main():
    out = []
    chunk = []
    system = False

    def flush():
        text = ''.join(chunk)
        out.append(text if system else convert(text))
        chunk.clear()

    for line in sys.stdin:
        match = MARKER.match(line)
        if match:
            now_system = match[1].startswith('/')
            if now_system != system:
                flush()
                system = now_system
        chunk.append(line)
    flush()
    sys.stdout.write(''.join(out))


main()
