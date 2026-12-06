import pathlib
import re
import sys

STRING = re.compile(r'"((?:[^"\\]|\\.)*)"')
TECH = re.compile(r'(\\.py|\\.dll|\\.exe|\\.ini|\\.json|\\.acf|\\.item|\\.spidy|\\.lnk|\\.log|\\.tsv|\\.md|'
                  r'tools/|build/|reports/|fonts|imgui|\\.hpp|PICTURE_|FONT_|USERPROFILE|LOCALAPPDATA|'
                  r'ProgramFiles|InstallPath|InstallLocation|SteamPath|ActiveRuntime|EXPECTED_|'
                  r'WindowsApps|ProgramData|appmanifest_|openvr|steamxr_|vcruntime|msvcp|https?://|'
                  r'ko-fi\\.com|discord\\.gg|zipfile|tar\\.exe|python|NUL|UTF-16|spidy_|'
                  r'Spider-Man\\.exe|Microsoft Corporation|api\\.github)')
SKIP = {
    'Spidy', 'Spidy VR', 'Steam', 'Epic Games Store', 'Discord', 'Ko-fi', 'FREE', 'SPIDY',
    "Marvel's Spider-Man Remastered", 'Spider-Man.exe', 'Quest 3', 'Virtual Desktop', 'Spidy VR.lnk',
}


def line_of(text, position):
    return text.count('\n', 0, position) + 1


def groups(text):
    matches = list(STRING.finditer(text))
    result = []
    current = []
    for match in matches:
        if current:
            gap = text[current[-1].end():match.start()]
            if gap.strip() == '':
                current.append(match)
                continue
            result.append(current)
            current = [match]
        else:
            current = [match]
    if current:
        result.append(current)
    return result


def main():
    files = sys.argv[1:] or ['apps/launcher/ui.cpp']
    seen = set()
    rows = []
    for name in files:
        text = pathlib.Path(name).read_text('utf-8')
        for group in groups(text):
            parts = [match.group(1) for match in group]
            joined = ''.join(parts)
            if joined in seen:
                continue
            if not re.search(r'[A-Za-z]{3,}', joined):
                continue
            if joined in SKIP or TECH.search(joined) or joined.startswith('##'):
                continue
            if re.fullmatch(r'\\x[0-9A-Fa-f]{2}(\\x[0-9A-Fa-f]{2})*', joined):
                continue
            seen.add(joined)
            rows.append((name, line_of(text, group[0].start()), joined, parts))
    with open('reports/launcher-runs.txt', 'w', encoding='utf-8') as f:
        for name, number, joined, parts in rows:
            f.write(f'{name}:{number}\t{joined}\n')
    print(len(rows), 'groups')


if __name__ == '__main__':
    main()
