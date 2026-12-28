import bpy,sys,json
from pathlib import Path
sys.dont_write_bytecode=True
here=Path(__file__).resolve().parent
root=here.parents[1]
names="vega moss lux flint nyx sol rook iris tern briar lyra beryl".split()
def load():
 bpy.ops.wm.read_factory_settings(use_empty=True)
 bpy.context.preferences.filepaths.save_version=0
 for file in ['FlightDeck','Starfall']:
  with bpy.data.libraries.load(str(root/'Art'/(file+'.blend')),link=False) as (r,w):w.collections=list(r.collections)
  for c in w.collections:
   bpy.context.scene.collection.children.link(c)
   bpy.context.view_layer.update()
   h=c.name.split('_')[0].lower()
   data=[]
   for obj in c.objects:
    if obj.type!='MESH' or file=='Starfall' and obj.name!='deck_'+h:continue
    g=obj.data;g.calc_loop_triangles()
    if file=='FlightDeck':
     m=next(x for x in c.objects if x.type=='EMPTY' and x.parent is None).matrix_world.inverted()@obj.matrix_world
     points=[m@v.co for v in g.vertices]
     for p in points:p.z-=52
     chunks=[list(range(len(points)))]
    else:
     points=[v.co for v in g.vertices]
     chunks=[];edges=[set() for p in points]
     for e in g.edges:
      a,b=e.vertices;edges[a].add(b);edges[b].add(a)
     seen=set()
     for i in range(len(points)):
      if i in seen:continue
      todo=[i];seen.add(i)
      for j in todo:
       for k in edges[j]-seen:todo.append(k);seen.add(k)
      chunks.append(todo)
    faces=[[] for p in points]
    for tr in g.loop_triangles:
     a,b,d=tr.vertices
     if (points[b]-points[a]).cross(points[d]-points[a]).length<1.e-4:continue
     faces[a].append((list(g.materials[tr.material_index]['rgb']),a,b,d))
    for chunk in chunks:
     idx={k:i for i,k in enumerate(chunk)}
     label=obj.name.split('.')[0] if file=='FlightDeck' else obj.vertex_groups[g.vertices[chunk[0]].groups[0].group].name
     data.append((label,[tuple(points[k]) for k in chunk],[(color,idx[a],idx[b],idx[d]) for k in chunk for color,a,b,d in faces[k]]))
   yield h,data
if __name__=='__main__':
 for h,data in load():
  (here/(h+'.json')).write_text(json.dumps(data))
  with open(here/(h+'.txt'),'w') as f:
   for i,(label,pts,tri) in enumerate(data): print(i,label,*('%2.0f:%2.0f'%(min(x),max(x)) for x in zip(*pts)),file=f)

