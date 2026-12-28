"""Threshold apertures measured from Arena and the district Yard fragments, in cm."""
from Breadcrumb import *
from collections import namedtuple
Gate=namedtuple('Gate','nx ny depth offset radius thickness returns')
def door_set(key):
    g=[]
    for s in (-1,1):
        def x(d,r,t,o=0,b=True):g.append(Gate(s,0,d,o,r,t,b))
        def y(d,r,t,o=0,b=True):g.append(Gate(0,s,d,o,r,t,b))
        if key=='Studio':x(648,208,23.5)
        if key=='Shop':
            x(758,235,30,-459*s,False);y(714,247.5,30)
        if key=='Terminal':
            x(1688,245,24);y(738,210,24)
        if key in ('Atrium','Drift'):
            old=key=='Atrium'
            x(1720,267 if old else 328,24)
            for k in sides:y(1720,227.75 if old else 279.5,24,k*(888.25 if old else 976.5))
        if key=='Line':
            x(1682,278.5,27);y(759,261.5,25)
            # Flank slits often open directly onto hard cover. Mark only the clear axes.
        if key in ('Tide','Wind'):
            end=key=='Wind'
            x(2732 if end else 2750,245 if end else 250,32 if end else 30)
            for k in sides:y(1720 if end else 1750,245 if end else 250,32 if end else 30,k*1700)
        if key in ('Hangar','Depot','Hall','Ticket'):
            rail=key in ('Hall','Ticket')
            main=key in ('Hall','Hangar')
            w,d,bay={'Hangar':(3736,1730,2350),'Depot':(2720,753,1540),'Hall':(3710,1720,2160),'Ticket':(2690,719,1550)}[key]
            r=241 if rail else 245
            x(w+32,r,32)
            for k in sides:y(d+32,r,32,k*bay)
            if not rail and (not main or s>0):y(d+32,r,32)
    return g
kinds='Studio Shop Terminal Atrium Drift Line Tide Wind Hangar Depot Tram Hall Ticket'.split()
def transform(g,p):
    a,b,z=p
    if z<5:b*=g.radius/200
    else:
        a-=g.thickness
        b+=(g.radius-200)*(1 if b>0 else -1)
    return ((g.depth+a)*g.nx+(g.offset if g.ny else 0)-g.ny*b,(g.depth+a)*g.ny+(g.offset if g.nx else 0)+g.nx*b,z)
def cpp():
    out=['// Generated from Art/BreadcrumbLayout.py in EShell order, then the two rail halls.',
         'static constexpr FThreshold Gates[] = {']
    spans=[];start=0
    for k in kinds:
        gs=door_set(k)
        out.append('    // '+k)
        for g in gs:out.append('    {'+', '.join(str(x) if type(x)!=bool else str(x).lower() for x in g)+'},')
        spans.append('    {'+str(start)+', '+str(len(gs))+'}, // '+k)
        start+=len(gs)
    out+=['};','static constexpr FGateRange Bounds[] = {',*spans,'};']
    (HERE.parent/'Source'/'Flux'/'BreadcrumbSites.inl').write_text('\n'.join(out)+'\n',encoding='utf8')
if __name__=='__main__':cpp()
