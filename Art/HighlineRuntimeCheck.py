"""Read-only sanity pass over the HandRig source and the Highline Blender exports.
No Unreal or game launch. Run with python -B HighlineRuntimeCheck.py.
"""
import re,sys
from pathlib import Path
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from HighlinePose import HERE,OUT,NAMES,GRIPS,reload_socket,receiver,magazine,reload_wrist,add,spin,math
runtime=HERE.parent/'Source'/'Flux'
field=(runtime/'Field.cpp').read_text(encoding='utf-8-sig')
rig=(runtime/'HandRig.cpp').read_text(encoding='utf-8-sig')
rows=rig.split('static const FHandAnchor HandAnchors[] = {')[1].split('};')[0].strip().splitlines()
assert len(rows)==57 and len(NAMES)==26
from VectorQA import GRIPS as ADD_GRIPS,LOADS as ADD_LOADS,RIGS as NEW_RIGS,reloadpose as new_pose
from KilnQA import GRIPS as K_GRIPS,LOADS as K_LOADS,RIGS as K_RIGS,reloadpose as k_pose
from GlassFit import receiver as pair_receiver
N_GLASS=['duet','hailstone','shiver','diadem']
import LodestarFit,BrasslineFit,AuroraFit
from HighlinePose import smooth,mix
# Keep the four refitted magazine sockets separate from the original Blender poses.
# Each tuple is the adjusted receiver-local contact and socket rotation.
CALIBRATED={
    'pistol':((-5.2,0.,-15.33),(0.,0.,-90.)),
    'revolver':((2.8,-6.283,1.68),(0.,0.,0.)),
    'hailstone':((12.,-14.4,-21.32),(0.,0.,0.)),
    'diadem':((-6.88,0.,-19.66),(0.,0.,-90.)),
}
EXTRA=[(module,j,name) for module in (LodestarFit,BrasslineFit,AuroraFit)
       for j,name in enumerate(module.RIGS)]
# Afterstorm fits the Aurora palm and feed hardware. The reload cam
# is individual and is sampled from the native replay at startup.
from AfterstormReplay import NAMES as STORM, seat as stormseat, readout
EXTRA.extend((AuroraFit,stormseat(k),name) for k,name in enumerate(STORM))
# The three single weapons reuse the verified cradle, vertical grip and paired-hand grip.
K_SOURCE=(0,4,3,0)
support=OUT
parts=re.findall(r'TEXT\("(\w+)"\)',rig.split('static const TCHAR* const Names[] = {')[1].split('};')[0])
assert len(parts)==len(set(parts))==17 and parts[13:]==['meter','hand_cast_index','hand_cup_index','hand_point_index']
assets=parts[:13]
for prefix in ('lens_g_', 'lens_m_', 'lens_a_'):
    assert 'TEXT("'+prefix+'")' in rig
    assets.extend(prefix+n for n in parts)
assert len(assets)==len(set(assets))==64
assert all((OUT/(n+'.tri')).stat().st_size>100 for n in assets)
badges=re.findall(r'TEXT\("(\w+)"\)',field.split('void AField::BadgeSwap(){')[1].split('static_assert')[0])
assert len(badges)==22 and badges[-4:]==["rill","orris","suri","kest"]
for idx,n in enumerate(badges):
    assert (support/(n+('_pin' if idx<8 else '')+'.tri')).exists(),n
assert 'TEXT("_frame")' in field and 'Hands.RestoreVisibility(*this)' in field and 'Hands.Move(*this,T,Dt)' in field
assert field.index('ReloadMag->SetRelativeLocationAndRotation(FVector(-4*Drop')<field.index('Hands.Move(*this,T,Dt)')
assert 'FluxLoadGlove' not in rig.split('void FFluxHandRig::Move(')[1]
assert 'PreviousCasts' in field and 'PreviousHeroCooldown' in field and 'Hands.Cue(FFluxHandRig::Cup,Spellhand::Mend)' in field
assert 'int32(UE_ARRAY_COUNT(FluxHands::HandAnchors))' in rig
def values(group):return tuple(map(float,group.split(',')))
def close(a,b):return math.dist(a,b)<.001
minimum=100.
models=NAMES+list(NEW_RIGS)+list(K_RIGS)+N_GLASS+[name for _,_,name in EXTRA]
assert len(models)==len(set(models))==len(rows)
for i,name in enumerate(models):
    row=rows[i]
    assert row.lower().endswith('// '+str(i)+' '+name), (i,name,row)
    slot,load=re.findall(r'Rig::(\w+)',row)
    pos,rotation,target,offset=[values(x) for x in re.findall(r'F(?:Vector|Rotator)\(([^)]+)\)',row)]
    if i>=39:
        family,idx,n=EXTRA[i-39]
        g,p=family.SUPPORT[idx];r=family.ANGLES[idx]
        h,q=family.LOADS[idx];v=(0,0,0)
    elif i<26:
        g,p,r=GRIPS[i];h,q,v,kind=reload_socket(i)
    elif i>=30:
        index=i-30 if i<35 else K_SOURCE[i-35]
        g,p,r=K_GRIPS[index];h,q,v=K_LOADS[index]
    else:
        g,p,r=ADD_GRIPS[i-26];h,q,v=ADD_LOADS[i-26]
    if name in CALIBRATED:q,v=CALIBRATED[name]
    assert slot.lower()==g and load.lower()==h and close(pos,p) and close(rotation,r) and close(target,q) and close(offset,v),(i,name,slot,load,pos,rotation,target,offset)
    assert (OUT/(name+'_frame.tri')).stat().st_size>100
    for j in range(101):
        t=j/100
        if i==35:
            wrists=[]
            for hand in (1,-1):
                u=max(0,min(1,(t-(.12 if hand<0 else 0))/.88))
                gun,angles=pair_receiver(0,t=u,hand=hand)
                wrist=add(gun,spin((-6.,hand*4.,-9.),angles))
                wrists.append(wrist)
                assert wrist[0]>20 and wrist[1]*hand>3.
                minimum=min(minimum,wrist[0])
            assert math.dist(*wrists)>10
            continue
        if i>=39:
            pose,anchor,rot=family.grip(idx,t)
            if i>=53:
                *_,roll,pitch,yaw,lift=readout(i-53,1)
                gun,angles=family.receiver(idx,t=t,angle=(roll,pitch,yaw,lift))
            else:gun,angles=family.receiver(idx,t=t)
            mp,mr,_=family.magazine(t,idx) if family is AuroraFit else family.magazine(t)
        else:
            pose,anchor,rot=reload_wrist(i,t) if i<26 else new_pose(i-26,t) if i<30 else k_pose(index,t)
            gun,angles=receiver(i if i<26 else 0,reload=t)
            mp,mr,_=magazine(t)
            if name in CALIBRATED:
                if i==1:
                    grasp=smooth(.04,.24,t)*(1-smooth(.64,.88,t))
                    contact=add(q,(0,0,-10*(1-smooth(.25,.47,t))))
                else:
                    grasp=smooth(.03,.16,t)*(1-smooth(.7,.94,t))
                    contact=add(mp,spin(q,mr))
                arc=math.sin(math.pi*grasp)
                anchor=add(mix(p,contact,grasp),(-1.6*arc,-12.8*arc,-5*arc))
        depth=add(gun,spin(anchor,angles))[0]
        assert depth>20,(name,j,depth)
        minimum=min(minimum,depth)
        if i not in [1,2] and 16<=j<=70:
            assert pose==h and close(anchor,add(mp,spin(target,mr))),(name,j,anchor,target)
    for ads in [0,1]:
        cam,r=family.receiver(idx,ads=ads) if i>=39 else receiver(i if i<26 else 0,ads)
        assert add(cam,spin(p,r))[2]<-10,(name,ads)
print(f'PASS: {len(rows)} anchors, {len(assets)} hand meshes, {len(badges)} pins, {len(rows)*101} pose samples, min reload depth {minimum:.2f} cm')
