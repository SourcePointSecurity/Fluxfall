"""Author one original, wrap-safe, linear 32-bit TGA. No third-party modules."""
import math,random,struct,sys
from array import array
from pathlib import Path
HERE=Path(__file__).resolve().parent
TARGET=HERE/'T_Workshop.tga'

def clampbyte(v):
    return min(255,max(0,round(v)))

def generate(n=2048):
    assert n>=64 and n<=2048 and n&(n-1)==0
    rng=random.Random(310764)
    # Tile coordinates are toroidal. The four channels are data, never premultiplied.
    z=array('f',[0])*(n*n)
    wear=array('f',[0])*(n*n)
    mask=n-1
    for cx,cy,gain in [(4,7,.34),(8,21,.21),(14,73,.32),(31,161,.25),(97,243,.13),
                       (143,551,.056),(257,879,.028)]:
        cy=min(cy,n//2)
        cx=min(cx,n//2)
        grid=[rng.uniform(-1,1) for i in range(cx*cy)]
        xs=[(i*cx//n,i*cx/n%1) for i in range(n)]
        for y in range(n):
            row=y*cy//n
            t=(y*cy/n)%1
            t=t*t*(3-2*t)
            line=[grid[row*cx+j]*(1-t)+grid[((row+1)%cy)*cx+j]*t for j in range(cx)]
            for x,(j,f) in enumerate(xs):
                f=f*f*(3-2*f)
                z[y*n+x]+=gain*(line[j]*(1-f)+line[(j+1)%cx]*f)
    # Small broken burnish strokes, with tapered ends and sparse diagonal gouges.
    for j in range(575):
        angle=rng.choice((-.16,.13,.02,1.07)) + rng.uniform(-.045,.045)
        a,b=math.cos(angle),math.sin(angle)
        half=max(2,rng.uniform(.004,.057)*n)
        width=max(.92,rng.uniform(.0012,.0031)*n)
        midx,midy=rng.random()*n,rng.random()*n
        amp=rng.uniform(.4,1)
        if j>=255:half*=.67;width*=.26;amp*=.56
        reachx=math.ceil(abs(a)*half+width+1)
        reachy=math.ceil(abs(b)*half+width+1)
        for y in range(int(midy)-reachy,int(midy)+reachy+1):
            for x in range(int(midx)-reachx,int(midx)+reachx+1):
                p,q=x-midx,y-midy
                w=1-((p*a+q*b)/half)**2-((q*a-p*b)/width)**2
                if w>0:
                    idx=(y&mask)*n+(x&mask)
                    wear[idx]=max(wear[idx],w*amp)
    # Fine rolled striations modulate the finish along the brushed axis.
    for i in range(n*n):
        y,x=divmod(i,n)
        grain=.011*math.sin((628*y+11*x)*math.tau/n)
        z[i]+=grain+rng.uniform(-.031,.031)-.71*wear[i]
    # Top-left TGA, BGRA order. Signed partials evaluated modulo the tile size.
    out=bytearray(struct.pack('<BBBHHBHHHHBB',0,0,2,0,0,0,0,0,n,n,32,0x28))
    for y in range(n):
        for x in range(n):
            i=y*n+x
            u=z[y*n+((x-1)&mask)]-z[y*n+((x+1)&mask)]
            v=z[((y-1)&mask)*n+x]-z[((y+1)&mask)*n+x]
            out.extend((clampbyte(128+109*z[i]),clampbyte(127.5+235*v),clampbyte(127.5+302*u),clampbyte(255*wear[i])))
    return out

def verify(data,n=2048):
    assert len(data)==18+n*n*4
    assert struct.unpack_from('<HHBB',data,12)==(n,n,32,40)
    channels=[data[18+j::4] for j in (2,1,0,3)]
    for c in channels[:3]:
        assert abs(sum(c)/len(c)-127.5)<23
        assert max(c)-min(c)>78
    assert .001<sum(channels[3])/(n*n*255)<.26
    for c in channels[:3]:
        # Reject a strong non-tileable boundary.
        for sx,sy in [(1,n),(n,1)]:
            seam=sum(abs(c[j*sy]-c[j*sy+(n-1)*sx]) for j in range(n))
            interior=sum(abs(c[j*sy+i*sx]-c[j*sy+(i+1)*sx]) for j in range(n) for i in range(n-1))/(n-1)
            assert seam<interior*3+2*n
    print('Workshop RGBA',n,'means',[round(sum(c)/len(c),2) for c in channels])

if __name__=='__main__':
    if '--smoke' in sys.argv:
        data=generate(64)
        verify(data,64)
        assert data==generate(64)
    else:
        data=generate()
        verify(data)
        TARGET.write_bytes(data)
        print(TARGET)

