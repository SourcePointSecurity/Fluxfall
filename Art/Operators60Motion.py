"""Blender bake of the three local-matrix performances in OperatorKinetics.h.

The gallery plays each clip once, resampled to whole frames. Gameplay scales
each clip to the pilot's duration and blends into the player's weapon pose.
"""
from math import acos, atan2, cos, hypot, pi, radians as rad, sin
from mathutils import Euler, Quaternion, Vector


def rotation(x=0., y=0., z=0.):
    return Euler(tuple(rad(n) for n in (x, y, z)), 'XYZ').to_quaternion()


def rise(a, b, c, t):
    def ease(x):
        x = max(0., min(x, 1.))
        return x*x*(3.-2.*x)
    return ease((t-a)/(b-a))*ease((c-t)/(c-b))


def pose(p, frame):
    deck, run = frame < 80, 80 <= frame < 104
    t = frame/80 if deck else (frame-80)/24 if run else (frame-104)/40
    style, size, arms, helm = p.motion, p.size, p.arms, p.helm
    a = t*2*pi
    wave, drift = sin(a), cos(a)
    breath = wave if deck else cos(2*a) if run else 0.
    brace, cast, echo = (rise(.025, .22, .41, t), rise(.22, .39, .72, t),
                         rise(.47, .69, .93, t)) if frame >= 104 else (0., 0., 0.)
    kick = cast - .43*brace - .28*echo
    tilt = {1:22, 5:-19, 8:-8}.get(style, 11)*kick
    turn = {0:39, 6:-42, 4:29, 7:21}.get(style, 14)*kick
    hip = 69.5+2.65*breath if run else 77.+.68*breath-8*brace-(10 if style in (1,9) else 1.5)*cast
    airborne = (28 if style == 5 else 14 if style in (2,8) else 0)*cast
    root = Quaternion() if deck else rotation(3.7*drift if run else 2.9*kick,
                13.+1.7*breath if run else 4.+tilt, -9.1*wave if run else turn)
    root_pos = Vector((0.,0.,138.08)) if deck else Vector((0.,0.,hip+9.+airborne))-root@Vector((0.,0.,-52.))
    look = (helm-4.5)*1.06
    glance = sin(a+look)*4.3+sin(2*a)*1.7+look if deck else 6.1*wave if run else -turn*.61
    joints = {0:(-1, root_pos, root), 11:(0, (0,0,-52), root.inverted()),
              1:(0, (.37,0,-.59+.52*breath), rotation(drift*2.5 if deck else kick*4.,
                      .93+2.12*breath if deck else -8.+1.8*breath if run else -tilt*.48+brace*11., glance))}
    for s in (-1,1):
        left = s < 0
        j = 12 if left else 15
        phase = 2*(t if left else (t+.5)%1)-1
        stride = -1-2*phase if phase < 0 else -cos(pi*phase)
        swing = 0 if phase < 0 else sin(pi*phase)
        x = stride*27.5 if run else s*(8.3+arms*.71)
        z = hip-10.5-(25.*swing*swing if run else 0.)
        r = min(73.999, max(4.001,hypot(z,x)))
        knee = acos(max(-1,min(1,(r*r-39*39-35*35)/(2*39*35))))
        thigh = atan2(-x,z)-atan2(35*sin(knee),39+35*cos(knee))
        q1, q2 = rotation(0,thigh*180/pi), rotation(0,knee*180/pi)
        joints[j] = (11, (0.,s*12.4*size,-9.), q1)
        joints[j+1] = (j, (0.,0.,-39.), q2)
        joints[j+2] = (j+1, (0.,0.,-35.), (q1@q2).inverted()@rotation(0, swing*13 if run else 0, (3. if run else 8.3)*s))
        j = 2 if left else 5
        shoulder = -4+wave*s*43 if run else 3-arms*1.3 if left else 7+helm*.52
        out = 9 if run else 13+1.05*arms if left else 10+helm
        bend = -73+wave*s*16 if run else -91-helm*1.35 if left else -54-arms*3.8
        sweep = 3 if run else -9+helm if left else 5+arms
        twist = -26+arms*4.4 if left else 9.
        lead = 1 if left else .44
        ds, do, db, dw, dt = (
            (-44*kick,22*brace,34*cast,46*kick,0),
            (33*kick-85*brace,13*cast,56*cast,0,0),
            (-28*kick,41*cast,-24*kick,0,-58*kick),
            (-lead*59*kick,0,51*lead*cast,22*echo,0),
            (-68*lead*(cast-.51*echo),20*echo,49*lead*cast,0,0),
            (-85*lead*cast,39*echo,34*cast,0,0),
            (-51*kick,43*cast,29*cast,-52*kick,0),
            (-69*lead*kick,0,57*lead*cast,13*(cast if left else echo),0),
            (-14*brace,44*kick,-31*kick,33*kick,0),
            (22*cast-17*brace,0,48*cast,0,79*kick)
        )[style]
        shoulder += ds
        out += do
        bend += db
        sweep += dw
        twist += dt
        if deck:
            reach = rise(.2,.55,.93,t)
            shoulder += (-8 if left else 4)*reach
            out += 3+arms*.47 if left else 15 if style in (2,8) else 1.1
            bend += ((-13,4,-9,9,16,-4,18,8,-16,20)[style]-6*reach if left
                     else (-27,22,-33,-3,-19,-11,-13,22,-42,6)[style]+8*reach)
            sweep += (-4 if style == 2 else 5) if left else 9 if style == 7 else arms*.91
        idle = sin(a+s*.57) if deck else 0
        joints[j] = (0, (0.,s*28.45*size,-13+.72*breath), rotation(s*(out+2.1*idle), shoulder+2.6*idle,s*3))
        joints[j+1] = (j,(0.,0.,-24.),rotation(-s*4,bend-3.2*idle,-s*sweep))
        joints[j+2] = (j+1,(0.,0.,-23.),rotation(twist+idle*7,9-kick*6,-s*(5+idle*4)))
        hover = sin(a+s*1.2)
        flare = {5:40,2:31,6:36}.get(style,18)*cast
        joints[8 if left else 9] = (0,(-23.6*size,s*14.6*size,-13.+1.31*hover),
                           rotation(-s*(3+hover*3+flare),-4+hover*4-brace*12,s*(2+2*breath+flare*.36)))
    wrist = root@joints[2][2]@joints[3][2]@joints[4][2]
    orbit = Vector((3.5+2.2*drift,-2.3+2.1*wave,16.7+1.2*drift+4*cast))
    spin = rotation((1 if style in (0,2,8) else -1)*360*t,-5+9*drift,-8+7*wave)
    joints[10] = (4,Vector((.1,0,-9))+wrist.inverted()@orbit,wrist.inverted()@spin)
    return joints
