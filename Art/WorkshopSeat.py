"""Measure Fluxfall gun attachment anchors from exported receiver hulls.
python -B Art/WorkshopSeat.py --export       # writes only WorkshopSeats.inl
python -B Art/WorkshopSeat.py                 # read-only check
Positive X follows the bore, +Y gun right and +Z up. Distances are centimetres.
"""
from pathlib import Path
import re,sys
ROOT=Path(__file__).resolve().parents[1]
SOURCE=ROOT/'Source/Flux'
import numpy as np
N=re.findall(r'TEXT\("([^"]+)"\)',(SOURCE/'Finish.h').read_text().split('Models[]={')[1].split('};')[0])
N[:5]='kestrel courier reed ox kite'.split()
def geo(model,part):
 p=ROOT/'Content/Models'/(model+'_'+part+'.tri')
 if not p.is_file():return np.zeros((1,3))
 return np.fromstring(p.read_text(),sep=' ').reshape((-1,12))[:,3:].reshape((-1,3))

tips=[61,24,69,77,43,90,65,36,59,88,76,46,65,94,64,41,79,71,74,68,98,82,52,63,80,88,66,67,64,58,29,72,59,65,53,30,68,55,38,57,64,63,75,73,66,76,34,68,64,61,79,74,32,53.8,35.6,90.6,68.2,53.8,35.6,90.6,68.2,53.8,35.6,90.6,68.2,53.8,90.6]
heights={18:2,21:0,36:1,37:4.8}
def section(xyz,x,axis=0):
 t=xyz.reshape((-1,3,3))
 d=t[:,:,axis]-x
 m=((np.max(d,axis=1)>=0)&(np.min(d,axis=1)<=0))
 a=t[m].reshape((-1,3));b=np.roll(t[m],-1,axis=1).reshape((-1,3))
 m=((a[:,axis]<=x)&(b[:,axis]>x))|((b[:,axis]<=x)&(a[:,axis]>x))
 a,b=a[m],b[m];r=(x-a[:,axis])/(b[:,axis]-a[:,axis])
 return a+(b-a)*r[:,None]

# A harpoon and two bow frames keep their missile tips free. Their collars
# clamp to the launch rail rather than to the moving bolt. Wide spread frames
# use an oval opening which surrounds the individual bores.
RECESS={25:12.81,26:7.56,37:10.84}
LIGHT={1,7,30,35,38,46,52,54,58,62}
GUIDE={10:6.14,14:4.91,19:5.3,21:7.71,23:6.38,24:5.12,32:5.53,34:5.68,36:7.68,38:7.46,40:4.45,41:5.67,49:5.06,52:4.5,56:4.91,60:4.91,64:4.91}
CHIN={19:5.21,21:7.41,24:2.57,25:4.87,26:2.62,32:2.49,36:6.9,37:2.39,40:2.12}
# Place each hand stop beyond the support hand. Short pistols use the front
# of the dust cover. Keep the bow bridge and magazine well clear.
STOPS={1:14.21,7:22.3,11:31.42,15:28.73,21:33.05,22:34.54,25:43.9,
    26:32.25,30:17.32,35:17.77,37:26.35,38:17.09,41:41.56,46:20.66,
    52:19.91,53:41.47,54:21.83,55:42.73,56:41.32,57:41.47,58:21.83,59:42.73,60:41.32,
    61:41.47,62:19.65,63:42.73,64:41.32,65:41.47,66:42.73}
TORCH={1:16.33,7:23.11,14:37.81,15:24.79,21:31.71,25:32.18,26:26.61,30:19.52,35:19.42,
    37:23.27,38:19.57,41:29.17,46:20.98,52:21.31,54:24.99,58:24.99,62:24.99}
# Pitch of each canted floorplate. Cutting at a constant receiver Z instead
# of perpendicular to its normal would pick a sliver off the low corner.
HEEL={0:-13,1:10,5:-13,6:-33,9:-8,11:-24,12:15,22:-12}
INTEGRAL={0,11,12,15,17,18,22,24,26,28,33,37,39}
# Each new arm is measured on its own mesh at the matching service stop.
from ArsenalDesign import SOCKETS as ATELIER_PORTS
for model,port in enumerate(ATELIER_PORTS,67):
    tips.append(tips[port])
    if port in LIGHT:LIGHT.add(model)
    for anchors in (STOPS,TORCH,GUIDE,CHIN):
        if port in anchors:anchors[model]=anchors[port]
    if port==54:
        forward=N[model] in ('timbrel','quench','cowrie','scarab','sundial','khepri','carrick','bower')
        STOPS[model]=16.15 if forward else 19.65
    if port==56:GUIDE.pop(model,None) # single, individually measured muzzle

def axes(degrees):
    a=np.deg2rad(degrees);c=np.cos(a);s=np.sin(a)
    return np.array([[c,0,s],[0,1,0],[-s,0,c]])
def clamp(v,a,b):return max(a,min(b,float(v)))
def hull(v,x,axis=0):
    mask=section(v,x,axis)
    if not len(mask):
        step=abs(v[:,axis]-x)
        mask=v[step<=step.min()+.42]
    return mask
def handstop(i,frame):
    # Thirteen supports already carry a vertical handle. The selected grip is
    # a clamshell over that handle so the operator's hand still closes on it.
    if i not in INTEGRAL:return [0.]*6
    def slice_at(z):
        q=section(frame,z,2)
        q=q[(q[:,0]>18.25)&(q[:,0]<25.45)&(abs(q[:,1])<3.)]
        assert len(q)>5,(i,z)
        return (q.min(axis=0)+q.max(axis=0))*.5,np.ptp(q,axis=0)
    a,wa=slice_at(-3.75)
    b,wb=slice_at(-6.8)
    angle=np.rad2deg(np.arctan((b[0]-a[0])/(a[2]-b[2])))
    assert abs(angle)<17 and max(abs(a[1]),abs(b[1]))<.1,(i,a,b)
    v=frame[(frame[:,0]>18.25)&(frame[:,0]<25.45)&(abs(frame[:,1])<3)]
    z=(v[:,2].min()-1.48)*.5
    x=a[0]+(z-a[2])*(b[0]-a[0])/(b[2]-a[2])
    scale=np.maximum(wa,wb)/4.
    return [x,z,angle,scale[0]*np.cos(np.deg2rad(angle)),scale[1],(-2*z-3.48)/8.]
def socket(i):
    name=N[i]
    full=geo(name,'preview')
    frame=geo(name,'frame')
    mag=geo(name,'mag')
    ports=tips[i]-RECESS.get(i,0)
    center=heights.get(i,2.5)
    if i==37:center=3.78
    near=hull(full,ports-.64)
    width=GUIDE.get(i,np.max(abs(near[:,1])))
    height=CHIN.get(i,np.max(abs(near[:,2]-center)))
    width=clamp(width,1.62,7.74)
    height=clamp(height,1.47,6.84)
    sy=clamp(width/1.86,.88,3.92)
    sz=clamp(height/1.86,.81,(9.47-center)/3.16)
    sx=.60 if i in LIGHT else .74 if i in RECESS else 1.
    if i in (32,40):sy=3.08 if i==32 else 2.66
    if i==19:center=3.7;sz=1.81
    if i==37:sy=1.47
    # The vented sleeve follows the area immediately behind the exit ferrule.
    length=clamp((ports-11.)/31.,.39,1)
    if i in (26,37):length=.48
    back=hull(full,ports-6*length)
    by=clamp(np.percentile(abs(back[:,1]),91)/2.11,.89,3.43)
    bz=clamp(np.percentile(abs(back[:,2]-center),84)/2.13,.83,(9.19-center)/2.97)
    if i in (26,37):by=1.85
    if i==19:bz=1.82
    # Fit the heel of the actual magazine. This remains on the animated
    # magazine even on the compact and rear-loading receivers.
    tilt=HEEL.get(i,0)
    basis=axes(tilt)
    local=mag@basis.T
    low=hull(local,local[:,2].min()+.29,2)
    mx,my,foot=((low.min(axis=0)+low.max(axis=0))*.5)@basis
    mw=clamp(np.ptp(low[:,0])/5.72,.72,1.24)
    md=clamp(np.ptp(low[:,1])/3.81,.78,1.25)
    # Rear plate. Limit extra length on receivers already near the camera.
    tail=section(frame,.93,2)
    if not len(tail):tail=frame
    ax=tail[:,0].min()+(.12 if i==0 else .28)
    rx=clamp((32+ax)/16.7,.23,.94)
    az=.93 if i in LIGHT else .38
    # Forward grip seats on the underside of the receiver at the chosen X.
    gx=STOPS.get(i,min(42.37,max(25.1,.62*ports)))
    edge=hull(frame,gx)
    narrow=edge[abs(edge[:,1])<2.1]
    if len(narrow):edge=narrow
    footpt=edge[np.argmin(edge[:,2])]
    gz=footpt[2]-.26
    gs=.68 if i in LIGHT else .9 if i in (15,24,26,37) else 1.
    # Select a visible left-side rail without picking a flywheel or moving wing.
    lx=TORCH.get(i,min(43.33,max(19.77,.51*ports)))
    edge=hull(frame,lx)
    q=edge[(edge[:,2]>.04)&(edge[:,2]<4.34)&(edge[:,1]<0)]
    if not len(q):q=edge[edge[:,1]<0]
    if not len(q):q=edge
    p=q[np.argmin(q[:,1])]
    ly=p[1]-.19
    lz=clamp(p[2],-.42,3.78)
    ls=.77 if i in LIGHT else 1.
    # Narrow the Pulse sleeve to its core tube and fit the three Prism rails.
    if i==12:by,bz=1.33,1.34
    if i==32:by=2.9
    if i==37:sz=1.69;bz=1.66
    if i==40:by=2.47
    if i==63:by=bz=1.26 # Polestar twin rods stop before the wider exit collar.
    if i>=67 and ATELIER_PORTS[i-67]==56:
        # Center the sleeve on the exposed bore, inside the surrounding cage.
        by,bz=.628,.586
    if i==17:sy,sz=1.98,1.76
    if i==36:sy=4.49
    if i in (13,20):gs=1.17
    return [ports,center,sx,sy,sz,length,by,bz,gx,gz,gs,mx,my,foot,mw,md,ax,az,rx,lx,ly,lz,ls,tilt]+handstop(i,frame)
def emit():
    assert len(N)==len(tips)==168
    data=[socket(i) for i in range(len(N))]
    for i,v in enumerate(data):
        assert len(v)==30 and all(np.isfinite(v))
        assert v[0]>20 and v[1]+3.16*v[4]<9.48 and v[1]+2.97*v[7]<9.20,(i,v)
        assert v[13]<0 and v[16]<0 and v[20]<0,(i,v)
    text='// Generated by Art/WorkshopSeat.py  |  receiver centimeters, heel pitch and integral grip fit\n'
    for i,row in enumerate(data):
        text+=' {'+', '.join('%.3f'%z for z in row)+'}, // %d %s\n'%(i,N[i])
    file=SOURCE/'WorkshopSeats.inl'
    if '--export' in sys.argv:file.write_bytes(text.encode('ascii'))
    assert file.read_text()==text
    print('PASS',len(data),'receivers',len(data)*6,'stations',len(data)*48,'custom fits')
if __name__=='__main__':emit()
