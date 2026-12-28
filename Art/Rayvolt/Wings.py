"""Swept pectoral membranes. Geometry is authored in UV on a thick airfoil."""
from math import sin,cos,pi
from mathutils import Vector as V

class Web:
    # span, leading X, trailing X, height, half thickness
    stations=[
        [(-13,43,-73,-4,20),(3,45,-81,-1,21),(19,42,-83,2,19),
         (37,36,-88,3,15),(55,27,-94,1,13),(69,19,-95,-2,11),(82,12,-89,-3,9)],
        [(-9,15,-87,-1,12),(4,20,-91,-1,11),(17,18,-86,1,10),
         (33,13,-82,2.7,9.33),(43,7,-73,4.7,7.6),(53,2,-67,6,6.21)],
        [(-8,13,-64,1.6,8.1),(3,11,-64,5,7.3),(15,4,-62,7.4,6.3),
         (28,-6,-58,11.7,5.1),(39,-22,-53,15,3.6),(48,-37,-46,18.6,2.1)]
    ]
    def __init__(self,g,index):
        self.g=g;self.index=index
        self.rows=Web.stations[index];self.stop=len(self.rows)-1
    def at(self,t,u,side=1,bias=0):
        j=min(self.stop-1,max(0,int(t*self.stop)))
        a=t*self.stop-j
        y,f,b,z,h=[x+(w-x)*a for x,w in zip(self.rows[j],self.rows[j+1])]
        x=f+(b-f)*u
        # The trailing cloth is thinner and lower than its leading spar.
        w=sin(pi*min(1,max(0,u)))
        height=h*(.132+.98*w**.77)*(.96-.57*u)
        return V((x,y+1.71*w*(2*t-1),z+side*(height+bias)+h*(.21*w-.47*u)))
    def surface(self):
        g=self.g
        args=[0,.074,.21,.4,.64,.84,1.] if not g.low else [0,.16,.32,.49,.713,.87,1.]
        g.loft('ink',[[self.at(i/self.stop,u,s) for s,seq in ((1,args),(-1,args[::-1])) for u in seq]
                        for i in range(self.stop+1)])
        if g.low:
            colors=['ceramic','petrol','midnight','dusk','cerulean','steel']
            g.striping(0,colors+['ink']+colors[::-1]+['wire'])
    def plate(self,key,rows,side,offset,thickness=.93):
        # Each rib names an exact piece of the membrane. The inner layer is
        # buried by the adjacent scales so their bend line reads as a seam.
        cross=[0,1.] if self.g.low else [0,.51,1.]
        def point(t,u,v,q,w):return self.at(t,u+(v-u)*q,side,w)
        rings=[]
        for t,u,v in rows:
            rings.append([point(t,u,v,q,offset) for q in cross]+
                         [point(t,u,v,q,offset-thickness) for q in cross[::-1]])
        self.g.loft(key,rings,skin=True)
    def run(self,key,route,side,h,width,n=6):
        self.g.curve(key,[self.at(t,u,side,h) for t,u in route],width,n)
    def sculpt(self):
        g=self.g;id=self.index
        self.surface()
        broad=[(.003,.031,.371),(.194,.039,.37),(.409,.042,.337),
               (.61,.038,.29),(.83,.046,.267),(.989,.058,.234)]
        rear=[(.012,.73,.944),(.216,.783,.951),(.416,.774,.94),
              (.63,.714,.91),(.833,.684,.894),(.997,.72,.877)]
        stream=[(.016,.388),(.23,.441),(.382,.416),(.455,.518),(.49,.475),
                (.59,.511),(.73,.355),(.939,.312)]
        if g.low:
            for side in (1,-1):
                route=[self.at(t,u,side,-.23 if k in (0,7) else .51) for k,(t,u) in enumerate(stream)]
                g.curve('lamp',route,1.66,7)
            g.curve('copper',[self.at(i/self.stop,.01,1) for i in range(self.stop+1)],2.36,7)
            for j in range(4 if id<2 else 2):
                t=(.08 if id<2 else .01)+j*.235
                g.tip('petrol',self.at(t,.69,1,-1.1),self.at(t+.09,.91,1),self.at(t+.127,1.24-.029*j,1),8.-id*1.7,2.89-id*.46)
            return
        if id==2:
            # No stacked slivers on the pointed tips.
            broad=broad[:-1];rear=rear[:-1];stream=stream[:-1]
        for s in (1,-1):
            self.plate(('petrol','cerulean','pool')[id],broad,s,1.49,2.19)
            self.plate('cerulean' if s>0 else 'midnight',rear,s,1.23,1.94)
            for j in range((4 if id<2 else 3) if not g.low else 0):
                a=j*.241+.024
                v=.211-.022*j
                self.plate(('midnight','petrol','dusk','midnight')[j],
                     [(a,.42,.721),(a+v*.57,.36,.741),(a+v,.31,.68)],s,1.13,1.79)
            self.run('lamp',stream,s,2.11,(1.71 if id==0 else 1.27),7)
            if not g.low:self.run('wire',[(t,u+.062) for t,u in stream],s,1.61,.57 if id<2 else .44)
            self.plate('porcelain' if s>0 else 'ceramic',
                [(.23,.068,.159),(.37,.061,.252),(.61,.101,.245),(.838,.13,.173)],s,2.48,1.77)
            if not g.low:
                # Chasing metallic threads and the inlaid chevron at each rib.
                self.run('cyan',[(t,u-.042) for t,u,v in rear],s,1.12,.69)
                for j in range(3):
                    a=.071+.239*j
                    self.run('wire',[(a+.112,.509),(a+.089,.58),(a+.111,.648)],s,1.47,.56,5)
                    p=self.at(a,.625,s,1.07)
                    g.tube('ice',p-V((0,0,.67)),p+V((0,0,.78)),1.14,1.31,6)
        # Leading and trailing binders run across both surfaces.
        pts=[self.at(i/self.stop,0,1,.08) for i in range(self.stop+1)]
        g.curve('ink',pts,[5.36*(1.-.22*id)*(1.-.41*j/self.stop) for j in range(len(pts))],g.sides(11,7))
        g.curve('copper',[p+V((3.71-.89*id,0,.17)) for p in pts],
            [2.2-.38*id-.88*j/self.stop for j in range(len(pts))],8)
        if not g.low:g.curve('wire',[p+V((5.-1.12*id,0,.38)) for p in pts],.98-.14*id,6)
        self.run('steel',[(i/self.stop,1.) for i in range(self.stop+1)],1,.1,1.36 if id<2 else .81)
        # Blade-like trailing breaks keep the silhouette legible at distance.
        for j in range(4 if id<2 else 2):
            a=(.08 if id<2 else .01)+j*.235
            A=self.at(a,.669,1)
            B=self.at(a+.091,.91,1)
            C=self.at(a+.127,1.24-.029*j,1)
            w=9.12-id*1.87-j*.42
            g.tip('petrol' if j%2 else 'cerulean',A,B,C,w,3.11-id*.48)
            if not g.low:g.curve('cyan' if j%2 else 'steel',[A+V((0,0,1.)),
                    B+V((0,0,2.41)),C],(1.27,1.01,.28),5)

def arm(g):
    w=Web(g,0);w.sculpt()
    # Bearing and a layered web reach forward to the moving coil.
    g.oval('graphite',(-5.,4.,-1.2),(34.,27.,23.),16,8)
    g.petal('petrol',[((-3.,18.,1.),24.,17.),((4.,41.,2.),26.,16.),
                      ((28.,61.,4.),19.,14.),((41.,67.,6.),14.,14.)],(1,0,0))
    g.tube('ink',(7.,67.,6.),(34.,67.,6.),21.,26.,20)
    g.tube('copper',(14.,67.,6.),(21.,67.,6.),25.11,25.17,18)
    # Terminal at (-15,31,32) is shared by the native filament solver.
    g.oval('deep',(-15.,31.,15.41),(16.,14.14,10.83),15,8)
    g.tube('copper',(-15.,31.,17.),(-15.,31.,25.),10.71,8.3,16)
    g.tube('ink',(-15.,31.,22.),(-15.,31.,31.54),9.84,6.26,15)
    g.oval('ice',(-15.,31.,32.),(5.09,5.31,5.83),13,6)
    for s in (-1,1):
        p=(-15.,31.+s*7.48,23.83)
        g.curve('wire',[p,(-15.,31.+s*6.94,30.34),(-15.,31.+s*2.08,35.64)],(2.08,1.77,.91),7)
    for j in range(3):
        g.tip('porcelain' if j==1 else 'ceramic',(28.-j*9.,6.,18.+j*1.12),(-4.-j*11.,23.+j*.83,21.-j),
              (-51.-j*8.47,47.-j*3.3,12.-j*.61),7.94-j*.83,3.59-j*.38,(.77,1,0))

def sail(g):
    w=Web(g,1);w.sculpt()
    g.oval('midnight',(-17.,4.,.73),(24.,17.76,14.13),14,8)
    g.tip('porcelain',(21.,14.,5.7),(-4.,26.,13.),(-45.,43.,16.),8.69,3.61,(.79,1,0))
    g.tip('pool',(23.,15.,2.7),(-1.,27.,10.),(-58.,49.,15.),7.69,4.11,(.79,1,0))
    g.curve('wire',[(17.,14.,7.3),(-5.,27.,16.21),(-43.,42.,16.)],(1.58,1.43,.33),7)
    g.oval('steel',(-13.,40.,7.2),(7.47,7.06,5.31),13,7)
    g.oval('wire',(-13.,40.,10.1),(5.23,5.17,4.01),12,6)
    g.oval('ink',(-13.,40.,12.16),(4.63,4.41,3.23),12,6)
    g.oval('ice',(-13.,40.,13.83),(2.06,2.29,2.),10,5)

def foil(g):
    w=Web(g,2);w.sculpt()
    g.oval('midnight',(-8.,.2,2.71),(14.6,13.,10.3),15,7)
    g.tip('dusk',(8.,-4.,1.),(-4.,20.,9.6),(-36.,48.22,22.61),11.19,5.9,(1,0,0))
    g.tip('porcelain',(5.47,-3.41,2.89),(-1.41,19.07,13.92),(-32.,48.09,24.61),6.62,3.54,(1,0,0))
    g.curve('lamp',[(12.,-3.,3.),(1.84,19.,15.72),(-16.,38.,22.47),(-34.,49.23,24.41)],
                   (1.8,1.64,1.23,.53),7)
    g.petal('ceramic',[((-.11,-.14,0.),4.76,3.76),((-29.,29.,10.),6.38,3.34),
           ((-51.,42.3,14.7),2.17,1.54),((-63.,44.12,16.22),.61,.83)],(1,0,0))
    if not g.low:
        g.curve('wire',[(-35.,29.3,12.41),(-51.,42.3,15.7),(-63.,44.12,16.22)],(1.24,.79,.31),6)
