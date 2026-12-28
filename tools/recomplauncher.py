"""Writes recomplauncher.json, which tells RecompLauncher (github.com/elripalda/RecompLauncher) how to start each game.
recomplauncher.py [FILE]: into FILE, or to the screen. export.py and the Linux packing call text()."""
import json
import sys

GAMES = [  # id, name, the launcher's folder for it, what to ask for, kinds of files
    ('mslug', 'Metal Slug', 'mslug.zip', ['zip', '7z']),
    ('mslug2', 'Metal Slug 2', 'mslug2.zip, or mslug2t.zip for Turbo', ['zip', '7z']),
    ('mslugx', 'Metal Slug X', 'mslugx.zip', ['zip', '7z']),
    ('mslug3', 'Metal Slug 3', 'mslug3.zip', ['zip', '7z']),
    ('mslug4', 'Metal Slug 4', 'mslug4.zip', ['zip', '7z']),
    ('mslug5', 'Metal Slug 5', 'mslug5.zip', ['zip', '7z']),
    ('mslug6', 'Metal Slug 6', 'mslug6.zip', ['zip']),
    ('mslugxx', 'Metal Slug XX', 'Metal Slug XX (World) (XBLA).zip', ['zip', '7z']),
]
HELP = {
    'mslug6': 'The arcade (Atomiswave) set. If bios0.ic23 is not inside, keep awbios.zip next to it.',
    'mslugxx': 'Or the folder 58410972 from the console.',
}


def text():
    inputs, games = [], []
    for name, title, file, kinds in GAMES:
        neo = name not in HELP
        formats = [{'type': 'file', 'extensions': kinds}]
        if name == 'mslugxx':
            formats.append({'type': 'folder'})
        inputs.append({
            'id': name, 'role': 'game', 'label': f'{title}: your {file}',
            'help': HELP.get(name, "The set MAME and FinalBurn Neo use."), 'formats': formats})
        saves = '{data}/GunRun/Games/' + title + '/saves' + ('/B13EBABEBABEBABE' if name == 'mslugxx' else '')
        games.append({
            'id': name, 'name': title,
            'args': ['--play', name, '--file={input:' + name + '}', *(['--shared-file={input:neogeo}'] if neo else [])],
            'opens': 'game', 'inputs': [name, *(['neogeo'] if neo else [])],
            'saves': [saves, '{data}/GunRun/Games/' + title + '/settings.ini']})
    inputs.append({
        'id': 'neogeo', 'role': 'other', 'optional': True, 'label': 'neogeo.zip',
        'help': "Metal Slug 1 to 5 and X need it. Skip this if it's next to your other ROMs.",
        'formats': [{'type': 'file', 'extensions': ['zip', '7z']}]})
    return json.dumps({
        '$schema': 'https://recomplauncher.com/schema/recomplauncher.json', 'format': 1, 'name': 'GunRun',
        'repo': 'deaconblue5/GunRun', 'inputs': inputs,
        'start': {'program': ['GunRun.exe', 'gunrun.sh']}, 'games': games}, indent=2) + '\n'


if __name__ == '__main__':
    if len(sys.argv) > 1:
        open(sys.argv[1], 'w', encoding='utf-8', newline='\n').write(text())
    else:
        print(text())
