import sys,struct,zlib,math
sys.dont_write_bytecode=True
from CustodianPose import *
def write_png(path,w,h,pixels):
    def chunk(tag,data):return struct.pack('>I',len(data))+tag+data+struct.pack('>I',zlib.crc32(tag+data))
    raw=b''.join(b'\0'+pixels[i*w*3:(i+1)*w*3] for i in range(h))
    path.write_bytes(b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',w,h,8,2,0,0,0))+chunk(b'IDAT',zlib.compress(raw,5))+chunk(b'IEND',b''))
class Sheet:
    def __init__(self,nx,ny,w,h):
        self.w=w;self.h=h;self.width=nx*w;self.height=ny*h
        self.pixels=bytearray(bytes([49,57,72])*self.width*self.height)
    def view(self,k,source,look=(1,0,0),fov=82,origin=(0,0,0),scale=None):
        w,h=self.w,self.h
        ox=(k%(self.width//w))*w;oy=(k//(self.width//w))*h
        depth=[-1e6]*(w*h)
        cam=unit(look);right=unit(cross(Z,cam));up=cross(cam,right)
        light=unit((.65,-.6,1));rim=unit((-.74,.44,.37));back=unit((.82,.42,-.28))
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

if __name__=='__main__':
    page=Sheet(4,3,360,294)
    for i in range(3):
        for j,(f,yaw)in enumerate(((4,0),(289,.0),(199,-.64),(329,.42))):
            page.view(i*4+j,project(i,f),look=(-1,yaw,.042),origin=(0,0,[272,302,198][i]),scale=[.46,.41,.52][i])
    page.save('CustodianRead')
    if '--distance' in sys.argv:
        page=Sheet(3,3,376,341)
        for i in range(3):
            for j,d in enumerate((1750,2700,4200)):
                eye=(d,0,166)
                look=(-d,0,[274,295,198][i]-166)
                fov=math.degrees(2*math.atan(376/1920*math.tan(math.radians(47))))
                page.view(i*3+j,project(i,291),look=look,origin=eye,fov=fov)
        page.save('CustodianDistance')
