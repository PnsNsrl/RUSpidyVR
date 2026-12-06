import pathlib
import re
import sys

STRING = re.compile(r'"((?:[^"\\]|\\.)*)"')
REPORT = pathlib.Path('reports/launcher-runs.txt')
MAPS = ['reports/launcher-ru-a.txt', 'reports/launcher-ru-b.txt']


def load_map(names):
    report = REPORT.read_text('utf-8').splitlines()
    translations = {}
    for name in names:
        for line in pathlib.Path(name).read_text('utf-8').splitlines():
            if not line or '\t' not in line:
                continue
            index, text = line.split('\t', 1)
            translations[int(index)] = text
    result = {}
    for index, translation in translations.items():
        english = report[index - 1].split('\t', 1)[1]
        result[english] = translation
    return result


def groups(text):
    matches = list(STRING.finditer(text))
    result = []
    current = []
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


def escape(text):
    text = text.replace('\\', '\\\\')
    text = text.replace('\\\\n', '\\n')
    text = text.replace('\\\\t', '\\t')
    return text.replace('"', '\\"')


def main():
    target = pathlib.Path(sys.argv[1])
    mapping = load_map(sys.argv[2:] or MAPS)
    text = target.read_text('utf-8')
    replaced = 0
    edits = []
    for group in groups(text):
        english = ''.join(match.group(1) for match in group)
        translation = mapping.get(english)
        if translation is None:
            continue
        start = group[0].start()
        end = group[-1].end()
        edits.append((start, end, '"' + escape(translation) + '"'))
        replaced += 1
    for start, end, replacement in reversed(edits):
        text = text[:start] + replacement + text[end:]
    target.write_text(text, encoding='utf-8')
    print(replaced, 'groups replaced in', target)


if __name__ == '__main__':
    main()
