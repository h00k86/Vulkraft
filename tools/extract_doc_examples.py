#!/usr/bin/env python3
"""Concatenate the ```c blocks of a Markdown page into one C file.

A block directly preceded by "<!-- esempio: non compilato -->" is skipped
(declarations repeated from headers, fragments needing other libraries)."""
import re
import sys

SKIP = '<!-- esempio: non compilato -->'


def extract(markdown: str) -> list[str]:
    blocks, lines, i = [], markdown.splitlines(), 0
    while i < len(lines):
        if lines[i].strip() == '```c':
            skipped = i > 0 and lines[i - 1].strip() == SKIP
            end = i + 1
            while end < len(lines) and lines[end].strip() != '```':
                end += 1
            if end == len(lines):
                raise SystemExit(f'unterminated code block at line {i + 1}')
            if not skipped:
                blocks.append((i + 2, '\n'.join(lines[i + 1:end])))
            i = end
        i += 1
    return blocks


def main() -> int:
    if len(sys.argv) != 3:
        raise SystemExit('usage: extract_doc_examples.py PAGE.md OUTPUT.c')
    page, output = sys.argv[1:]
    with open(page, encoding='utf-8') as f:
        blocks = extract(f.read())
    if not blocks:
        raise SystemExit(f'{page}: no C examples')
    with open(output, 'w', encoding='utf-8') as f:
        f.write(f'/* Generated from {page}; do not edit. */\n')
        for line, code in blocks:
            f.write(f'#line {line} "{page}"\n{code}\n')
    print(f'{page}: {len(blocks)} examples')
    return 0


if __name__ == '__main__':
    sys.exit(main())
