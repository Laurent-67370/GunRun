"""sections.py (Windows object files only: the port needs another way): the variables of chosen object files gathered in one stretch of memory, so that all of them can be kept and put back at once.
gather(bytes, names): the bytes of an object, or of a library (.a), with .data and .bss of the objects chosen renamed (nothing moves: the linker sorts them between
slug_keep_lo.c's and slug_keep_hi.c's marks). As a program: lists the variables."""
import re,struct,sys
DATA,BSS=b'.data$6m',b'.bss$v6m' # (eight letters at most: a section's name is kept in its header)
def members(b): # (name, where it begins, where it ends)
    if b[:8]!=b'!<arch>\n':yield None,0,len(b);return
    at,long=8,b''
    while at<len(b):
        h=b[at:at+60];n=h[:16].decode().rstrip();size=int(h[48:58]);x=at+60
        if n=='//':long=b[x:x+size]
        elif n not in('/','/SYM64/'):
            if n[0]=='/':k=int(n[1:]);n=re.split(rb'[\n\0]',long[k:],1)[0].decode()
            yield n.rstrip().rstrip('/').replace('\\','/').split('/')[-1],x,x+size
        at=x+size+(size&1)
def sections(b,o=0):
    n=struct.unpack_from('<H',b,o+2)[0];s=o+20+struct.unpack_from('<H',b,o+16)[0]
    for i in range(n):
        h=s+40*i;yield i+1,h,bytes(b[h:h+8]).rstrip(b'\0'),struct.unpack_from('<I',b,h+16)[0]
def gather(b,names=None,data=DATA,bss=BSS,moved=None,name=''):
    b=bytearray(b)
    for n,o,_ in members(b):
        if names is not None and n not in names:continue
        for i,h,k,size in sections(b,o):
            t=data if k==b'.data' else bss if k==b'.bss' else None
            if t is None:continue
            b[h:h+8]=t.ljust(8,b'\0')
            if moved is not None:moved.append((n or name,k.decode(),size))
    return bytes(b)
# 3, 4 and 5: what the wide picture's sides remember (slug_margin_keep.inc). Each thread's own variables, but what owns memory of its own; and these few others.
SIDES=re.compile(r'prepare|6memoryE|4wideE|5reach5shots|3padE')
def sides(b,moved=None):
    b=bytearray(b);at,count=struct.unpack_from('<II',b,8);strings=at+18*count
    for i,h,k,size in sections(b):
        if k.startswith(b'/'):q=strings+int(k[1:]);k=bytes(b[q:b.index(b'\0',q)])
        n=k.decode('latin1')
        if n.startswith('.tls$') and '4fillE' not in n and n!='.tls$ZZZ':t=b'.tls$6m'
        elif n.startswith('.bss$') and SIDES.search(n) and '_ZGV' not in n:t=BSS
        else:continue
        b[h:h+8]=t.ljust(8,b'\0')
        if moved is not None:moved.append((n,size))
    return bytes(b)
def variables(b,o=0):
    at,count=struct.unpack_from('<II',b,o+8);strings=o+at+18*count;S={i:(k.decode('latin1'),size) for i,h,k,size in sections(b,o)};out=[];i=0
    while i<count:
        e=o+at+18*i;v,sec,ty,cl,aux=struct.unpack_from('<IhHBB',b,e+8);r=b[e:e+8]
        if r[:4]==b'\0\0\0\0':k=strings+struct.unpack_from('<I',r,4)[0];n=b[k:b.index(b'\0',k)]
        else:n=r.rstrip(b'\0')
        if sec in S and S[sec][0].startswith(('.data','.bss','.tls')) and not(aux and cl==3):out.append((S[sec][0],v,n.decode('latin1'),S[sec][1]))
        i+=1+aux
    r=[];out.sort()
    for a,c in zip(out,out[1:]+[None]):r.append((a[0],a[2],(c[1] if c and c[0]==a[0] and not c[0].count('$') else a[3])-a[1]))
    return r
def own(b): # (60fps in 1, 2 and X: put an object's variables in one block of their own, .v6)
    b=bytearray(b);n=struct.unpack_from('<H',b,2)[0];o=20+struct.unpack_from('<H',b,16)[0];done=0
    for i in range(n):
        h=o+40*i;k=bytes(b[h:h+8]).rstrip(b'\0')
        if k not in(b'.data',b'.bss'):continue
        done+=1;b[h:h+8]=b'.v6$m\0\0\0'
        if k==b'.bss': # (written out as zeros: the linker puts empty sections elsewhere)
            size=struct.unpack_from('<I',b,h+16)[0];struct.pack_into('<I',b,h+20,len(b));f=struct.unpack_from('<I',b,h+36)[0];struct.pack_into('<I',b,h+36,f&~0x80|0x40);b+=bytes(size)
    assert done==2,done;return bytes(b)
if __name__=='__main__':
    for f in sys.argv[1:]:
        b=open(f,'rb').read()
        for n,o,_ in members(b):
            v=variables(b,o);t=sum(x[2] for x in v)
            if t:print(f'{n or f.split("/")[-1]}: {t} bytes, {len(v)} variables:',' '.join(f'{a}={c}' for _,a,c in sorted(v,key=lambda x:-x[2])[:14]))
