"""Writes the list of files that GunRun's update checker reads, beside a release's download:

    python tools/update_list.py GunRun-v1.0.2-Windows-x64.zip GunRun-v1.0.2-Linux-x64.tar.gz

makes update-windows-x64.txt and update-linux-x86_64.txt. They go into the same release as the downloads. A release
without them isn't offered by the update checker. (The format: launcher/recomp-common/launcher/src/update.h)
"""
import hashlib
import re
import sys
import tarfile
import zipfile
from pathlib import Path

# The player's to delete: an update doesn't bring them back. (Without portable.txt, settings are kept in the account's folder)
LEFT_ALONE = ('portable.txt', 'roms/')


def files_of(archive):
    if archive.suffix == '.zip':
        with zipfile.ZipFile(archive) as package:
            for entry in package.infolist():
                if not entry.is_dir():
                    yield entry.filename, package.read(entry), False
    else:
        with tarfile.open(archive) as package:
            for entry in package:
                if entry.isfile():
                    yield entry.name, package.extractfile(entry).read(), bool(entry.mode & 0o100)
                elif not entry.isdir():
                    sys.exit(f'{archive.name}: {entry.name} is a link, and an update only knows files')


def write_list(archive):
    platform = 'windows-x64' if archive.suffix == '.zip' else 'linux-x86_64'
    version = re.search(r'-v([0-9][^-]*)-', archive.name).group(1)
    data = archive.read_bytes()
    entries, tops = [], set()
    for name, content, executable in files_of(archive):
        top, path = name.split('/', 1)
        tops.add(top)
        if not path.startswith(LEFT_ALONE):
            entries.append(f'file {hashlib.sha256(content).hexdigest()} {len(content)} {"x" if executable else "-"} {path}')
    if len(tops) != 1:
        sys.exit(f'{archive.name}: one folder is expected at its top, not {sorted(tops)}')
    lines = ['recomp-update 2', f'version {version}', f'archive {hashlib.sha256(data).hexdigest()} {len(data)} {archive.name}',
             f'top {tops.pop()}', *sorted(entries, key=lambda line: line.split(' ', 4)[4])]
    target = archive.with_name(f'update-{platform}.txt')
    target.write_text('\n'.join(lines) + '\n', encoding='utf8', newline='\n')
    print(f'{target.name}: {version}, {len(entries)} files')


for name in sys.argv[1:]:
    write_list(Path(name))
