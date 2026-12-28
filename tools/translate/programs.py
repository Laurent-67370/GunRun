"""programs.py ROMS [3] [4] [5]: takes from the player's own ROM sets what translate.py needs of Metal Slug 3, 4 and 5: the game's program as the
board sees it (3 and 5 are scrambled in the ROM), the BIOS and the two sound programs. They go into slug-private/translate/GAME and are pieces
of the games: never publish them. ROMS: the folder with mslug3.zip, mslug4.zip, mslug5.zip and neogeo.zip.
Needs ready/objects.py neogecomp first. The loader is neogecomp's own (lib/neogecomp/port/headless.cpp), built without any translated code."""
import subprocess,sys
from pathlib import Path
H=Path(__file__).resolve().parent;sys.path[:0]=[str(H.parent),str(H.parents[1]/'ready')]
import slugbuild as B
import objects as R
def tool():
    b=B.Build('programs',B.OUT/'ready');L=B.OBJECTS/'neogecomp';l=[L/f'libneogecomp_{x}.a' for x in('game','machine','gen','game_config')];l=[*l,*l,L/'librecomp_archive.a']
    o=b.cc(R.N/'port/headless.cpp',[*R.engine(extra=R.inc(B.S/'games345',R.N/'port',R.N/'third_party')),'-w']);b.link([o,*l,*(['-lz'] if B.LINUX or B.MAC else [B.P/'sdk/zlib/libz.a','-static'])]);return b.out/('programs' if B.LINUX or B.MAC else 'programs.exe')
def get(exe,roms,g):
    o=B.P/'translate'/g;o.mkdir(parents=True,exist_ok=True);c=[str(exe),'--config',str(R.N/f'games/mslug{g}/game.cfg'),'--roms',str(Path(roms).resolve())]
    subprocess.run([*c,'--dump-program',str(o/'program.bin'),'--dump-bios',str(o/'bios.bin')],check=True)
    subprocess.run([*c,'--frames','1200','--z80','interpreter','--dump-z80',f'200:{o/"sm1.bin"}','--dump-z80',f'1200:{o/"m1.bin"}'],check=True,stdout=subprocess.DEVNULL)
    for n in('sm1','m1'):
        p=o/f'{n}.bin.program'
        if p.read_text().strip()!=n:raise SystemExit(f'{g}: the sound program {n} was not there')
        p.unlink()
    print(g,'->',o,flush=True)
if __name__=='__main__':
    a=sys.argv[1:]
    if not a or not Path(a[0]).is_dir() or set(a[1:])-set('345'):raise SystemExit(__doc__)
    e=tool()
    for g in a[1:] or '345':get(e,a[0],g)
