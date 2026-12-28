"""same.py A.exe B.exe: are two programs the same but for the linker's time stamps? Exit 0: identical, 1: only time stamps differ, 2: really different (sections with counts, first places)."""
import struct,sys
from pathlib import Path
def pe(f):
    b=bytearray(Path(f).read_bytes());h=struct.unpack_from('<I',b,60)[0];assert b[h:h+4]==b'PE\0\0'
    n,=struct.unpack_from('<H',b,h+6);o=h+24;so=o+struct.unpack_from('<H',b,h+20)[0];S=[]
    for i in range(n):
        k=so+40*i;vs,va,rs,rp=struct.unpack_from('<4I',b,k+8);S.append((bytes(b[k:k+8]).rstrip(b'\0').decode(),va,vs,rp,rs))
    at=lambda r:next((rp+r-va for _,va,vs,rp,rs in S if va<=r<va+max(vs,rs)),None)
    T=[(h+8,'header time'),(o+64,'checksum')]
    for d,off,name in((0,4,'export time'),(6,4,'debug time')):
        r,s=struct.unpack_from('<2I',b,o+112+8*d)
        if r and s:
            p=at(r)
            for q in range(p,p+s,28) if d==6 else [p]:T.append((q+off,name))
    return b,S,T
(a,S,T),(b,S2,T2)=pe(sys.argv[1]),pe(sys.argv[2])
if a==b:print('IDENTICAL',len(a));sys.exit(0)
seen=[n for (p,n),(q,_) in zip(T,T2) if a[p:p+4]!=b[q:q+4]]
for x,t in((a,T),(b,T2)):
    for p,_ in t:x[p:p+4]=bytes(4)
if a==b:print('SAME but for',seen,len(a));sys.exit(1)
print('DIFFERENT sizes',len(a),len(b))
for (n,va,vs,rp,rs),(n2,va2,vs2,rp2,rs2) in zip(S,S2):
    x,y=a[rp:rp+rs],b[rp2:rp2+rs2]
    if x!=y or n!=n2 or vs!=vs2:
        d=[i for i in range(min(len(x),len(y))) if x[i]!=y[i]];print(n,n2,'size',vs,vs2,'bytes that differ',len(d),'first at',[hex(va+i) for i in d[:5]],bytes(x[max(0,d[0]-40):d[0]+60]) if d else '')
sys.exit(2)
