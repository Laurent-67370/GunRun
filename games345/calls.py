"""calls.py [3] [4] [5]: puts this folder's calls into the translated code. Reads slug-private/translated/N/68k, writes the files that change (eight for 3, four for 4 and 5) to slug-private/patched/N.
Where: the instruction's address in the game's program. leavers (margin/leavers.h): what the game takes off the screen goes on out as a picture; fps60: a drawing of an object goes into the list; bridge (3, margin/bridge.h): the ground under the feet at the edge of Mission 1's boss's bridge; lift (3, margin/lift.h): the same for a lift in Mission 3; ape (3, margin/ape.h): Mission 2's ape and the game's restart."""
import re,sys
from pathlib import Path
H=Path(__file__).resolve().parent;sys.path.insert(0,str(H.parent/'tools'));import slugbuild as B
STORE,FREE,REJECT,ATTACK=(f'        if (leavers::on) leavers::at(leavers::{w}, &c.bus, c.a);\n' for w in('Store','Free','Reject','Attack'))
MADE='        if (fps60::on) fps60::made(c.a[0] & 0xffff, c.a[6], c.d[0], c.d[7]);\n'
BRIDGE='        bridge::look(c);\n'
NEAR,LIFT='        lift::near(c);\n','        lift::look(c);\n'
APE='        ape::clear(c);\n'
AT={'3':{'001':(0x5902,FREE),'005':(0xDD5A,STORE+MADE),'007':(0x18220,BRIDGE),'008':(0x1A02A,REJECT),'009':(0x1A9E8,ATTACK),'010':(0x1E734,NEAR),'011':(0x1E7C8,LIFT),'047':(0x5C8BA,APE)},
    '4':{'000':(0x2262,FREE),'003':(0x7F02,ATTACK),'020':(0x9AA64,STORE+MADE),'025':(0xB1C98,REJECT)},
    '5':{'000':(0x299C,FREE),'005':(0xCDFC,STORE+MADE),'008':(0x1AAFC,REJECT),'014':(0x4AE4A,ATTACK)}}
def patch(n):
    """-> the files, in order"""
    out=[]
    for f,(at,call) in AT[n].items():
        s=(B.P/f'translated/{n}/68k/native_{f}.cpp').read_text('utf8');m=list(re.finditer(r'    // %06X: [^\n]*\n    \{\n'%at,s))
        if len(m)!=1:raise SystemExit(f'{n}, native_{f}.cpp: {at:06X} found {len(m)} times')
        s='#include "leavers.h"\n'+('#include "fps60.h"\n' if MADE in call else '')+('#include "margin/bridge.h"\n' if BRIDGE in call else '')+('#include "margin/lift.h"\n' if 'lift::' in call else '')+('#include "margin/ape.h"\n' if call==APE else '')+s[:m[0].end()]+call+s[m[0].end():]
        t=B.MADE/f'patched/{n}/native_{f}.cpp';t.parent.mkdir(parents=True,exist_ok=True);t.write_bytes(s.encode());out.append(t)
    return out
if __name__=='__main__':
    for n in sys.argv[1:] or '345':print(n,*(f.name for f in patch(n)))
