"""Assemble and verify ArsenalWorks.blend and the --tide book ArsenalTide.blend."""
from pathlib import Path
import sys
sys.dont_write_bytecode=True
HERE=Path(__file__).resolve().parent
sys.path.insert(0,str(HERE))
import AtelierStudio as craft
import bpy,numpy as np
from ArsenalDesign import FAMILIES,NAMES,HOUSES,house,first
from ArsenalForge import SLOTS,build,library,PALETTE,TRI
from ArsenalLedger import short
ROOT=HERE.parent
QA=ROOT/'Saved'/'AtelierChecks' if (ROOT/'Flux.uproject').is_file() else ROOT/'QA'/'Study'
TIDE='--tide' in sys.argv
FILE=HERE/('ArsenalTide.blend' if TIDE else 'ArsenalWorks.blend')
EDITION=range(67,len(FAMILIES)) if TIDE else range(67)
JOINTS=('receiver','mag','action','rotor','pawl_l','pawl_r','trigger','cam')
DATA,FRAMES,FPS=craft.read_motion(QA/'AtelierPoses.bin',0x41524D53)
assert DATA.shape==(len(FAMILIES),241,8,9) and FPS==60

def studio(i,scene):
    spec,body,trim,glow,_=build(i)
    h=house(i);name=spec.name
    scene.name=f'{i+67:03d}    {HOUSES[h]}    /    {name}'
    scene['Index']=i
    scene['Operating note']=short(i,0)
    scene['Release']=spec.gift
    scene['Flight']=spec.flight
    scene['Socket']=53+spec.port
    scene['Model']=67+i
    scene['First weapon']=first(i)
    scene['Variants']=first(i+1)-first(i)
    scene.frame_start=1;scene.frame_end=FRAMES;scene.render.fps=FPS
    for t,label in [(0,'Inspection'),(11,'Release'),(42,'Charge'),(69,'Special'),(104,'Reload'),(240,'Home')]:
        scene.timeline_markers.new(label,frame=t+1)
    box=bpy.data.collections.new(name+'  Mechanism')
    scene.collection.children.link(box)
    root=bpy.data.objects.new(name+'  Receiver',None)
    root.empty_display_type='ARROWS';root.empty_display_size=2
    box.objects.link(root)
    root['joint']=0
    craft.curves(root,map(craft.receiver,DATA[i,:,0]))
    points=[]
    def pigment(role):
        metal='light' if role==glow else 'seal' if role in ('black','graph','void') else 'anodized' if role==body else 'inlay'
        return craft.alloy(h,metal,PALETTE[role])
    for j,slot in enumerate(SLOTS):
        key=NAMES[i]+'_'+slot
        o=craft.textured_mesh(key,library[key],pigment,5.17+(i%7)*.585)
        o.parent=root
        box.objects.link(o)
        o['slot']=slot;o['file']=key+'.tri'
        if slot in JOINTS:
            joint=JOINTS.index(slot)
            o['joint']=joint
            craft.curves(o,map(craft.receiver,DATA[i,:,joint]))
        p=np.empty((len(o.data.vertices),3),dtype=np.float32)
        o.data.vertices.foreach_get('co',p.ravel())
        points.append(p)
    p=np.vstack(points)
    a,b=p.min(0),p.max(0)
    midpoint=(a+b)*.5
    span=max(b[0]-a[0],1.92*(b[2]-a[2]),38.)
    craft.lights(scene,name,midpoint,float(span*1.18),(.32,-1.,.226))
    scene.frame_set(1)
    print(f'Scene {i+67:03d}   {name:14s} {len(p):6d} vertices    {short(i,0)}',flush=True)

def check(which):
    tested=faces=0;worst=0
    assert len(bpy.data.scenes)==len(EDITION)
    assert {s['Index'] for s in bpy.data.scenes}==set(EDITION)
    for die in (craft.DIES[5:7] if TIDE else craft.DIES[:5]):
        image=bpy.data.images.get(f'T_Atelier_{die}.tga')
        assert image and image.packed_file and tuple(image.size)==(2048,2048),die
    for scene in bpy.data.scenes:
        i=scene['Index']
        if i not in which:continue
        bpy.context.window.scene=scene
        scene.view_layers[0].update()
        joints={o['joint']:o for o in scene.objects if 'joint' in o}
        assert set(joints)==set(range(8))
        weapons=[o for o in scene.objects if 'slot' in o]
        assert len(weapons)==9 and set(o['slot'] for o in weapons)==set(SLOTS)
        for o in weapons:
            faces+=craft.geometry_test(o,TRI/o['file'])
        for t in range(FRAMES):
            scene.frame_set(t+1)
            parent=craft.receiver(DATA[i,t,0])
            for j,o in joints.items():
                goal=parent if not j else parent@craft.receiver(DATA[i,t,j])
                err=np.abs(np.asarray(o.matrix_world)-np.asarray(goal))
                delta=np.max(err[:3,3])+np.max(err[:3,:3])*85
                tested+=1;worst=max(worst,delta)
                assert delta<.002,(i,t,j,delta)
        print(f'Checked   {scene.name}    peak {worst:.7f} cm',flush=True)
    print('PASS',len(which),'scenes',faces,'triangles',tested,'transforms. Peak drift',worst,'cm.',flush=True)
def main():
    args=sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else []
    which=[int(n) for n in args if n.isdigit()] or list(EDITION)
    if '--check' in args:
        check(which);return
    if '--existing' not in args:
        bpy.ops.wm.read_factory_settings(use_empty=True)
        bpy.context.preferences.filepaths.save_version=0
        for j,i in enumerate(which):
            studio(i,bpy.context.scene if not j else bpy.data.scenes.new(NAMES[i]))
        if '--quick' not in args:
            assert set(which)==set(EDITION)
            bpy.ops.wm.save_as_mainfile(filepath=str(FILE),compress=True)
    if '--render' in args:
        for s in bpy.data.scenes:
            i=s['Index']
            if i in which:craft.tray(s,QA/f'Study-{i:02d}.png',samples=6,percent=60)
if __name__=='__main__':main()
