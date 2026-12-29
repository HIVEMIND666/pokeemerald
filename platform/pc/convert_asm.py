#!/usr/bin/env python3
"""Converts the game's ARM-flavored data assembly so the x86 assembler accepts it.

Only data files go through this (scripts, maps, songs). They contain no ARM
code, just directives that the two assemblers spell differently.

usage: convert_asm.py [-I DIR]... [FILE] < input > output
"""
import re
import sys

INCLUDE = re.compile(r'^\s*\.include\s+"([^"]+)"')
# Directives that only describe ARM code or ELF symbol metadata.
DROP = re.compile(r'^\s*\.(thumb|arm|thumb_func|syntax|type|size|cpu|pool|code)\b')
SECTION = re.compile(r'^\s*\.section\s+(\.?\w+)')
RENAMES = [
    (re.compile(r'(^|[\s:])\.align\s+(\d+)(\s*,\s*0)?'), r'\1.p2align \2'),
    (re.compile(r'(^|[\s:])\.word\b'), r'\1.4byte'),
    (re.compile(r'(^|[\s:])\.hword\b'), r'\1.2byte'),
]


def strip_comment(line):
    """Removes an @ comment. Skips \\@ (a macro counter) and quoted text."""
    quoted = False
    for i, c in enumerate(line):
        if c == '"' and (i == 0 or line[i - 1] != '\\'):
            quoted = not quoted
        elif c == '@' and not quoted and (i == 0 or line[i - 1] != '\\'):
            return line[:i]
    return line


def convert(lines, include_dirs, out):
    for line in lines:
        line = line.rstrip('\n')
        # Line markers from the C preprocessor.
        if line.startswith('#'):
            continue
        if '@' in line:
            line = strip_comment(line)
        match = INCLUDE.match(line)
        if match:
            for directory in include_dirs + ['.']:
                try:
                    with open(f'{directory}/{match[1]}', encoding='utf-8') as f:
                        convert(f, include_dirs, out)
                    break
                except FileNotFoundError:
                    continue
            else:
                sys.exit(f'convert_asm.py: cannot find {match[1]}')
            continue
        if DROP.match(line):
            continue
        # Everything is data. Keeping it writable matches the GBA, where stray
        # writes to ROM are ignored rather than fatal.
        if SECTION.match(line):
            line = '\t.data'
        elif '.' in line:
            for pattern, replacement in RENAMES:
                line = pattern.sub(replacement, line)
        out.append(line)


def main():
    include_dirs = []
    source = None
    args = iter(sys.argv[1:])
    for arg in args:
        if arg == '-I':
            include_dirs.append(next(args))
        else:
            source = arg
    out = []
    stream = open(source, encoding='utf-8') if source else sys.stdin
    convert(stream, include_dirs, out)
    print('\n'.join(out))


main()
