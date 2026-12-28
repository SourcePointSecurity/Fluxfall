from ReceiverPose import *
import struct,zlib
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

def review(i):
    s=Sheet(2,3,816,459)
    for j in range(2):
        for k,(items,fov) in enumerate([(motion(i,old=j==0),94),(motion(i,ads=1,old=j==0),68),(inspect(i,old=j==0),80)]):
            s.view(j+2*k,posed(items),fov=fov)
    s.save(MODELS[i].title()+'Compare')
    s=Sheet(2,2,816,459)
    for j,f in enumerate([17,41,58,90]):
        states,fov=scene(i,f)
        s.view(j,posed(states),fov=fov)
    s.save(MODELS[i].title()+'Motion')
if __name__=='__main__':
    for idx,n in enumerate(MODELS):
        if (OUT/(n+'_frame.tri')).exists():review(idx)

