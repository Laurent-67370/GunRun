"""slugbuild.py: what every build script here uses. Compiles with at most three compilers at once, notes every file a compiler reads and stops if one lies outside
slug-src and slug-private, does the section steps, links without a time stamp and prints the program's SHA-256 (compared with the expected one if the caller gives a list).
Linux: SLUG_TARGET=linux builds the same programs for Linux x86-64 (tools/linux.py: flags, SDK).
Tools and SDKs: SLUG_LLVM (folder of clang), else ../llvm-mingw-20250613-ucrt-x86_64/bin; SLUG_PRIVATE, else ../slug-private; SLUG_MADE: where objects, patched files and programs go, else SLUG_PRIVATE. SLUG_OUT: where the programs go, else out/ there."""
import hashlib,os,subprocess,sys,time
from pathlib import Path
import sections
S=Path(__file__).resolve().parents[1];P=Path(os.environ.get('SLUG_PRIVATE',S.parent/'slug-private')).resolve();BIN=Path(os.environ.get('SLUG_LLVM',S.parent/'llvm-mingw-20250613-ucrt-x86_64/bin')).resolve()
os.environ['PATH']=str(BIN)+os.pathsep+os.environ['PATH'];ANY=[S,P,BIN.parent]
LINUX=os.environ.get('SLUG_TARGET','windows')=='linux';MADE=Path(os.environ.get('SLUG_MADE',P)).resolve();ANY.append(MADE)
if LINUX:import linux as X;ANY+=X.FOLDERS;MADE/='linux'
OBJECTS,OUT=MADE/'objects',Path(os.environ.get('SLUG_OUT',MADE/'out')).resolve() # (the ready-made objects and the programs)
if os.name=='nt':import ctypes;ctypes.windll.kernel32.SetErrorMode(0x8007) # (no error boxes)
SDL2,SDL3=(X.SDL2,X.SDL3) if LINUX else (P/'sdk/SDL2',P/'sdk/SDL3')
STEPS={'own':sections.own,'sides':lambda b:sections.sides(b),'gather':lambda b:sections.gather(b),
 'gather-lib':lambda b:sections.gather(b,{'bus.c.obj','io.c.obj','cpu.c.obj','audio.c.obj','arcade1audio.c.obj','m68kcpu.c.obj'}), # (of the toolkit's libraries: only what a game's state lies in)
 'gather-lo':lambda b:sections.gather(b,data=b'.data$6a',bss=b'.bss$v6a'),'gather-hi':lambda b:sections.gather(b,data=b'.data$6z',bss=b'.bss$v6z')}
if LINUX:STEPS=X.STEPS
def inside(p):
    q=os.path.normcase(os.path.abspath(p));return any(q.startswith(os.path.normcase(str(a))+os.sep) for a in ANY)
def reads(d):
    t=Path(d).read_text('utf8',errors='replace').replace('\\\n',' ').replace('\\ ','\0');return [x.replace('\0',' ') for x in t[t.index(': ')+2:].split()]
class Build:
    def __init__(self,name,out):
        self.name,self.out=name,Path(out).resolve();self.obj=self.out/'obj'/name;self.obj.mkdir(parents=True,exist_ok=True);ANY.append(self.out);self.live=[];self.made=set();self.t=time.time();self.read=set();self.also=[]
    def cc(self,src,flags,obj=None,steps=()):
        """src: under slug-src (or a full path); flags as given to clang, folders full paths; -> the object. steps: names of STEPS, done one after the other"""
        s=S/src;o=self.obj/(obj or s.stem+'.obj');assert o not in self.made,o;self.made.add(o);d=o.with_suffix('.d')
        while len([1 for p,*_ in self.live if p.poll() is None])>=3:time.sleep(.02)
        self.live.append((subprocess.Popen(['clang' if s.suffix=='.c' else 'clang++',*(X.COMPILE if LINUX else()),*map(str,flags),'-c',str(s),'-o',str(o),'-MD','-MF',str(d)],cwd=S),o,d,steps));return o
    def step(self,f,*steps): # a ready-made object or library with a section step done to it
        b=Path(f).read_bytes()
        for k in steps:b=STEPS[k](b)
        o=self.obj/Path(f).name;assert o not in self.made,o;self.made.add(o);o.write_bytes(b);return o
    def utf8(self): # Windows: the resource that says this program's text is UTF-8
        o=self.obj/'utf8.res.obj';subprocess.run([str(BIN/'windres.exe'),'-O','coff',str(S/'shared/utf8.rc'),str(o)],check=True);return o
    def lib(self,name,objects):
        self.wait();o=self.obj/f'lib{name}.a';o.unlink(missing_ok=True);subprocess.run([str(BIN/'llvm-ar'),'qcs',str(o),*map(str,objects)],check=True);return o
    def wait(self):
        bad=[o.name for p,o,*_ in self.live if p.wait()]
        if bad:raise SystemExit(f'{self.name}: not compiled: {bad}')
        for _,o,d,steps in self.live:
            r=reads(d);self.read|=set(map(os.path.normpath,r));out=[x for x in r if not inside(S/x)]
            if out:raise SystemExit(f'{o.name} reads outside the tree: {out[:5]}')
            if steps:
                b=o.read_bytes()
                for k in steps:b=STEPS[k](b)
                o.write_bytes(b)
        self.live=[]
    def link(self,args,expected=None):
        """args in their order: full paths and options; a list among them goes into a response file"""
        self.wait();e=self.out/(self.name+('' if LINUX else '.exe'));l=[]
        for i,a in enumerate(args):
            if isinstance(a,(list,tuple)):r=self.obj/f'list{i}.rsp';r.write_text('\n'.join('"'+Path(x).as_posix()+'"' for x in a));a='@'+r.as_posix()
            elif not str(a).startswith('-'):assert inside(a),a
            l.append(str(a))
        subprocess.run(['clang++',*l,*(X.link(self.obj) if LINUX else['-Wl,--no-insert-timestamp']),'-o',str(e)],cwd=self.obj,check=True);h=hashlib.sha256(e.read_bytes()).hexdigest();w=None
        if expected and Path(expected).exists():w={x.split()[1]:x.split()[0] for x in Path(expected).read_text().splitlines() if x.strip()}.get(e.name)
        print(f'{e.name}: {len(self.made)} objects, {len(self.read)} files read, {time.time()-self.t:.0f} s, {h}',{None:'(nothing to compare with)',h:'AS EXPECTED'}.get(w,'DIFFERENT from expected '+str(w)),flush=True);return w in(None,h)
