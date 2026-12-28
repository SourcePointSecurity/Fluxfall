"""HeirloomMotion.h mirror for Blender and release QA. Local units in cm."""
def ease(a,b,t):
    u=min(max((t-a)/(b-a),0),1)
    return u*u*(3-2*u)
def pose(near,time):
    t=max(0,time)
    u=near+(1-near)*ease(0,.095,t)
    fly=ease(.055,.36,t)
    lift=ease(.205,.54,t)
    settle=ease(.32,.52,t)
    fade=ease(.64,.96,t)
    lock=[-29*ease(.10+i*.095,.72+i*.095,u)-34*ease(0,.115,t)+8*ease(.125,.26,t) for i in range(2)]
    pitch=5.3*ease(.58,1,u)+71*fly-6*settle
    rose=65*ease(.04,.73,u)+162*ease(.01,.42,t)
    spring=1.55*ease(.2,.85,u)+1.75*fly-1.75*settle
    z=34+37*lift+10*ease(.54,.86,t)
    size=ease(.235,.505,t)*(1-ease(.59,.81,t))
    spin=248*ease(.19,.88,t)
    bloom=1+.62*u if time<0 else (1.04+1.28*ease(0,.14,t)+.51*fly)*(1-fade)
    return (*lock,pitch,rose,spring,z,size,spin,bloom,1-.985*fade)
