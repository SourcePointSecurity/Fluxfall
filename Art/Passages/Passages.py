"""Rebuild original Alpine, Excavation and Nightlife kits and shared action library."""
import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).parent))
sys.dont_write_bytecode=True
import Fascia, Craft, Homes, Landscape, Props, Rolling, Landmarks, Locks
from Builder import *
for d in range(3):
    (Landscape.highland,Landscape.desert,Landscape.rain)[d]()
    (Homes.rise,Homes.dig,Homes.rain)[d]()
    Craft.rail_set(d)
    Props.make(d)
    Landmarks.portals(d)
    Landmarks.station(d)
    (Landmarks.alpine_tower,Landmarks.sun_dial,Landmarks.market)[d]()
    (Rolling.tram,Rolling.dig,Rolling.rain)[d]()
    Locks.openers(d)
    (Fascia.belfry,Fascia.stela,Fascia.fish)[d]()
    Fascia.trim(d)
    Fascia.horizon(d)
print('Built',len(totals),'assets',sum(totals.values()),'faces')
if bpy:
    scene.frame_start=1
    scene.frame_end=240
    scene.render.fps=30
    for name,location in catalog:
        ob=bpy.data.objects[name]
        _,district,key=name.split('_')
        ob['Source']='Passages | '+district
        for frame in range(1,242,12):
            t=(frame-1)/240
            sweep=(1-cos(2*pi*t))*.5
            if key=='door':ob.location.y=location[1]+534*sweep
            elif key=='lid':ob.rotation_euler.y=-1.84*sweep
            elif key=='flap':ob.rotation_euler.y=.08*sin(8*pi*t)
            elif key in ('clue','key'):
                ob.location.z=location[2]+7*sin(4*pi*t)
                ob.rotation_euler.z=.34*sin(2*pi*t)
            elif key in ('rotor','spool'):
                ob.rotation_euler[2 if district=='rise' and key=='rotor' else 0]=(4*pi if key=='spool' else 2*pi)*t
            elif key=='vehicle':
                ob.location.x=location[0]+460*sin(2*pi*t)
                ob.location.z=location[2]-84*cos(2*pi*t)**2
            else:break
            ob.keyframe_insert(data_path='location',frame=frame)
            ob.keyframe_insert(data_path='rotation_euler',frame=frame)
    scene.frame_set(1)
    bpy.ops.wm.save_as_mainfile(filepath=str(root/'Art/Passages/Passages.blend'),compress=True)

