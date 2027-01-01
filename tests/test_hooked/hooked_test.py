"""Checks the list in games12/hooked.h against the translated programs, which are made from your own copies.

    python3 tests/test_hooked/hooked_test.py FOLDER     (FOLDER: slug-private/translated)

Each listed place has to lie in the same block as its entry, and each place where a tool looks at a game's program has to
be an entry itself or be in the list.
"""
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
GAMES = {'SLUG_MS1': ('1', 'ms1'), 'SLUG_MS2': ('2', 'ms2'), 'SLUG_MSX': ('x', 'msx')}
FURTHEST = 64  # bytes from an instruction with a label to one without, which lies in the same block


def listed():
    text = (ROOT / 'games12/hooked.h').read_text()
    parts = re.split(r'#(?:el)?if SLUG_GAME == (SLUG_\w+)', text.split('kInside[] = {')[1].split('#endif')[0])
    return {game: [(int(place, 16), int(entry, 16)) for place, entry in re.findall(r'\{(0x\w+), (0x\w+)\}', rows)]
            for game, rows in zip(parts[1::2], parts[2::2])}


def looked_at(folder):
    text = (ROOT / 'games12' / folder / 'game.cpp').read_text()
    values = dict(re.findall(r'\b(k\w+Pc) = (0x[0-9A-Fa-f]+)', text))
    return {name: int(values[name], 16) for name in re.findall(r'AddHook\((k\w+Pc)', text)}


def translated(folder):
    entries = {int(at, 16) for at in re.findall(r'\{0x([0-9A-F]+)u, r_', (folder / 'recomp_table.c').read_text())}
    blocks = {}
    for source in sorted(folder.glob('recomp_[0-9]*.c')):
        for block, label in re.findall(r'^void f_([0-9A-F]+)\(uint32_t|^L_([0-9A-F]+):', source.read_text(), re.M):
            if block:
                now = int(block, 16)
            else:
                blocks[int(label, 16)] = now
    return entries, blocks


def block_of(blocks, place):
    return next((blocks[at] for at in range(place, place - FURTHEST, -2) if at in blocks), None)


def main():
    rows, wrong = listed(), 0
    for game, (name, folder) in GAMES.items():
        entries, blocks = translated(Path(sys.argv[1]) / name)
        for place, entry in rows[game]:
            if entry not in entries or block_of(blocks, place) != blocks[entry]:
                wrong += 1
                print(f'FAIL {game}: {place:06X} is not in the block of {entry:06X}')
        known = entries | {place for place, _ in rows[game]}
        for what, place in looked_at(folder).items():
            if place not in known:
                wrong += 1
                print(f'FAIL {game}: {what} {place:06X} is not listed')
        print(f'{game}: {len(rows[game])} listed')
    print('FAIL' if wrong else 'PASS')
    return bool(wrong)


if __name__ == '__main__':
    sys.exit(main())
