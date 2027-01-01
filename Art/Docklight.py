"""Docklight · a kinetic harbor lantern in centimetres for Fluxfall's Outlands.

blender --background --factory-startup --python-exit-code 1 --python Art/Docklight.py
The master has an animated preview of the contact, channel, lock and rest poses.
Exported triangles use Flux's reflected winding and the same five pivots as Unreal.
"""
from math import cos, sin, tau, radians
from pathlib import Path
import sys
import hashlib
import json

sys.dont_write_bytecode=True
BASE=Path(__file__).resolve().parent
sys.path.insert(0,str(BASE))
import Beacon as B

PAINT={'iron':'142c44','bark':'276969','brass':'ec9c44','bone':'f6e9cf','salt':'53f5fa'}
PARTS=('foot','drum','cage','vane','finial')


def base():
    B.part('docklight_foot')
    B.column('iron',[(0,60),(4,60),(8,55),(9.2,43)],24,tag='Ballasted skirt')
    B.rim('brass',(0,0,5.4),59,4,3.2,24,2,label='Safety edge')
    B.column('bark',[(6,44),(10.5,42),(12,39)],20,tag='Mooring pad')
    B.rim('iron',(0,0,12),31,7,2.5,20,2,label='Groove')
    for k in range(6):
        a=tau*k/6
        B.rim('salt',(0,0,9.15),51,3.1,1.6,4,2,(a+.075,a+.68),'Lock indicators')
        B.sector(a)
        B.crown('bone',44,0,9.4,16,5,2.9,1,'Fiducial')
        B.hub('iron',(44,0,11.4),2.15,1.6,6,B.Z,'Lug')
        for side in (-1,1):
            B.box('brass',34,side*7,12.1,7,2.1,1.1,'Milled toe')
    B.sector()


def drum():
    B.part('docklight_drum')
    B.column('iron',[(10,25),(14,30),(19,30),(22,18),(28,15),(32,12),(84,12),(89,16),(94,16),
                     (98,25),(102,26),(104,19)],16,tag='Foot and stem')
    B.rim('brass',(0,0,18),30.6,4,3,16,2,label='Shoe')
    B.rim('brass',(0,0,88),16.6,4.5,4,16,2,label='Upper binding')
    B.rim('salt',(0,0,95.2),19.5,6,3.5,16,2,label='Beacon current')
    for j in range(4):
        B.sector(tau*j/4)
        B.side('bark',12,0,57,5.5,11,55,2,'Enameled post')
        B.side('bone',15.2,0,55,2.9,7,38,1.3,'Enamel inset')
        B.box('iron',16.7,0,61,1.4,3.8,19,'Socket')
        B.box('salt',17.5,0,61.7,1.7,1.9,14.8,'Tick')
        B.hub('brass',(17.9,0,42),2.35,1.8,6,label='Bronze pin')
        B.beam('brass',(18,8,20),(8,9,39),2.4,1.71,7,'Toe brace')
        B.beam('brass',(8,9,74),(18,8,100),1.71,2.4,7,'Shoulder brace')
    B.sector()
    # Recess the center of the lantern inside a copper gimbal on two trunnions.
    for s in (-1,1):
        B.beam('bark',(0,18*s,100),(0,31*s,113),5.3,4.3,8,'Cradle')
        B.beam('bark',(0,31*s,113),(0,31*s,138),4.3,4.3,8,'Cradle')
        B.hub('brass',(0,31*s,138),7,11,10,B.Y,'Axle')
        B.hub('bone',(0,37*s,138),4,1.6,8,B.Y,'Bearing')
    B.hub('iron',(0,0,138),9,54,10,B.Y,'Shaft')


def cage():
    B.part('docklight_cage')
    B.rim('iron',(0,0,0),29,6,12,24,0,label='Bearing ring')
    for s in (-1,1):
        B.rim('brass',(5*s,0,0),30,3.8,4,24,0,label='Copper race')
        B.rim('bone',(6*s,0,0),23,2.6,4,20,0,label='Porcelain lip')
        B.rim('salt',(8*s,0,0),19.4,3.1,2,20,0,label='Prism')
        B.hub('bark',(6*s,0,0),16.8,3.5,16,label='Glass seat')
        # A four-sided Fresnel star with two opposed faces. Keep the luminous
        # facets legible without turning the entire beacon into an emissive disc.
        B.oculus('salt',(s*10,0,0),[(-3,9),(0,14.5),(3,9)],8,'Tide glass')
        B.oculus('bone',(s*14,0,0),[(-1,7),(0,9.5),(1,7)],4,'North')
        for j in range(8):
            a=j*tau/8
            B.hub('iron',(s*7.4,26.4*cos(a),26.4*sin(a)),1.5,1.7,6,label='Dial pin')
    B.column('brass',[(28,5),(35,3),(39,1.4)],6,tag='Needle')
    B.column('brass',[(-35,3),(-28,5)],6,tag='Heel')


def vane():
    B.part('docklight_vane')
    for j in range(3):
        a=tau*j/3
        B.rim('brass',(0,0,0),18,3,4,5,2,(a+.14,a+1.93),'Bail')
        B.rim('salt',(0,0,0),18.6,1.6,1.5,5,2,(a+.44,a+1.6),'Bail light')
        B.sector(a)
        B.crown('bark',18,0,0,8.3,8.3,10,1.8,'Vane seat')
        B.beam('bone',(18,0,-2),(22,0,10),3.4,1.5,5,'Sail')
        B.beam('salt',(22,0,9),(23.5,0,15),1.6,.66,5,'Tip')
    B.sector()


def finial():
    """Sextant points leave each objective's live status lamp exposed."""
    B.part('docklight_finial')
    for k in range(4):
        a=tau*k/4.
        B.sector(a)
        for s in (-1,1):
            # Plates taper as they climb the diamond. Riveted enamel band.
            B.beam('iron',(16,0,0),(0,0,s*20),2.8,1.75,5,'Cardinal')
            B.beam('brass',(17.9,0,1*s),(1.15,0,s*21),1.6,.6,5,'Gilt rail')
        B.hub('bark',(16,0,0),4.6,5.8,6,label='Clasp')
        B.hub('bone',(19,0,0),3,1.6,6,label='Needle')
        B.hub('salt',(20,0,0),1.65,1.3,6,label='Guide')
    B.sector()
    for s in (-1,1):
        B.hub('brass',(0,0,s*20),3.25,3.3,8,B.Z,'Pivot')
        B.hub('salt',(0,0,s*22),1.97,2.2,6,B.Z,'Star')


def build():
    B.models.clear()
    B.palette=PAINT
    base()
    drum()
    cage()
    vane()
    finial()
    assert list(B.models)==['docklight_'+s for s in PARTS]
    return B.models


def preview(models):
    import bpy
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene=bpy.context.scene
    scene.unit_settings.system='METRIC'
    scene.unit_settings.scale_length=.01
    scene.render.fps=30
    scene.frame_start=1
    scene.frame_end=145
    library={}
    for k,v in PAINT.items():
        rgb=[c/255 for c in bytes.fromhex(v)]
        tint=tuple(c/12.92 if c<=.04045 else ((c+.055)/1.055)**2.4 for c in rgb)+(1.,)
        mat=bpy.data.materials.new(k.upper())
        mat.diffuse_color=tint
        if mat.node_tree is None:mat.use_nodes=True
        graph=mat.node_tree.nodes.get('Principled BSDF')
        graph.inputs['Base Color'].default_value=tint
        graph.inputs['Metallic'].default_value=.71 if k in ('brass','iron') else .19
        graph.inputs['Roughness'].default_value=.27 if k=='brass' else .39
        if k=='salt':
            graph.inputs['Emission Color'].default_value=tint
            graph.inputs['Emission Strength'].default_value=3.4
        library[k]=mat
    for key,solids in models.items():
        pts,faces,colours=[],[],[]
        for label,swatch,points,polys in solids:
            first=len(pts)
            for face in polys:
                for k in range(1,len(face)-1):
                    faces.append((first+face[0],first+face[k],first+face[k+1]))
                    colours.append(list(PAINT).index(swatch))
            pts.extend(points)
        data=bpy.data.meshes.new(key)
        data.from_pydata(pts,[],faces)
        assert not data.validate(verbose=True)
        for m in library.values():data.materials.append(m)
        uv=data.uv_layers.new(name='Workshop triplanar')
        for p,swatch in zip(data.polygons,colours):
            p.material_index=swatch
            n=max(range(3),key=lambda i:abs(p.normal[i]))
            for corner in p.loop_indices:
                pt=data.vertices[data.loops[corner].vertex_index].co
                uv.uv[corner].vector=(pt[(n+1)%3]/32,pt[(n+2)%3]/32)
        obj=bpy.data.objects.new(key,data)
        scene.collection.objects.link(obj)
        obj['Triangles']=len(faces)
        obj['Digest']=hashlib.sha256((B.OUT/(key+'.tri')).read_bytes()).hexdigest()
        if key.endswith('cage'):
            obj.location.z=138.
            for frame,angle in ((1,-6),(32,0),(65,6),(99,0),(128,-5),(145,0)):
                obj.rotation_euler.x=radians(angle)
                obj.keyframe_insert('rotation_euler',frame=frame)
        elif key.endswith('finial'):
            for frame,z in ((1,220),(31,220),(64,227),(97,234),(115,238),(145,234)):
                obj.location.z=z
                obj.rotation_euler.z=radians(46.*(frame-1)/30.)
                obj.keyframe_insert('location',frame=frame)
                obj.keyframe_insert('rotation_euler',frame=frame)
        elif key.endswith('vane'):
            for frame,z,angle in ((1,181,0),(31,181,12),(64,188,85),(97,195,156),(115,199,180),(145,195,187)):
                obj.location.z=z
                obj.rotation_euler.z=radians(angle)
                obj.keyframe_insert('location',frame=frame)
                obj.keyframe_insert('rotation_euler',frame=frame)
    for label,frame in (('Approach',1),('Begin channel',31),('Lock',97),('Rest',145)):
        scene.timeline_markers.new(label,frame=frame)
    scene.frame_set(64)
    for area in bpy.context.screen.areas:
        if area.type=='VIEW_3D':
            area.spaces.active.shading.color_type='MATERIAL'
            view=area.spaces.active.region_3d
            view.view_location=(0,0,103)
            view.view_distance=302
    bpy.context.preferences.filepaths.save_version=0
    bpy.ops.wm.save_as_mainfile(filepath=str(BASE/'Docklight.blend'),compress=True)


def inspect(models):
    """Check an opened .blend against both the generator and runtime triangles."""
    import bpy
    assert Path(bpy.data.filepath).resolve()==(BASE/'Docklight.blend').resolve()
    scene=bpy.context.scene
    assert set(scene.objects.keys())==set(models)
    assert (scene.frame_start,scene.frame_end,scene.render.fps)==(1,145,30)
    faces=0
    for key,records in models.items():
        item=scene.objects[key]
        mesh=item.data
        export=(B.OUT/(key+'.tri')).read_bytes()
        assert item['Digest']==hashlib.sha256(export).hexdigest()
        assert len(mesh.polygons)==item['Triangles']==len(export.splitlines())==sum(1 for _ in B.tris(records))
        assert len(mesh.uv_layers)==1 and mesh.uv_layers.active.name=='Workshop triplanar'
        for face,line in zip(mesh.polygons,export.splitlines(),strict=True):
            color=mesh.materials[face.material_index].name.lower()
            row=line.split()
            assert bytes(map(int,row[:3]))==bytes.fromhex(PAINT[color])
            assert face.area>.002 and len(face.vertices)==3
            a,b,c=face.vertices
            xyz=[v for j in (a,c,b) for v in mesh.vertices[j].co]
            assert max(abs(x-float(y)) for x,y in zip(xyz,row[3:],strict=True))<.0001
            faces+=1
    for frame in range(1,146):
        scene.frame_set(frame)
        lamp=scene.objects['docklight_cage']
        vane=scene.objects['docklight_vane']
        assert lamp.location.z==138 and abs(lamp.rotation_euler.x)<=radians(6.01)
        assert 180.9<=vane.location.z<=199.1
        assert abs(scene.objects['docklight_finial'].location.z-vane.location.z-39.)<.01
        if frame in (1,97,145):
            assert abs(vane.location.z-(181. if frame==1 else 195.))<.01
    print('Docklight scene PASS',faces,'triangles, 145 keyed samples, all colors, matching UVs and runtime pivots')


if __name__=='__main__':
    models=build()
    if '--audit' in sys.argv:
        inspect(models)
    else:
        B.write()
        if 'bpy' in sys.modules:
            preview(models)
    print('Docklight',json.dumps({k:sum(1 for _ in B.tris(items)) for k,items in models.items()}))
