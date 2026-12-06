import pathlib
import re
import sys

text = pathlib.Path(sys.argv[1]).read_text('utf-8')
lines = text.splitlines()
for number, line in enumerate(lines, 1):
    if line.lstrip().startswith('//'):
        continue
    index = 0
    while True:
        start = line.find('"', index)
        if start < 0:
            break
        end = start + 1
        escaped = False
        while end < len(line):
            character = line[end]
            if escaped:
                escaped = False
            elif character == chr(92):
                escaped = True
            elif character == '"':
                break
            end += 1
        value = line[start + 1:end]
        index = end + 1
        if not re.search(r'[A-Za-z]{3,}', value):
            continue
        if any(ord(character) > 127 for character in value):
            continue
        print(f'{number}\t{value}')
