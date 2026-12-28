"""Offline weapon movement, grip, preview, socket, material and section checks."""
from GlassFit import *
import numpy as np
import re
def to_array(tris):
    return np.asarray(list(verts(tris)))
def rotate(p,r,s=1):
    return p@np.array([spin(mul(v,s),r) for v in (X,Y,Z)])
def lamp(rgb):
    r,g,b=rgb
    return (r>225 and g<65) or (r<140 and g>180 and b>220)
def coated(rgb,swatch):
    style,body,foil=swatch
    if lamp(rgb) or sum(rgb)<=106 or style=='Factory':return (bytes(rgb),bytes(rgb))
    level=max(.5,min(1.38,sum(rgb)/240))
    def shade(c):
        x=c/255
        v=level*(x/12.92 if x<=.04045 else ((x+.055)/1.055)**2.4)
        return max(0,min(255,round(255*(v*12.92 if v<=.0031308 else 1.055*v**(1/2.4)-.055))))
    return tuple(bytes(shade(c) for c in bytes.fromhex(b)) for b in (body,foil))
def finish():
    # Check every declared swatch, including the district and Passage rewards.
    header=(HERE.parent/'Source/Flux/Finish.h').read_text('utf-8-sig')
    table=header.split('FSwatch Coats[]={',1)[1].split('};',1)[0]
    coats=re.findall(r'\{TEXT\("([^"]+)"\),0x(\w+),0x(\w+),\d+\}',table)
    assert len(coats)==table.count('TEXT(')>=20 and coats[0][0]=='Factory', len(coats)
    print('Checking',len(coats),'finish masks')
    for i,n in enumerate(RIGS):
        totals=[0,0]
        for k,*_ in locations(i):
            v=read(k);colors={c for c,*_ in v}
            totals[0]+=len(v);totals[1]+=len(colors)
            lit={c for c in colors if lamp(c)}
            assert len(lit)<=1 and len(colors)<=9
            if k in ('hailstone_round','duet_action','hailstone_frame'):
                assert lit=={PALETTE['pulse' if k.endswith('_round') else LAMP[i]]}
            for style in coats:
                for rgb in colors:
                    unchanged=style[0]=='Factory' or lamp(rgb) or sum(rgb)<=106
                    assert unchanged==(coated(rgb,style)==(bytes(rgb),bytes(rgb))), (style,rgb)
            if k.endswith('_round'):
                assert len(v)<=700 and len(colors)<=5
                radius=max(math.hypot(*p) for p in verts(v))
                assert 11.8<radius<=12
                assert {c for c in colors if c[0]==255}==lit
        # After projectile light remap the inventory and live assemblies use identical swatch counts.
        preview=Counter(c for c,*_ in read(n+'_preview'))
        live=Counter(c for c,*_ in assembled(i))
        assert PALETTE['black'] in preview and PALETTE['void'] in preview
        for style in coats:
            def dyed(c):
                folded=Counter()
                for rgb,count in c.items():folded[coated(rgb,style)]+=count
                return folded
            assert dyed(preview)==dyed(live)
        print(n,'triangles and sections',totals)
        assert totals[0]==len(read(n+'_preview'))
        assert totals[0]*(2-i)<=24000 and totals[1]*(2-i)<=44
def twins():
    n='duet'
    frame=to_array(read(n+'_frame'))
    mag=to_array(read(n+'_mag'))
    slide=to_array(read(n+'_action'))
    palm=to_array(world(read('hand_right'),RIGHT))
    badge=np.vstack([to_array(world(read(k),PIN[0])) for k in ('lyra','beryl','tern','briar','sol_pin','flint_pin','lux_pin','nyx_pin','vega_pin','moss_pin','rook_pin','iris_pin')])
    trigger=to_array(read('hand_trigger'))
    # A vertical plane during reload, tilted to follow the staggered badges in ADS.
    # Tests intentionally include the largest silhouette across all 12 badges.
    result={}
    for event in ('ads','eject','right','left','ads right','ads left'):
        low=1000
        for f in range(121):
            w=f/120
            ads=w if event=='ads' else float(event.startswith('ads '))
            ys=[]
            for hand in (1,-1):
                kick=w if event.endswith('right' if hand==1 else 'left') else 0
                t=max(0,min(1,(w-(.12 if hand<0 else 0))/.88)) if event=='eject' else 0
                p,r=receiver(0,ads,kick,t,hand);mp,mr,show=magazine(t,0)
                finger=rotate(trigger,(0,-10*kick,0))+add(RIGHT,TRIGGER)
                v=np.vstack([frame,palm,finger,badge,slide+[-kick*3.8,0,0]]+([rotate(mag,mr)+mp] if show else []))
                v[:,1]*=hand
                pts=rotate(v,r)+p
                slope=.35 if event.startswith('ads') else 0
                y=(pts[:,1]+slope*pts[:,2])/math.hypot(1,slope)
                ys.append(min(y) if hand==1 else max(y))
            low=min(low,ys[0]-ys[1])
        result[event]=round(float(low),3)
    print('Duet lateral gaps in cm',result)
    assert min(result.values())>0
def rail():
    for i,n in enumerate(RIGS):
        shell=Solid(read(n+'_frame'))
        x,y,z=TIPS[i]
        assert max(v[0] for v in verts(read(n+'_frame')))==x
        rays=0
        for a in range(120):
            for radius in ([.25,.48,.86,1.08] if not i else [1,3,5,6.36]):
                _,b,c=polar((x,y,z),radius,a*3)
                high=max((t for t,_ in shell.crossings(b,c)),default=-500)
                assert high<(27 if not i else 48),(high,a,b,c)
                rays+=1
        print(n,'radial muzzle checks',rays)
    # Verify the entire loaded sphere can follow the rails with pawls open.
    for k,p,r,s in locations(1,1):
        if not 'pawl' in k:continue
        c=rotate(to_array(read(k)),r)+p
        assert min(np.hypot(c[c[:,0]>=49][:,1],c[c[:,0]>=49][:,2]-1))>6.36
    for j in range(61):
        f=j/60
        for k,p,r,s in locations(1,f):
            if 'pawl' in k:
                pivot=(42,-7 if k.endswith('_l') else 7,1)
                assert math.dist(add(p,spin(pivot,r)),pivot)<1e-6
            if k.endswith('_round'):
                assert s==0 if f>=.48 else 0<s<=.53
def reloadtest():
    err=0;peak=0
    static=Solid(read('hailstone_frame'))
    magazine_points=verts(read('hailstone_mag'))
    master=verts(read('hand_box'))
    for j in range(16,71):
        t=j*.01
        k,p,r=grip(1,t);mp,mr,show=magazine(t)
        assert k=='box'
        err=max(err,math.dist(p,add(mp,spin(LOADS[1][1],mr))))
        if show:
            touch=static.ratio([add(p,spin(v,r)) for v in master])
            peak=max(peak,touch[0])
            if .22<t<.64:
                touch=static.ratio([add(mp,spin(v,mr)) for v in magazine_points])
                peak=max(peak,touch[0])
    print('55 handoff samples, contact offset cm',err,'peak intrusion percent',peak)
    assert err<1e-6 and peak<1.5
if __name__=='__main__':
    finish();twins();rail();reloadtest()

