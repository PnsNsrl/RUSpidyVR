import pathlib
import re

FILES = ['apps/launcher/ui.cpp', 'apps/launcher/system.cpp', 'apps/launcher/update.cpp', 'apps/launcher/main.cpp']
PATTERN = re.compile(r'"((?:[^"\\]|\\.)*)"')
BACKSLASH = chr(92)


def main():
    out = []
    for name in FILES:
        text = pathlib.Path(name).read_text('utf-8')
        for number, line in enumerate(text.splitlines(), 1):
            for match in PATTERN.finditer(line):
                literal = match.group(1)
                if BACKSLASH in literal:
                    continue
                if re.search(r'[A-Za-z]{3,}', literal) and not literal.startswith('##'):
                    out.append((name, number, literal))
    with open('reports/launcher-strings.txt', 'w', encoding='utf-8') as f:
        for name, number, literal in out:
            f.write(f'{name}:{number}\t{literal}\n')
    print(len(out), 'strings')


if __name__ == '__main__':
    main()
