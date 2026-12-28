import bpy,sys,json,os
from pathlib import Path
here=Path(__file__).resolve().parent;sys.path.insert(0,str(here));sys.dont_write_bytecode=True
from Gear import *
from mathutils import Matrix
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.context.preferences.filepaths.save_version=0
scene=bpy.context.scene
scene.unit_settings.system='METRIC'
scene.unit_settings.scale_length=.01
scene.unit_settings.length_unit='CENTIMETERS'
out=here.parents[1]/'Content/Models';out.mkdir(parents=True,exist_ok=True)
counts={}
def material(rgb):
 label='%02X%02X%02X'%rgb
 if label in bpy.data.materials:return bpy.data.materials[label]
 m=bpy.data.materials.new(label);m['rgb']=list(rgb)
 m.diffuse_color=[(v/255)**2.2 for v in rgb]+[1];m.metallic=.5;m.roughness=.32
 return m
for k,h in enumerate(names):
 d=json.load(open(here/(h+'.json')))
 groups,limits=make(k,d)
 coll=bpy.data.collections.new(h.capitalize()+' | '+WORK[k]);scene.collection.children.link(coll)
 joints=[];sizes=[];nnew=0;boxes=[]
 for i,(name,g) in enumerate(zip(parts,groups)):
  joint=bpy.data.objects.new(h+'.'+name+'.pivot',None);coll.objects.link(joint)
  parent=[None,0,1,1,1,2][i]
  if parent is not None:
   joint.parent=joints[parent];joint.location=Vector(PIVOTS[i])-Vector(PIVOTS[parent])
  else:joint.location=(0,k*132,0)
  joints.append(joint)
  vs=[];fs=[];colors=[];slots={};lines=[]
  for j,(tag,p,tris) in enumerate(g):
   b=len(vs);vs.extend(p)
   for rgb,a,u,v in tris:
    rgb=tuple(rgb)
    fs.append((b+a,b+u,b+v));colors.append(slots.setdefault(rgb,len(slots)))
    lines.append('%d %d %d '%rgb+' '.join('%.4f'%z for pt in (p[a],p[v],p[u]) for z in pt)+'\n')
   if j>=limits[i]:nnew+=len(tris)
  key='deck_'+h+'_'+name
  (out/(key+'.tri')).write_bytes(''.join(lines).encode('ascii'))
  sizes.append(len(fs))
  geo=bpy.data.meshes.new(key);geo.from_pydata(vs,[],fs);geo.update()
  for rgb in slots:geo.materials.append(material(rgb))
  geo.polygons.foreach_set('material_index',colors)
  ob=bpy.data.objects.new(key,geo);coll.objects.link(ob);ob.parent=joint;ob.location=-Vector(PIVOTS[i])
  ob['source_count']=sum(len(x[2]) for x in g[:limits[i]])
  boxes.append([ob['source_count'],len(fs),len(slots)])
 print(h,sizes,sum(sizes),nnew)
 counts[h]=boxes
 from Bake import bake
 bake(scene,here,k,joints)
(here/'counts.json').write_text(json.dumps(counts))
scene.frame_set(1)
bpy.context.view_layer.update()
bpy.ops.wm.save_as_mainfile(filepath=str(here/'Portraits.blend'),compress=True)


