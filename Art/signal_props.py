"""Low-poly level dressing. +X forward, Z=0 at base."""
import sys
from pathlib import Path
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from expansion import *
from mathutils import Matrix

group('brazier',(0,-125,0))
for z,h,r,c in [(4,8,43,black),(10,4,38,steel),(37,50,23,gun),(66,9,32,orange),
                (76,11,39,black),(85,8,47,gun),(94,10,43,ink),(99,2,40,red)]:
    tube(c,0,0,z,h,r,'z',8)
for j in range(6):
    a=pi*j/3
    def p(r,z):return (r*cos(a),r*sin(a),z)
    beam(gun,p(33,7),p(25,70),8,6,5)
    beam(gold,p(34,16),p(29,53),3,None,4)
    beam(black,p(41,79),p(47,113),6,4,5)
    beam(orange,p(44,95),p(47,111),5,4,5)
    beam(red,p(25,98),p(17,121+j%3*6),9,.6,5)
    beam(gold,p(21,98),p(31,115-j%3*4),8,.5,5)
skin(orange,[(0,0,98,27,27),(-4,3,119,15,15),(9,0,141,.7,.7)],7)
beam(red,(-9,-6,98),(-12,-9,132),12,1,6)
export()
group('dish',(0,87,0))
for z,h,r,c in [(5,10,49,ink),(13,6,41,steel),(30,28,32,gun),(39,9,34,teal),
                (54,19,24,black),(65,6,35,gun),(71,7,33,steel)]:
    tube(c,0,0,z,h,r,'z',10)
for s in sides:
    segment(black,(0,s*24,72),(-23,s*20,129),15)
    tube(gun,-23,s*24,124,17,16,'y',8)
    tube(orange,-23,s*34,124,5,10,'y',8)
    tube(ink,-23,s*37,124,3,6,'y',8)
# Shallow paraboloid segmented into individual collector tiles.
M=Matrix.Translation((-17,0,127))@Matrix.Rotation(radians(-31),4,'Y')
def dishpoint(r,a,x=0):
    return M@Vector((r*r/235+x,r*cos(a),r*sin(a)))
for i in range(10):
    a=2*pi*i/10
    b=a+2*pi/10
    tile=white if i%5 else teal
    vs=[dishpoint(r,u,d) for d in (-3,0) for r in (5,37,77) for u in (a+.005,b-.005)]
    fs=[(0,1,7,6),(4,10,11,5)]
    for k in (0,2):
        fs.extend([tuple(k+j for j in face) for face in [(0,2,3,1),(6,7,9,8),(0,6,8,2),(1,3,9,7)]])
    mesh=bpy.data.meshes.new('Collector')
    mesh.from_pydata(vs,[],fs)
    bm=bmesh.new();bm.from_mesh(mesh)
    bmesh.ops.recalc_face_normals(bm,faces=list(bm.faces));bm.to_mesh(mesh);bm.free()
    mesh.materials.append(tile)
    ob=bpy.data.objects.new('Collector',mesh)
    kit.col.objects.link(ob);ob.parent=kit.root
    beam(gun,dishpoint(77,a),dishpoint(77,b),2.7,None,5)
    beam(gray,dishpoint(9,a,-8),dishpoint(77,a,-8),2,None,4)
    if i in (0,3,7):beam(black,dishpoint(68,a),dishpoint(0,0,70),1.7,None,5)
for start,end,r,c in [(-13,7,14,gun),(61,81,8,orange),(79,92,6,ink),(92,95,5,blue)]:
    beam(c,dishpoint(0,0,start),dishpoint(0,0,end),r,None,8)
export()
frame('Signal',(0,0,95),(470,-405,305),438,(1090,760))


