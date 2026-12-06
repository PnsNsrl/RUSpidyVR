"""Rebuilds reports/ru-*.txt, the fork's canonical English->Russian string pairs,
from the current sources against the pristine English ones (upstream v0.8.8).

    python tools/sync_pairs.py <english file> <russian file> <pairs out> [...]
"""

import difflib
import pathlib
import re
import sys

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
STRING = re.compile(r'"((?:[^"\\]|\\.)*)"')


def groups(text):
    matches = list(STRING.finditer(text))
    result, current = [], []
    for match in matches:
        if current and text[current[-1].end():match.start()].strip() == '':
            current.append(match)
            continue
        if current:
            result.append(current)
        current = [match]
    if current:
        result.append(current)
    return result


def literal(group):
    return ''.join(match.group(1) for match in group)


def pairs(en_path, ru_path, out_path):
    en = groups(pathlib.Path(en_path).read_text('utf-8'))
    ru = groups(pathlib.Path(ru_path).read_text('utf-8'))
    rows = []
    for op in difflib.SequenceMatcher(None, [literal(g) for g in en], [literal(g) for g in ru],
                                      autojunk=False).get_opcodes():
        if op[0] == 'equal':
            continue
        a = [literal(g) for g in en[op[1]:op[2]]]
        b = [literal(g) for g in ru[op[3]:op[4]]]
        if op[0] == 'delete':
            rows.append(('\t'.join(a), ''))
            continue
        if op[0] == 'insert':
            rows.append(('', '\t'.join(b)))
            continue
        if len(a) == len(b):
            rows += list(zip(a, b))
        else:
            rows.append((''.join(a), ''.join(b)))
    pathlib.Path(out_path).write_text(
        '\n'.join(f'{a}\t{b}' for a, b in rows) + '\n', 'utf-8', newline='\n')
    replaced = sum(1 for a, b in rows if a and b)
    print(f'{out_path}: {replaced} pairs, {sum(1 for a, b in rows if not a or not b)} unmatched')
    return rows


if __name__ == '__main__':
    sys.stdout.reconfigure(encoding='utf-8')
    for i in range(1, len(sys.argv), 3):
        pairs(*sys.argv[i:i + 3])
