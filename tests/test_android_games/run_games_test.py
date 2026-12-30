#!/usr/bin/env python3
"""The Android app's games and its import of the player's sets, on a PC with a JDK. No ROM is needed: the test's sets hold a few bytes made to have
the checksum of the real file. With zips named as arguments, those are imported too and what is missing is shown."""
import re,subprocess,sys,tempfile,zipfile,zlib
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2];HERE=Path(__file__).resolve().parent;SRC=ROOT/'android/src/local/gunrun';bad=0
TABLE=[]
for n in range(256):
    c=n
    for _ in range(8):c=c>>1^(0xEDB88320 if c&1 else 0)
    TABLE.append(c)
def forged(name,want):
    """name and four bytes more, with the checksum `want`"""
    d=name.encode();have=zlib.crc32(d)^0xFFFFFFFF;c=want^0xFFFFFFFF
    for _ in range(4):i=next(k for k in range(256) if TABLE[k]>>24==c>>24);c=(c^TABLE[i])<<8&0xFFFFFFFF|i
    d+=(c^have).to_bytes(4,'little');assert zlib.crc32(d)==want;return d
def check(ok,what):
    global bad;bad+=not ok;print('ok  ' if ok else 'FAIL',what)
with tempfile.TemporaryDirectory() as t:
    t=Path(t);subprocess.run(['javac','-d',t/'c',SRC/'Games.java',SRC/'RomImport.java',HERE/'GamesTest.java'],check=True)
    def java(*a):return subprocess.run(['java','-cp',t/'c','local.gunrun.GamesTest',*a],check=True,capture_output=True,text=True).stdout
    sets={}
    for l in java('list').splitlines():i,n,c=l.split();sets.setdefault(i,{})[n]=c
    doc=(ROOT/'docs/ROMS.md').read_text('utf8').split('\n## ')
    for i,files in sets.items():
        part=next(p for p in doc if f'{i}.zip' in p.split('\n')[0]);check(files==dict(re.findall(r'(?m)^\| `([^`]+)` \| `(\w{8})` \|',part)),f'{i}: the files and checksums of docs/ROMS.md')
    for i,f in(('mslug','games12/ms1/ms1game.c'),('mslug2','ready/toolkit2/game.c'),('mslugx','ready/x/native.c')):
        check(set(re.findall(r'"(2\d\d-[^"]+)"',(ROOT/f).read_text('utf8',errors='replace')))==set(sets[i]),f'{i}: the names {f} opens')
    def make(z,files,rename=lambda n:n):
        with zipfile.ZipFile(z,'w') as f:
            for n,c in files.items():f.writestr(rename(n),forged(n,int(c,16)))
            f.writestr('readme.txt','not a game file')
        return z
    old=lambda n:'some folder/'+n.rsplit('.',1)[0].upper()+'.BIN' # (an older set's names, in a folder)
    zips=[make(t/f'{i}.zip',f,old if i=='mslug' else lambda n:n) for i,f in sets.items()]
    out=java('import',t/'g',*zips);n=sum(map(len,sets.values()))
    check(f'kept {n} unknown {len(sets)}' in out,'every file is known by its checksum, whatever its name; others are left out')
    check(all(f'missing {i} 0' in out for i in sets),'and then nothing is missing')
    check(all((t/'g'/('bios' if i=='neogeo' else i+'/files')/k).is_file() for i,f in sets.items() for k in f),'each lies where the game opens it')
    check(not(t/'g/import.part').exists(),'nothing is left behind')
    for how in(zipfile.ZIP_STORED,zipfile.ZIP_DEFLATED): # (the content damaged, the checksum in the zip still the real one)
        z=t/f'hurt{how}.zip'
        with zipfile.ZipFile(z,'w',how) as f:
            for k,c in sets['mslugx'].items():f.writestr(k,forged(k*20,int(c,16)))
        with zipfile.ZipFile(z) as f:at=f.getinfo('250-c3.bin').header_offset+30+len('250-c3.bin')+3
        b=bytearray(z.read_bytes());b[at]^=0x55;z.write_bytes(b);n=len(sets['mslugx'])-1;d=t/f'h{how}';f=d/'mslugx/files/250-c3.bin'
        out=java('import',d,z);w=' (compressed)' if how else ''
        check(f'kept {n} unknown 0 damaged [250-c3.bin]' in out and 'missing mslugx 0 damaged [250-c3.bin]' in out,'a damaged picture file is named and kept, with the others'+w)
        check(f.stat().st_size==len(forged('250-c3.bin'*20,0)),'at the size the game expects'+w)
        out=java('import',d,zips[list(sets).index('mslugx')]);check('missing mslugx 0 damaged []' in out and zlib.crc32(f.read_bytes())==int(sets['mslugx']['250-c3.bin'],16),'an undamaged copy takes its place'+w)
        out=java('import',d,z);check('missing mslugx 0 damaged []' in out and zlib.crc32(f.read_bytes())==int(sets['mslugx']['250-c3.bin'],16),'and is not replaced by the damaged one again'+w)
        b=bytearray(z.read_bytes());
        with zipfile.ZipFile(z) as q:b[q.getinfo('250-p1.bin').header_offset+30+len('250-p1.bin')+3]^=0x55
        z.write_bytes(b);check('missing mslugx 1 ' in java('import',t/f'p{how}',z),'a damaged program is not kept'+w)
    d=t/'old/mslug/files';d.mkdir(parents=True)
    for k in sets['neogeo']:(d/k).write_bytes(b'x')
    check('missing neogeo 0' in java('import',t/'old'),"version 0.6's neogeo files are taken over")
    (t/'not.zip').write_bytes(b'hello');check('kept 0 unknown 0 damaged [] notzip 1' in java('import',t/'n',t/'not.zip'),'a file that is no zip does no harm')
    if sys.argv[1:]:print(java('import',t/'real',*map(str,(Path(x).resolve() for x in sys.argv[1:]))))
print('Android games test:','FAIL' if bad else 'PASS');sys.exit(bool(bad))
