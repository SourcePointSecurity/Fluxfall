"""Sample BladeView in camera space. Units are cm, +X forward, +Y right, +Z up.
Used by TackleCheck and available to scripts in headless Blender.
"""
from pathlib import Path
import re
import numpy as np

cpp=(Path(__file__).resolve().parents[1]/'Source/Flux/BladeView.cpp').read_text()
def table(marker,n):
    body=cpp.split(marker)[1].split('};')[0]
    body=re.sub('//.*','',body)
    return np.array(list(map(float,re.findall(r'-?[\d.]+',body)))).reshape((-1,n))
sockets=table('FStrike Cuts[][3]=',5)
actions=table('FAction Actions[]=',9)
assert sockets.shape==(36,5) and actions.shape==(12,9)
def ease(a,b,t):
    s=np.clip((t-a)/(b-a),0,1)
    return s*s*(3-2*s)
def axis(yaw,pitch,roll):
    y,p,r=np.broadcast_arrays(yaw,-pitch,-roll)
    cy,sy,cp,sp,cr,sr=np.cos(y),np.sin(y),np.cos(p),np.sin(p),np.cos(r),np.sin(r)
    col=lambda a,b,c:np.stack((a,b,c),axis=-1)
    return np.stack((col(cy*cp,sy*cp,-sp),col(cy*sp*sr-sy*cr,sy*sp*sr+cy*cr,cp*sr),
                     col(cy*sp*cr+sy*sr,sy*sp*cr-cy*sr,cp*cr)),axis=-1)

def swing(i,t,combo,heavy,motion=1.,impact=False):
    reach,off,size,sweep,drop=sockets[i]
    lead,follow,push,wind,settle,side,roll,bank,brake=actions[i//3]
    punch=i//3 in (4,6,10)
    sign=-1 if combo%2 else 1
    hit=.58 if heavy else .42
    if heavy:lead*=1.12;follow*=1.07
    view=ease(.023,hit-lead*.64,t)*(1-ease(hit+follow*.41,1,t))
    charge=ease(.02,hit-lead,t)*(1-ease(hit-lead,hit,t))
    recovery=ease(hit,hit+follow*.62,t)*(1-ease(hit+follow*.62,1,t))
    u=np.clip((t-hit)/np.where(t<hit,lead,follow),-1.,1.)
    press=np.where((u>0)&impact,brake*motion,0.)
    u-=press*u*(1-u)*(1-u)*1.84
    s=u*(1.5-.5*u*u)
    stop=press*ease(hit,hit+.066,t)*(1-ease(hit+.066,hit+.19,t))
    drive=ease(hit-lead*1.04,hit,t)*(1-ease(hit+.035,hit+follow,t))
    side=side if heavy else 1.
    travel=.57+.43*motion
    amp=(1.16 if heavy else 1)*travel
    x=36+push*drive+7*(1-view)-motion*(wind*charge+settle*recovery)-stop*5
    y=(4 if punch else 10)+travel*(5*s*s-sign*s*(8 if punch else 14)*side)
    z=-3-s*s*5 if punch else -9-travel*(10 if heavy else sign*5)*s
    grip=np.stack((x,33+(y-33)*view,-36+(z+36)*view),axis=-1)
    radius=np.hypot(reach,off)*size
    front=np.sqrt(np.maximum(1.,radius**2-y*y-z*z))
    yaw=np.rad2deg(np.arctan2(-y,front))-s*sign*sweep*side*amp
    pitch=np.rad2deg(np.arctan2(-z,np.hypot(front,y)))-s*(1 if heavy else sign)*drop*amp+stop*6
    yaw=31+(yaw-31)*view
    pitch=-42+(pitch+42)*view
    twist=sign*roll*(.56 if heavy else 1.)+motion*(bank*s+sign*(recovery*9-charge*13))
    rot=axis(np.deg2rad(yaw),np.deg2rad(pitch),np.deg2rad(twist))
    return rot@axis(0.,-np.arctan2(off,reach),0.)*size,grip

def sleeve(R,grip,motion=1.):
    wrist=R@np.array([-.42,6.27,-2.42])+grip
    delta=np.array([12.,24.,-39.])-wrist
    length=np.linalg.norm(delta,axis=-1)
    size=np.linalg.norm(R[...,0],axis=-1)
    yaw=np.arctan2(delta[...,1],delta[...,0])
    pitch=np.arctan2(delta[...,2],np.hypot(delta[...,0],delta[...,1]))
    arm=axis(yaw,pitch,0)
    up=np.einsum('...ji,...j->...i',arm,R[...,2])/size[...,None]
    roll=motion*.44*np.arctan2(up[...,1],np.maximum(.36,up[...,2]))
    scale=np.stack((length/42,size,size),axis=-1)
    return axis(yaw,pitch,roll)*scale[...,None,:],wrist
