"""Generate the single normalized dovetail mount and two physical scaling examples."""
from pathlib import Path
import sys
sys.dont_write_bytecode=True
HERE=Path(__file__).resolve().parent
sys.path.insert(0,str(HERE))
from Prismforge import start, box, panel, beam, triangles, library, X,Y,Z,shape,rounded
def design():
    start('prism_shoe')
    def slab(name,material,sections):
        shape(name,material,[[(x,y,z) for x,y in rounded(0,0,w,d,b)] for z,w,d,b in sections])
    slab('Lower saddle','dark',[(-.5,.87,.81,.075),(-.4,1,1,.1),(-.28,1,1,.1),(-.17,.82,.76,.07)])
    slab('Tongue','iron',[(-.2,.79,.71,.085),(.21,.79,.71,.085)])
    slab('Dovetail','dark',[(.13,.80,.73,.05),(.29,1,.98,.085),(.42,1,.98,.085),(.5,.96,.95,.073)])
    for sign in (-1,1):
        for k in (-1,1):
            beam('Locking pin','brass',(k*.27,.337*sign,.01),(k*.27,.412*sign,.01),.084,.071,8)
        box('dark',0,.36*sign,.01,.177,.046,.248,.014)
        box('brass',0,.392*sign,.01,.094,.034,.13,.012)
    return library['prism_shoe']
paint={'iron': (82,93,97),'dark':(29,37,49),'brass':(196,155,85)}
def generate():
    parts=design()
    lines=[]
    for mat,a,b,c in triangles(parts):
        items=list(map(str,paint[mat]))+['%.6f'%t for t in a+c+b]
        lines.append(' '.join(items))
    name=HERE.parent/'Content'/'Models'/'prism_shoe.tri'
    name.write_bytes(('\n'.join(lines)+'\n').encode('ascii'))
    print(name,len(lines),'triangles')
    if 'bpy' not in sys.modules:return
    import bpy,math
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene=bpy.context.scene
    scene.unit_settings.system='METRIC'
    scene.unit_settings.scale_length=.01
    mats={}
    for key,rgb in paint.items():
        m=bpy.data.materials.new(key)
        m.diffuse_color=[(x/255.)**2.2 for x in rgb]+[1.]
        m.metallic=.8;m.roughness=.34
        mats[key]=m
    for i,name in enumerate(('Rail adapter','Receiver adapter')):
        pivot=bpy.data.objects.new(name,None)
        scene.collection.objects.link(pivot)
        pivot.empty_display_size=.5
        pivot.scale=(3.64,1.87,.88) if i else (2.7,2.06,1.14)
        pivot.location=(0,5*i-2.5,0)
        pivot.rotation_euler.x=math.radians(-90*i)
        for title,s,pts,faces in parts:
            mesh=bpy.data.meshes.new(title)
            mesh.from_pydata(pts,[],faces);mesh.update()
            o=bpy.data.objects.new(title,mesh)
            scene.collection.objects.link(o)
            o.parent=pivot
            mesh.materials.append(mats[s])
    bpy.context.preferences.filepaths.save_version=0
    bpy.ops.wm.save_as_mainfile(filepath=str(HERE/'PrismMount.blend'),compress=True)
if __name__=='__main__':generate()

