"""mac.py: what slugbuild.py needs to build on a Mac with Apple's own clang (SLUG_TARGET=mac). SLUG_ARCH: arm64 (without it) or x86_64.
SDL 2 and SDL 3 come from slug-private/sdk/mac (tools/mac_sdl.py puts them there), all else from the system.
The section steps (what tools/sections.py does to Windows objects and tools/linux.py to Linux ones) are done to the compiler's assembly text, before it is assembled:
a variable's section is a plain line there, and a Mach-O object's sections cannot be renamed one variable at a time. The variables with a game's state go into sections
of their own (__DATA,slugkeep ...); the linker itself names both ends of such a section (section$start$__DATA$slugkeep), so no order of the link is needed.
What is not known here stops the build: a variable left out would be a game that comes back wrong from run-ahead."""
import os,re,subprocess
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
ARCH=os.environ.get('SLUG_ARCH','arm64');assert ARCH in('arm64','x86_64'),ARCH
CHECK=os.environ.get('SLUG_MAC_CHECK') # (compiling for the Mac on another computer, as far as that goes: a folder with target.txt, options for the compiler, one a line)
OLDEST='12.0' # (macOS)
SDK=Path(os.environ['SLUG_MAC_SDK']).resolve() if os.environ.get('SLUG_MAC_SDK') else None # (SDL's folder; without it slug-private/sdk/mac)
FOLDERS=[SDK] if SDK else []
if CHECK:TARGET=[l for l in (Path(CHECK)/'target.txt').read_text().splitlines() if l];FOLDERS+=[Path(CHECK).resolve()]
else:TARGET=['-arch',ARCH,'-mmacosx-version-min='+OLDEST];FOLDERS+=[Path(x) for x in('/Library/Developer/CommandLineTools','/Applications/Xcode.app')]
# No a*b+c in one step (arm64 has it, and the PC's programs don't: the sums stay the same). Threads: tools/mac_thread.c
# For arm64 clang also puts small variables together into one, _MergedGlobals: a game's state and what must not be brought back would lie in the same piece.
# Apple's clang puts C variables without a value into common blocks (.comm), which cannot be given a section; LLVM's own has not done so since version 11
COMPILE=[*TARGET,'-ffp-contract=off','-fno-common','-Dpthread_create=slug_pthread_create',*(['-mno-global-merge'] if ARCH=='arm64' else ['-mllvm','-enable-global-merge=false'])]
JOBS=int(os.environ.get('SLUG_JOBS') or (3 if CHECK else max(2,min(os.cpu_count() or 4,int(os.sysconf('SC_PAGE_SIZE')*os.sysconf('SC_PHYS_PAGES')/1.2e9))))) # (compilers at once: a big file takes about 1 GB)
# Old Command Line Tools leave their C++ headers behind (usr/include/c++), and clang looks there before the SDK: then the SDK's own are named instead
if not CHECK and Path('/Library/Developer/CommandLineTools/usr/include/c++/v1').is_dir():
    CXXINC=Path(subprocess.run(['xcrun','--show-sdk-path'],capture_output=True,text=True,check=True).stdout.strip())/'usr/include/c++/v1'
    if CXXINC.is_dir():COMPILE+=['-nostdinc++','-cxx-isystem',str(CXXINC),'-Wno-unused-command-line-argument']
def link(obj,name):
    """the options at the end; the program says itself that it is sharp on a Retina screen, also outside an app"""
    p=Path(obj)/'Info.plist';p.write_text(f'''<?xml version="1.0" encoding="UTF-8"?>
<plist version="1.0"><dict><key>CFBundleName</key><string>{name}</string><key>CFBundleIdentifier</key><string>local.gunrun.{name.lower()}</string>
<key>LSMinimumSystemVersion</key><string>{OLDEST}</string><key>NSHighResolutionCapable</key><true/></dict></plist>
''')
    return [*TARGET,*['-Wl,-rpath,@loader_path'+x for x in('','/engine','/../Resources/engine')],'-Wl,-headerpad_max_install_names','-Wl,-sectcreate,__TEXT,__info_plist,'+str(p)]
KEEP_DATA,KEEP_BSS,KEEP_TLS,OWN='slugkeep','slugkeepb','slugtls','slugv6' # (slugtls: named in the source, games345/slug_one_copy.h; p60 too, games12/60/fps60.h)
STAY={'__const','__mod_init_func','__mod_term_func','__thread_vars','__thread_data','__thread_bss','__thread_ptr','__thread_init','p60',KEEP_TLS}
ZERO=re.compile(r'\.(space|zero)\s+\d+(,\s*0)?$|\.(byte|short|long|quad)\s+0(x0)?$|\.fill\s+\d+,\s*\d+,\s*0(x0)?$')
def parts(text):
    """the assembly in pieces: (section, lines, name, empty). A piece with a name is one variable; the others go through as they are. section: the line that opens it"""
    now='\t.text';piece=[];name=None;empty=True;filled=False
    def done():
        nonlocal piece,name,empty,filled
        x=(now,piece,name,empty);piece=[];name=None;empty=True;filled=False;return x
    for l in text.split('\n'):
        s=l.split(';' if ARCH=='arm64' else '##')[0].strip() if '"' not in l else l.strip()
        w=s.split(None,1)[0] if s else ''
        if w in('.section','.text','.data','.const','.cstring','.literal4','.literal8','.literal16','.static_data'):
            yield done();now='\t.section\t__DATA,__data' if w=='.data' else l;continue
        if w in('.zerofill','.tbss','.comm','.lcomm'):
            before=[x for x in piece if x.split()[:1] and x.split()[0] in('.globl','.private_extern','.no_dead_strip')] if name is None else []
            for x in before:piece.remove(x) # (they belong to this one, and are said wherever it is)
            yield done();yield ('zero',[*before,l],re.split(r'[\s,]+',s)[3] if w=='.zerofill' else re.split(r'[\s,]+',s)[1],True);continue
        if '__DATA' in now and s:
            head=w in('.globl','.weak_definition','.private_extern','.no_dead_strip','.weak_def_can_be_hidden') or (w=='.p2align')
            label=re.match(r'"?([^\s"]+)"?:$',s) if w[-1]==':' or s[-1]==':' else None
            if (head or label and not label[1].startswith(('L','l_'))) and name is not None and filled:yield done()
            if label and name is None:name=label[1]
            elif label:pass
            elif not head:filled=True;empty=empty and bool(ZERO.match(s))
        piece.append(l)
    yield done()
def sort(text,choose):
    """choose(name, weak, empty, section) -> the new section's name or None, for each variable that can be written to"""
    out=[];at='\t.text'
    if re.search(r'^__MergedGlobals|zerofill.*,__MergedGlobals',text,re.M):raise SystemExit('variables put together by the compiler: -mno-global-merge is missing')
    def go(section):
        nonlocal at
        if section!=at:out.append(section);at=section
    for section,lines,name,empty in parts(text):
        if section=='zero':
            m=re.match(r'\s*\.zerofill\s+__DATA,(__bss|__common),([^,]+),(\d+),(\d+)',lines[-1])
            t=re.match(r'\s*\.(tbss)\s',lines[-1])
            if t:choose(name,False,True,'thread');out+=lines;continue
            if not m:raise SystemExit('not known here: '+lines[-1])
            new=choose(name,False,True,m[1])
            if not new:out+=lines;continue
            go(f'\t.section\t__DATA,{new}');out+=[*lines[:-1],f'\t.p2align\t{m[4]}, 0x0',m[2]+':',f'\t.space\t{m[3]}'];continue
        kind=re.match(r'\s*\.section\s+__DATA,([^,\s]+)',section)
        if '__DATA' in section and not kind or '__DATA' in section and kind[1] not in STAY|{'__data'}:raise SystemExit('a section not known here: '+section)
        if not any(x.strip() for x in lines):continue
        if kind and name is None and any(x.strip() and x.split()[0][0]!=';' and not x.split()[0].startswith(('.p2align','##','.sub')) for x in lines):
            if kind[1]=='__data':raise SystemExit('variables without a name: '+repr(lines[:4]))
        new=choose(name,any('.weak_def' in x for x in lines),empty,'thread' if kind[1].startswith('__thread') else kind[1]) if kind and name and kind[1] not in('__const','__mod_init_func','__mod_term_func','p60') else None
        go(f'\t.section\t__DATA,{new}' if new else section);out+=lines
    return '\n'.join(out)
def every(data,bss):return lambda name,weak,empty,section:None if section in('thread',KEEP_TLS) else bss if section in('__bss','__common') or weak and empty else data
SIDES=re.compile(r'prepare|6memoryE|4wideE|5reach5shots|3padE') # (as in tools/linux.py)
DRAWN60=re.compile(r'(margin|ms3rom|reach)60\d') # (the 60fps pictures' own copies in video60.cpp: no other file has them, and as on the PC they are not kept)
def sides(text,all_=True):
    """what video_lag.cpp's sides remember. all_ False: only what several files may bring (inline variables): whichever the linker takes, it lies in the same place"""
    ours={n for s,_,n,_ in parts(text) if n and '__DATA,'+KEEP_TLS in s}
    def f(name,weak,empty,section):
        if section=='thread':
            if all_:raise SystemExit('a variable for each thread: '+name)
            return None
        if name.startswith('__ZGV') and '__Z'+name[5:] in ours and '4fillE' not in name:return KEEP_BSS # (whether one is made yet goes with it)
        if section==KEEP_TLS:return '__data' if '4fillE' in name else None # (it owns memory: copied by name)
        return KEEP_BSS if (all_ or weak) and empty and SIDES.search(name) and '__ZGV' not in name and (all_ or not DRAWN60.search(name)) else None
    return sort(text,f)
gather=lambda t:sort(t,every(KEEP_DATA,KEEP_BSS))
STEPS={'sides':sides,'sides-weak':lambda t:sides(t,False),'own':lambda t:sort(t,every(OWN,OWN)),'gather':gather}
def wrap(text,names):
    """GNU ld's --wrap, which Apple's linker does not have: whoever calls NAME gets __wrap_NAME, and __real_NAME is NAME (not in the file NAME itself is in)"""
    for n in names:
        if re.search(rf'^_{n}:',text,re.M):continue
        text='\n'.join(l if '.asci' in l else re.sub(rf'(?<![\w$.])___real_{n}(?![\w$.])','\0',re.sub(rf'(?<![\w$.])_{n}(?![\w$.])',f'___wrap_{n}',l)).replace('\0','_'+n) for l in text.split('\n'))
    return text
GAME={'bus.c.obj','io.c.obj','cpu.c.obj','audio.c.obj','arcade1audio.c.obj','m68kcpu.c.obj'} # (as in slugbuild.py)
def ready(folder,name):
    """for ready/objects.py: (steps, wraps) of a ready-made object. The games' build scripts gather some of them, and only gathered are they used"""
    files=('fwrite','fread','fseek')
    if folder in('toolkit1','toolkit2'):return ('gather',) if name in GAME else (),files
    if folder=='x' and name in('bus.o','native.o','m68kops.o'):return ('gather',) if name!='m68kops.o' else (),(*files,'io_read8')
    return (),()
def assemble(jobs):
    """jobs: (assembly, object, steps, wraps)"""
    def one(j):
        s,o,steps,wraps=j;t=Path(s).read_text('utf8')
        for k in steps:t=STEPS[k](t)
        Path(s).write_bytes(wrap(t,wraps).encode());return subprocess.run(['clang',*TARGET,'-Wno-unused-command-line-argument','-c',str(s),'-o',str(o)]).returncode
    with ThreadPoolExecutor(JOBS) as p:bad=[Path(j[1]).name for j,r in zip(jobs,p.map(one,jobs)) if r]
    if bad:raise SystemExit(f'not assembled: {bad}')
