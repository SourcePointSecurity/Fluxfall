"""The four tide arms. All coordinates are cm. Register with TackleForge.
Each family has three original silhouettes and four material treatments.
"""
from math import sin,cos,radians
from AuroraForge import arc,beam,box,polar,shape,tube,wire
def register(forge):
    cylinder,grip,shaft=forge.cylinder,forge.grip,forge.shaft
    profile,ring,bearing=forge.profile,forge.ring,forge.bearing
    taper,rivet=forge.taper,forge.rivet

    def tooth(x,z,base,tip,angle,width,skew,thickness):
        # Box section bevels run into a slender cutting lip. The two
        # sides meet at a blunted end, avoiding any open geometry.
        def at(t,r,side=0):
            a=radians(angle+t)
            return x+r*cos(a),side,z+r*sin(a)
        ribs=[]
        for t,r,span,h in [(0,base,width,thickness*.84),(0,base+.48,width,thickness),
                            (skew*.38,tip-(tip-base)*.58,width*.87,thickness*.68),
                            (skew,tip,.8,.083)]:
            ribs.append([at(t-span,r,0),at(t-.71*span,r,h),at(t+.71*span,r,h),at(t+span,r,0),
                         at(t+.71*span,r,-h),at(t-.71*span,r,-h)])
        shape('Honed wing','blade',ribs)
        for s in (-1,1):
            beam('Facet','gold',at(0,base+.47,s*thickness*.96),
               at(skew*.37,tip-(tip-base)*.56,s*thickness*.672),.25,.15,7)

    def rosette(x,z,y,r,t):
        tube('shade',(x,0,z),r*1.02,y*2,1,24)
        for s in (-1,1):
            arc('gold',(x,s*y,z),r,r*.82,.34,28,1,0,360,.045)
            arc('light',(x,s*(y+.03),z),r*.78,r*.69,.22,24,1)
            tube('matt',(x,s*(y+.08),z),r*.62,.49,1,12)
            for i in range(3+t):
                a=i*360/(3+t)+24
                tube('gold',polar((x,s*(y+.21),z),r*.9,a,0,1),.19,.23,1,8)
                p=polar((x,s*(y+.22),z),r*.50,a,0,1)
                q=polar((x,s*(y+.32),z),r*.19,a-12,0,1)
                beam('Dial','signal',p,q,.192,.14,8)
            tube('gold',(x,s*(y+.334),z),r*.24,.17,1,12)
            tube('signal',(x,s*(y+.43),z),r*.14,.14,1,8)

    def dawnwheel(t):
        grip(t)
        shaft(9.31,33,t)
        x,z=36+t*1.5,0
        n=[6,4,8][t]
        r=[15.6,16.2,17.5][t]
        tube('iron',(x,0,z),6.3,3.8,1,32)
        rosette(x,z,2.1,5.7,t)
        arc('shade',(x,0,z),r,r-3.3,2.91,56,1,0,360,.26)
        arc('blade',(x,0,z),r+.62,r-.42,2.06,56,1,0,360,.26)
        for s in (-1,1):
            arc('gold',(x,s*1.49,z),r-2.29,r-2.91,.25,48,1)
            arc('band',(x,s*1.47,z),r-.40,r-.87,.37,48,1)
        for j in range(n):
            a=j*360/n
            # Leave the shank gap clean and keep the twin tips either
            # side of the thumb guard.
            if j!=n//2:
                tooth(x,z,r-.68,r+[6.6,9.33,5.4][t],a,112/n,(-11.,18.,-16.)[t],.88)
            p=polar((x,0,z),5.57,a-17,0,1)
            q=polar((x,0,z),r-2.52,a,0,1)
            beam('Swirl','shell',p,q,1.44,1.88,9)
            beam('Ridge','gold',(p[0],0,p[2]),(q[0],0,q[2]),1.56,1.62,8)
            for side in (-1,1):
                d=a+360/n
                arc('signal',(x,side*1.472,z),r-1.22,r-1.78,.21,12,1,a+5,d-7,.034)
                beam('Foil','light',(p[0],side*1.39,p[2]),(q[0],side*1.53,q[2]),.28,.18,7)
            rivet(q[0],1.68,q[2],.58)
        for a in (-1,1):
            beam('Guard','gold',(9.62,0,0),(15.16,0,a*7.73),1.3,.92,8)
            beam('Strut','iron',(15.16,0,a*7.73),(x-11,0,a*8),.91,1.27,8)
            bearing(15.16,.91,a*7.73,.79,seated=True)

    def thurible(t):
        grip(t)
        x=64+3*t
        shaft(9.31,x-15,t)
        for j in range(6):
            cylinder('gold' if j%2 else 'matt',x-16+j*.78,2.4+j*.26,.84,16)
        cylinder('shell',x-11,5.52,1.64,12)
        ring('light',x-10.54,6.03,4.84,.84,24)
        cylinder('gold',x-9.69,6,1.13,16)
        taper('band',(x-10.12,0,0),(x-6,0,0),4.85,2.27,12)
        # Lantern lens formed from a central crystal and interlocking crown.
        taper('signal',(x-7.8,0,0),(x+.41,0,0),1.35,5.87,10)
        taper('signal',(x,0,0),(x+7.86,0,0),5.64,1.45,10)
        ring('gold',x,6.19,4.94,.74,24)
        ring('light',x+.73,5.37,4.62,.33,18)
        ring('shade',x+1.37,5.35,4.42,.66,18)
        count=(6,8,10)[t]
        for j in range(count):
            a=j*360/count
            p=polar((x-10.2,0,0),4.8,a)
            q=polar((x-5.4,0,0),7.64+t,a+15)
            h=polar((x+2,0,0),8.88+t,a+22)
            k=polar((x+9.62,0,0),4.36,a+27)
            beam('Chamber','iron',p,q,.77,.87,8)
            beam('Rib','shell',q,h,1.28,1.01,7)
            beam('Rib nose','gold',h,k,1.01,.74,7)
            for pt,rad in [(q,1.42),(h,1.23)]:
                tube('band',pt,rad,1.35,0,8)
                tube('gold',(pt[0]+.6,pt[1],pt[2]),rad*.89,.55,0,8)
            d=polar((x+7.6+t*1.6,0,0),11.9+t,a+20)
            beam('Reed','blade',h,d,.87,.13,7)
            beam('Lens','signal',q,polar((x,0,0),9.53+t,a+21),.56,.31,8)
        taper('shade',(x+6.9,0,0),(x+10,0,0),2.2,5.71,14)
        cylinder('gold',x+10.61,5.55,1.76)
        ring('signal',x+11.34,4.41,2.13,.74,18)
        length=(17.3,20.5,16.4)[t]
        taper('light',(x+10,0,0),(x+length,0,0),2.14,.16,8)
        for side in (-1,1):
            arc('band',(x-1,0,0),14+t,12.51+t,1.8,17,1,67 if side>0 else 208,152 if side>0 else 293,.18)
            for s in (-1,1):
                arc('signal',(x-1,s*.935,0),13.57+t,13.01+t,.18,19,1,75 if side>0 else 218,143 if side>0 else 285)
            p=polar((x-1,0,0),13.37+t,137 if side>0 else 223,0,1)
            beam('Prow','gold',(x-10.42,0,side*4.6),p,.93,1.12,9)
            rivet(p[0],.96,p[2],.43)

    def rook(t):
        grip(t)
        shaft(9.25,27,t)
        radius=(16.2,17.4,18.7)[t]
        sides=(12,8,16)[t]
        # End-on buckler. The three flared shield patterns use alternating
        # plates, enamel channels and a reinforced punching boss.
        taper('iron',(15,0,0),(22,0,0),2.5,7.4,12)
        cylinder('gold',21.9,8.6,1.32,16)
        cylinder('shade',24.62,radius-1,4.09,sides)
        ring('shell',24.0,radius,radius-5,4.51,sides)
        ring('band',24.9,radius+.8,radius-1,3.26,sides)
        ring('gold',26.53,radius+.22,radius-.7,1.1,sides)
        ring('signal',26.74,radius-1.4,radius-2.3,.57,sides)
        ring('blade',23.8,radius+.71,radius-.65,1.44,sides)
        cylinder('iron',26.74,10.38,1.3,16)
        ring('gold',27.43,10.12,9.45,.66,16)
        cylinder('shell',27.51,8.86,1.62,16)
        taper('blade',(27.4,0,0),(32.6+t,0,0),7.27,3.91,12)
        cylinder('matt',32.63+t,4.33,.71,16)
        ring('signal',32.9+t,3.89,2.45,.46,24)
        taper('gold',(32.7+t,0,0),(35.96+t,0,0),2.01,.62,8)
        n=sides//2
        for j in range(n):
            a=(j+.5)*360/n
            p=polar((18.58,0,0),4.49,a)
            q=polar((22.7,0,0),radius-2.73,a)
            beam('Shield rib','iron',p,q,1.04,1.83,7)
            beam('Harness','shell',polar(p,.65,a),polar(q,.84,a),.59,1.66,8)
            h=polar((26.97,0,0),radius-4.55,a)
            tube('matt',h,1.91,.91,0,8)
            tube('signal',(27.42,h[1],h[2]),1.44,.42,0,8)
            tube('gold',(27.65,h[1],h[2]),.81,.33,0,6)
            d=polar((25,0,0),radius+.16,a)
            e=polar((28.13+1.3*t,0,0),radius+2.28,a)
            beam('Tooth','blade',d,e,1.78,.19,8)
            tube('shell',p,1.23,1.31,0,8)
            tube('signal',(18.01,p[1],p[2]),.55,.39,0,8)
        for sign in (-1,1):
            tooth(22,0,radius-2.0,radius+3.33,sign*90,12,-sign*4,1.87)
            profile('iron',[(9,0),(13,sign*1),(19,sign*10),(16,sign*10)],3.56)
            bearing(16,1.62,sign*6,1.76,seated=True)

    def tidechain(t):
        grip(t)
        shaft(9.31,23,t)
        cylinder('shell',21.4,3.04,3.6,12)
        cylinder('gold',23,3.29,1.31)
        for j in range(7+t):
            x=25.125+j*3.33
            z=-.08*j*j
            center=(x,0,z)
            a=18 if j%2 else -18
            axis=1+(j%2)
            arc('blade' if j%2 else 'gold',center,2.75,1.47,1.94,18,axis,0,360,.166)
            tube('iron',center,1.66,2.03,axis,10)
            tube('signal',center,.81,2.37,axis,10)
            for sign in (-1,1):
                p=polar(center,2.07,sign*64,0,axis)
                tube('shade',p,.52,2.21,axis,7)
                tube('light',p,.32,2.4,axis,7)
        last=6+t
        x=25.125+last*3.33+9.
        z=-.08*last*last-2.2
        r=(7.84,8.3,9.52)[t]
        tube('shade',(x,0,z),r,5.12,1,16)
        rosette(x,z,2.71,r*.86,t)
        arc('iron',(x,0,z),r+.61,r-1.23,4.82,32,1,0,360,.21)
        for side in (-1,1):
            arc('signal',(x,side*2.446,z),r+.16,r-.56,.24,32,1)
        n=5+t
        for j in range(n):
            a=j*360/n-90
            tooth(x,z,r-.2,r+(6,6.81,5.5)[t],a,19,-13 if t==2 else 0,1.37)
            p=polar((x,0,z),r+.29,a-24,0,1)
            tube('shell',p,1.36,5.18,1,8)
            rivet(p[0],2.61,p[2],.75)
        for s in (-1,1):
            wire('signal',[(25.125+j*3.33,s*1.08,-.08*j*j) for j in range(7+t)],.24,6)
            beam('Tail','iron',(9.39,0,0),(17.36,0,s*5.62),.99,.9,8)
            beam('Hook','blade',(17.36,0,s*5.62),(21.6,0,s*3.5),.91,.34,8)
            bearing(17.36,.88,s*5.62,.84,seated=True)

    forge.NAMES.extend(['Dawnwheel','Storm censer','Rook shield','Tide lash'])
    forge.FAMILIES.extend([dawnwheel,thurible,rook,tidechain])
