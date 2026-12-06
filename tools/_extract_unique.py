import pathlib
import re

FILES = ['apps/launcher/ui.cpp', 'apps/launcher/system.cpp', 'apps/launcher/update.cpp', 'apps/launcher/main.cpp']
PATTERN = re.compile(r'"((?:[^"\\]|\\.)*)"')
BACKSLASH = chr(92)
NON_UI = re.compile(r'^[a-z0-9_.:/\\-]+$')
TECH = re.compile(r'(\.py|\.dll|\.exe|\.ini|\.json|\.acf|\.item|\.spidy|\.lnk|\.log|\.tsv|\.md|\.ico|\.ttf|'
                  r'tools/|build/|reports/|fonts|imgui|ui\.hpp|system\.hpp|update\.hpp|SpidyLauncher|FONT_|'
                  r'PICTURE_|USERPROFILE|LOCALAPPDATA|ProgramFiles|InstallPath|InstallLocation|SteamPath|'
                  r'ActiveRuntime|EXPECTED_|WindowsApps|ProgramData|Programs|appmanifest_|openvr|steamxr_|'
                  r'vcruntime|msvcp|/install |--[a-z]|-B |-X | -u |href|https?://|ko-fi\.com|discord\.gg|'
                  r'[A-Za-z0-9_]+=[^ ]*$|zipfile|tar\.exe|python|NUL|UTF-16|spidy_|Spider-Man\.exe|'
                  r'Marvel.s Spider-Man Remastered$|Microsoft Corporation|api\.github|SpidyLauncher/)')
SKIP = {
    'Spidy', 'Spidy VR', 'Steam', 'Epic Games Store', 'Discord', 'Ko-fi', 'FREE', 'SPIDY',
    'Marvel\'s Spider-Man Remastered', 'Spider-Man.exe', 'Quest 3', 'Virtual Desktop', 'Spidy VR.lnk',
}
LOG_MARKERS = {'Rendering ', 'Render memory:', 'Starting Spider-Man', 'Using the running game', 'Closing Spider-Man',
               'Headset available: ', 'Checking this PC...'}


def main():
    seen = set()
    rows = []
    for name in FILES:
        text = pathlib.Path(name).read_text('utf-8')
        for number, line in enumerate(text.splitlines(), 1):
            for match in PATTERN.finditer(line):
                literal = match.group(1)
                if BACKSLASH in literal or literal in seen:
                    continue
                seen.add(literal)
                if not re.search(r'[A-Za-z]{3,}', literal):
                    continue
                if literal.startswith('##') or literal in SKIP or literal in LOG_MARKERS:
                    continue
                if NON_UI.match(literal) or TECH.search(literal):
                    continue
                rows.append((name, number, literal))
    with open('reports/launcher-unique.txt', 'w', encoding='utf-8') as f:
        for name, number, literal in rows:
            f.write(f'{name}:{number}\t{literal}\n')
    print(len(rows), 'unique strings')


if __name__ == '__main__':
    main()
