"""Checks the Russian translations against the English they came from.

reports/ru-*.txt hold the fork's translations, each line `<English><TAB><Russian>`.
This prints every translation that is longer than its English (a soft word of
warning), more than 10% longer (a failure), or that lost a format token, an
ImGui id, a [BTN_*] token or a brand name; and it exits 1 while any such failure
stands.

    python tools/check_ru.py pairs reports/ru-launcher-ui.txt reports/ru-src.txt...
    python tools/check_ru.py report reports/en-<name>.txt <english source files...>
"""

import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
STRING = re.compile(r'"((?:[^"\\]|\\.)*)"')
TECH = re.compile(r'(\.py|\.dll|\.exe|\.ini|\.json|\.acf|\.item|\.spidy|\.lnk|\.log|\.tsv|\.md|'
                  r'tools/|build/|reports/|fonts|imgui|\.hpp|PICTURE_|FONT_|USERPROFILE|LOCALAPPDATA|'
                  r'ProgramFiles|InstallPath|InstallLocation|SteamPath|ActiveRuntime|EXPECTED_|'
                  r'WindowsApps|ProgramData|appmanifest_|openvr|steamxr_|vcruntime|msvcp|https?://|'
                  r'ko-fi\.com|discord\.gg|zipfile|tar\.exe|python|NUL|UTF-16|spidy_|'
                  r'Spider-Man\.exe|Microsoft Corporation|api\.github)')
SKIP = {'Spidy', 'Spidy VR', 'Steam', 'Epic Games Store', 'Discord', 'Ko-fi', 'FREE', 'SPIDY',
        "Marvel's Spider-Man Remastered", 'Spider-Man.exe', 'Quest 3', 'Virtual Desktop', 'Spidy VR.lnk'}
BRANDS = ['NVIDIA', 'DLSS', 'AMD', 'SteamVR', 'OpenXR', 'bHaptics', 'Quest 3', 'Discord', 'Ko-fi',
          'GitHub', 'Steam', 'Epic Games Store', 'Spidy', 'Virtual Desktop', 'Microsoft', 'Windows',
          'Python', 'DirectX', 'Oculus', 'Meta', 'Valve', 'Pimax', 'Varjo', 'Reverb', 'PSVR2',
          'PS VR2', 'Firefox', 'Spotify', 'Xbox', 'DualSense', 'DualShock', 'Spider-Man', 'Marvel',
          'Barlow', 'Golos', 'Roboto', 'Balsamiq', 'ImGui']
LOST_OK = {'Barlow', 'Comic Neue'}  # the fork's Cyrillic fonts replace the English-only ones
FORMAT = re.compile(r'%[-+#0]*\d*(?:\.\d+)?[diufFeEgGxXos%]')
TOKEN = re.compile(r'##[A-Za-z0-9_]+|\[[A-Z][A-Z0-9_]*\]')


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


def report(paths):
    seen, rows = set(), []
    for name in paths:
        text = pathlib.Path(name).read_text('utf-8')
        for group in groups(text):
            joined = ''.join(match.group(1) for match in group)
            if joined in seen or not re.search(r'[A-Za-z]{3,}', joined):
                continue
            if joined in SKIP or TECH.search(joined) or joined.startswith('##'):
                continue
            if re.fullmatch(r'\\x[0-9A-Fa-f]{2}(\\x[0-9A-Fa-f]{2})*', joined):
                continue
            seen.add(joined)
            rows.append(f'{name}:{text.count(chr(10), 0, group[0].start()) + 1}\t{joined}')
    return rows


def unescape(literal):
    out, i = [], 0
    while i < len(literal):
        if literal[i] == '\\' and i + 1 < len(literal):
            nxt = literal[i + 1]
            if nxt in 'nt"\\':
                out.append({'n': '\n', 't': '\t'}.get(nxt, nxt))
                i += 2
                continue
            if nxt == 'x' and i + 3 < len(literal):
                out.append(chr(int(literal[i + 2:i + 4], 16)))
                i += 4
                continue
        out.append(literal[i])
        i += 1
    return ''.join(out)


def check(english, russian, limit):
    problems = []
    en, ru = unescape(english), unescape(russian)
    if len(en) >= 5 and len(ru) > len(en) * (1 + limit):
        problems.append(f'longer by {(len(ru) / len(en) - 1) * 100:.0f}% over the {limit:.0%} limit')
    if sorted(FORMAT.findall(en)) != sorted(FORMAT.findall(ru)):
        problems.append(f'format tokens: {sorted(set(FORMAT.findall(en)) ^ set(FORMAT.findall(ru)))}')
    if TOKEN.findall(en) or TOKEN.findall(ru):
        if sorted(TOKEN.findall(en)) != sorted(TOKEN.findall(ru)):
            problems.append(f'tokens: {sorted(TOKEN.findall(en))} vs {sorted(TOKEN.findall(ru))}')
    missing = [b for b in BRANDS if b in en and b not in ru and b not in LOST_OK]
    if missing:
        problems.append(f'brands lost: {missing}')
    if sorted(re.findall(r'\d+', en)) != sorted(re.findall(r'\d+', ru)):
        problems.append(f'numbers differ: {sorted(set(re.findall(r"\d+", en)) ^ set(re.findall(r"\d+", ru)))}')
    if en.count('\n') != ru.count('\n'):
        problems.append('newlines differ')
    return problems, len(en), len(ru)


def main():
    sys.stdout.reconfigure(encoding='utf-8')
    if len(sys.argv) < 3:
        print(__doc__)
        return 2
    mode = sys.argv[1]
    if mode == 'report':
        if len(sys.argv) < 4:
            print(__doc__)
            return 2
        rows = report(sys.argv[3:])
        pathlib.Path(sys.argv[2]).write_text('\n'.join(rows) + '\n', 'utf-8')
        print(f'{len(rows)} groups in {sys.argv[2]}')
        return 0
    if mode != 'pairs':
        print(__doc__)
        return 2
    limit = 0.10
    names = sys.argv[2:]
    if names and names[0] == '--max':
        limit = float(names[1].rstrip('%')) / 100
        names = names[2:]
    hard = soft = 0
    for name in names:
        for line in pathlib.Path(name).read_text('utf-8').splitlines():
            if not line or '\t' not in line:
                continue
            english, russian = line.split('\t', 1)
            problems, en_len, ru_len = check(english, russian, limit)
            if not problems:
                continue
            if all(p.startswith('longer') for p in problems):
                soft += 1
            else:
                hard += 1
            print(f'{name} ({en_len}->{ru_len}): {"; ".join(problems)}')
            print(f'  EN: {english[:130]}')
            print(f'  RU: {russian[:130]}')
    print(f'{soft} over the length limit, {hard} with a lost token or brand')
    return 1 if hard else 0


if __name__ == '__main__':
    sys.exit(main())
