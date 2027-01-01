"""Survey and update the 34 expansion receivers, leaving old IDs intact.

Run ArsenalLedger.py first, then this file with --write. Other attachments
are fit against the serialized geometry by the shared workshop generators.
"""
import re,sys
from ArsenalDesign import FAMILIES
from ArsenalForms import FORMS,native
from ArsenalLedger import SRC

START=67
FIRST=134
NEW=FAMILIES[START:]
assert len(NEW)==34

def members():
    result={}
    old=(SRC/'HandRig.cpp').read_text(encoding='utf-8-sig')
    bases={i:re.search(r'^( .*?},) // '+str(k)+r'\s',old,re.M)[1]
           for i,k in enumerate((67,68,70,69))}
    actors=[];motion=[];surface=[]
    stroke={'Rifle':'Carrier','Sidearm':'Wheel','Shotgun':'Pump','Heavy':'Belt','SMG':'Slide',
            'Marksman':'Bolt','Launcher':'Tube','Energy':'Field','Bow':'Cord','Oddity':'Petal'}
    for i,d in enumerate(NEW):
        k=FIRST+i
        f=FORMS[START+i]
        actors.append(bases[d.port]+' // '+str(k)+' '+d.name)
        recover=min(437,f.stroke+66)
        push=(1 if d.port==1 or d.rate>=160 else -1)*(4+f.lift//4)
        rise=5+f.teeth//2+f.fill//55
        roll=round(.5*f.twist)
        cant=round(.44*f.lift)*(1 if f.twist>0 else -1)
        arc=15+round(f.heel*1.29)+int(d.port==3)*4
        throw=86+f.lift
        motion.append('    {S::%-8s %3d,%3d,%3d,%3d,%3d,%3d,%3d}, // %d %s'%(
            stroke[d.arm]+',',recover,push,rise,roll,cant,arc,throw,k,d.name.lower()))
        surface.append('    {%.3ff,%.3ff,%d}, // %d %s'%(
            .652+.0035*f.fill+.007*f.teeth+.004*f.lift,.013*f.twist,0 if d.port==1 else 35,k,d.name))
    result['HandRig.cpp']=actors
    result['SurfaceFinish.h']=surface
    result['ReceiverMotion.h']=motion
    result['ArsenalForms.inl']=[native(i) for i in range(START,len(FAMILIES))]
    return result

def register():
    for filename,rows in members().items():
        path=SRC/filename
        src=path.read_bytes()
        text=src.decode('utf-8')
        newline='\r\n' if '\r\n' in text else '\n'
        lines=text.splitlines()
        end=next(i+1 for i,t in enumerate(lines) if t.lower().endswith(' // 133 celestine'))
        for n,row in enumerate(rows):
            if len(lines)<=end+n or ' // '+str(FIRST+n)+' ' not in lines[end+n]:
                lines.insert(end+n,row)
            else:
                assert lines[end+n]==row,(filename,n)
        assert lines[end:end+len(rows)]==rows
        if filename=='HandRig.cpp':
            lines=[t.replace('UE_ARRAY_COUNT(HandAnchors)==134','UE_ARRAY_COUNT(HandAnchors)==168') for t in lines]
        expected=(newline.join(lines)+newline).encode('utf-8')
        if '--write' in sys.argv and expected!=src:path.write_bytes(expected)
        assert path.read_bytes()==expected,filename
    path=SRC/'Finish.h'
    old=path.read_bytes().decode('utf-8')
    a=old.index('TEXT("celestine")')+len('TEXT("celestine")')
    b=old.index('};',a)
    stems=[f'TEXT("{d.name.lower()}")' for d in NEW]
    body=''.join(',\n    '+','.join(stems[i:i+7]) for i in range(0,len(stems),7))
    if '\r\n' in old:body=body.replace('\n','\r\n')
    expected=old[:a]+body+old[b:]
    assert old[a:b] in ('',body)
    if '--write' in sys.argv and old!=expected:path.write_bytes(expected.encode('utf-8'))
    assert path.read_bytes().decode('utf-8')==expected
    return len(NEW)

if __name__=='__main__':
    print('PASS',register(),'new grip, material, motion, geometry and model entries')
