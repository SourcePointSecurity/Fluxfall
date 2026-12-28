"""Small CPU preview of the deployed models. No editor, GPU or render farm needed."""
import sys,struct,zlib
from pathlib import Path
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from HighlinePose import *
@lru_cache(22)
def read(name):
    if name=='rook_pin':return list(deserialize(data(name,HERE.parent/'Support' if HERE.name!='Art' else SRC)))
    return list(deserialize(data(name) if name.endswith(('_mag','_action','_preview')) or name in NAMES or name=='rook' else data(name,OUT)))
def transform(name,p=A,r=A,s=(1,1,1),parent=None):
    def v(q):
        x=add(p,spin(tuple(i*j for i,j in zip(q,s)),r))
        return add(parent[0],spin(x,parent[1])) if parent else x
    for color,a,b,c in read(name):
        yield color,v(a),v(b),v(c)
def assembly(i,ads=0,t=0,spell=None,sprint=0,old=False):
    n=NAMES[i];wp=receiver(i,ads,t,sprint,1 if spell else 0)
    yield from transform(n if old else n+'_frame',*wp)
    yield from transform('rook' if old else 'rook_pin',*wp)
    mp,mr,show=magazine(t)
    if show:yield from transform(n+'_mag',mp,mr,parent=wp)
    yield from transform(n+'_action',*wp)
    if old:return
    yield from transform('hand_right',firing(i),parent=wp)
    yield from transform('hand_trigger',add(firing(i),TRIGGER),parent=wp)
    name,p,r=reload_wrist(i,t)
    if spell:
        w,k=cast_wrist(spell)
        yield from transform('hand_'+spell,w,k)
    else:
        yield from transform('hand_'+name,p,r,parent=wp)
        w=add(wp[0],spin(p,wp[1]))
    # Anchor elbows just outside the eye frustum in camera space.
    for side,wrist,elbow in [('left',w,(6,-25,-42)),('right',add(wp[0],spin(firing(i),wp[1])),(6,28,-42))]:
        sr,ss=sleeve(wrist,elbow)
        yield from transform('sleeve_'+side,wrist,sr,ss)
def write_png(path,w,h,pixels):
    def chunk(tag,data):return struct.pack('>I',len(data))+tag+data+struct.pack('>I',zlib.crc32(tag+data))
    raw=b''.join(b'\0'+pixels[i*w*3:(i+1)*w*3] for i in range(h))
    path.write_bytes(b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',w,h,8,2,0,0,0))+chunk(b'IDAT',zlib.compress(raw,5))+chunk(b'IEND',b''))
class Sheet:
    def __init__(self,nx,ny,w,h):
        self.w=w;self.h=h;self.width=nx*w;self.height=ny*h
        self.pixels=bytearray(bytes([49,57,72])*self.width*self.height)
    def view(self,k,source,look=(1,0,0),fov=82,origin=A,scale=None):
        w,h=self.w,self.h
        ox=(k%(self.width//w))*w;oy=(k//(self.width//w))*h
        depth=[-1e6]*(w*h)
        cam=unit(look);right=unit(cross(Z,cam));up=cross(cam,right)
        light=unit((-.45,-.6,1));rim=unit((.74,.44,.37));back=unit((-.82,.42,-.28))
        lens=w*.5/math.tan(radians(fov*.5))
        def project(v):
            d=sub(v,origin)
            z=dot(d,cam)
            m=scale if scale else lens/max(.1,z)
            return (w*.5+m*dot(d,right),h*.5-m*dot(d,up),-z)
        for color,a,b,c in source:
            normal=unit(cross(sub(b,a),sub(c,a)))
            if dot(normal,cam if scale else sub(a,origin))>=0:continue
            tri=project(a),project(b),project(c)
            if not scale and max(q[2] for q in tri)>-1:continue
            if min(q[0] for q in tri)>w or max(q[0] for q in tri)<0:continue
            vmin=max(2,math.ceil(min(q[1] for q in tri)))
            vmax=min(h-2,math.ceil(max(q[1] for q in tri)))
            if vmin>=vmax:continue
            lit=.54+.55*max(0,dot(normal,light))+.33*max(0,dot(normal,rim))+.23*max(0,dot(normal,back))
            if (color[0]>225 and color[1]<65) or (color[0]<140 and color[2]>220 and color[1]>180):lit=1.28
            rgb=bytes(min(255,int(v*lit)) for v in color)
            for y in range(vmin,vmax):
                ends=[]
                for j in range(3):
                    x0,y0,z0=tri[j];x1,y1,z1=tri[(j+1)%3]
                    if y0<=y<y1 or y1<=y<y0:
                        t=(y-y0)/(y1-y0)
                        ends.append((x0+(x1-x0)*t,z0+(z1-z0)*t))
                if len(ends)!=2:continue
                (x0,z0),(x1,z1)=sorted(ends)
                if x1-x0<.00001:continue
                dz=(z1-z0)/(x1-x0)
                for x in range(max(2,math.ceil(x0)),min(w-2,math.ceil(x1))):
                    z=z0+(x-x0)*dz
                    q=y*w+x
                    if z>depth[q]:
                        depth[q]=z
                        idx=((y+oy)*self.width+x+ox)*3
                        self.pixels[idx:idx+3]=rgb
    def save(self,title):
        write_png(HERE/(title+'.png'),self.width,self.height,self.pixels)
def renders():
    sheet=Sheet(3,3,450,305)
    for i,model in enumerate([0,7,22]):
        sheet.view(i*3,assembly(model,old=True),(1,.235,-.25),49)
        sheet.view(i*3+1,assembly(model),(1,.235,-.25),49)
        sheet.view(i*3+2,assembly(model,ads=1),(1,0,-.23),49)
    sheet.save('HighlineCompare')
    sheet=Sheet(3,3,450,305)
    for i,key in enumerate(['cast','cup','point','ready']):
        sheet.view(i,assembly(22,spell=key),(1,0,-.17),88)
    for j,(m,t) in enumerate([(0,.19),(22,.19),(23,.23),(3,.52),(25,.68)]):
        sheet.view(j+4,assembly(m,t=t),(1,.24,-.38),77)
    sheet.save('HighlineMotion')
    sheet=Sheet(3,3,450,305)
    for i,key in enumerate(['vertical','cradle','pair','load','box','cast','cup','point','ready']):
        sheet.view(i,transform('hand_'+key),(.54,1,-.43),origin=((1,6,2) if key in ('cradle','box') else (6,2,1)),scale=16)
    sheet.save('HighlinePoses')
if __name__=='__main__':renders()


