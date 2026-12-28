"""mac_state.py FOLDER: are the variables with a game's state in the kept sections of the Mac programs in FOLDER the same ones as in the Linux programs (mac_state.txt)?
One that is missing is a game that comes back wrong from run-ahead, 60fps or a save in memory: look at it before anything else. nm is the Mac's own (or SLUG_LLVM's).
mac_state.py FOLDER make: writes mac_state.txt from the Linux programs in FOLDER (made with SLUG_TARGET=linux, not stripped); again whenever the games' variables change."""
import os,re,subprocess,sys
from pathlib import Path
H=Path(__file__).resolve().parent;LIST=H/'mac_state.txt';T=os.environ.get('SLUG_LLVM');tool=lambda n:str(Path(T)/('llvm-'+n)) if T else n
GAMES='mslug mslug2 mslug2t mslugx mslug3 mslug4 mslug5'.split();MARKS={'slug_tls_lo','slug_tls_hi','lag_data_lo','lag_data_hi','lag_bss_lo','lag_bss_hi','__start_slugv6','__stop_slugv6','_end'}
KIND={'slugkeep':'keep','slugkeepb':'keep','slugtls':'sides','slugv6':'picture'}
def said(names):
    """as the source says them: the two systems' C++ libraries have other names for a vector inside the short ones, and another type behind uint64_t"""
    if not names:return []
    r=subprocess.run([tool('cxxfilt') if T else 'c++filt','-n'],input='\n'.join(names)+'\n',capture_output=True,text=True,check=True).stdout.split('\n')[:len(names)]
    return [re.sub(r'\$_\d+','$_',x.replace('std::__1::','std::').replace('unsigned long long','unsigned long').replace('> >','>>')) for x in r]
rows=lambda x:(lambda l:set(zip([k for k,_ in l],said([n for _,n in l]))))(sorted(x))
plain=lambda n:re.sub(r'(\.\d+)+$','',n) # (the compiler's own numbers)
def linux(f):
    for l in subprocess.run([tool('objdump'),'-t',str(f)],capture_output=True,text=True,check=True).stdout.splitlines():
        m=re.match(r'[0-9a-f]+ .{7} (\S+)\t[0-9a-f]+ (?:\.hidden )?(\S+)$',l)
        if m and m[1] in KIND and m[2] not in MARKS and m[2]!=m[1]:yield KIND[m[1]],plain(m[2])
def mac(f):
    for l in subprocess.run([tool('nm'),'-m',str(f)],capture_output=True,text=True,check=True).stdout.splitlines():
        m=re.match(r'[0-9a-f]+ \(__DATA,(\w+)\) (?:.* )?_(\S+)$',l)
        if m and m[1] in KIND:yield KIND[m[1]],plain(m[2])
if __name__=='__main__':
    D=Path(sys.argv[1])
    if sys.argv[2:]==['make']:
        LIST.write_bytes(''.join(f'{g} {k} {n}\n' for g in GAMES for k,n in sorted(set(linux(D/g)))).encode());print(LIST,len(LIST.read_text().splitlines()));sys.exit()
    want={}
    for l in LIST.read_text().splitlines():g,k,n=l.split();want.setdefault(g,set()).add((k,n))
    bad=0
    for g in GAMES:
        if not (D/g).exists():print(g,'is not there');continue
        want[g]=rows(want[g]);have=rows(set(mac(D/g)));gone,more=sorted(want[g]-have),sorted(have-want[g]);bad+=len(gone);print(f'{g}: {len(want[g]&have)} as on Linux, {len(gone)} missing, {len(more)} more')
        for w,l in(('missing',gone),('more',more)):
            for x in l:print('   ',w,*x)
    sys.exit(bool(bad))
