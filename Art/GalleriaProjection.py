
"""Simulate face transforms, fan reuse and room-scale projected area after export."""
from GalleriaQA import *
def cpu():
    nfaces=0;weld=0;views=0
    for k in shells:
        for family in range(4):
            for s in layout(k):
                Xx=(1,0,-1,0)[s.face];Yy=(0,1,0,-1)[s.face];W,H=size[s.unit]
                def project(v):
                    x,y,z=v
                    return (s.x+Xx*x*s.d-Yy*y*s.w/W,s.y+Yy*x*s.d+Xx*y*s.w/W,s.z+z*s.h/H)
                prev=None;area=0
                for color,*coords in raw(family,s.unit):
                    a,b,c=map(project,coords)
                    n=cross(sub(c,a),sub(b,a))
                    assert dot(n,n)>1.e-10
                    area+=max(0,dot(n,(Xx,Yy,0)))*.5
                    n=unit(n)
                    u=unit(cross(X if abs(n[2])>.97 else Z,n))
                    v=cross(n,u)
                    assert abs(dot(v,n))+abs(dot(u,n))+abs(dot(u,v))<1.e-8
                    for p in (a,b,c):
                        uv=(dot(p,u)/150,dot(p,v)/150)
                        assert max(map(abs,uv))<42
                    if prev:
                        old,first,second,normal=prev
                        if old==color and first==a and second==c and max(map(abs,sub(n,normal)))<1e-8:weld+=2
                    prev=(color,a,b,n);nfaces+=1
                assert area>s.w*s.h*.69,(k,s)
                distance=3550 if s.near else 6850
                px=960*s.w/(distance*1.0724)
                assert px>11,(k,s)
                views+=1
    print('PASS |',views,'role and mount combinations,',nfaces,'projected triangles,',weld,'vertices reused')
if __name__=='__main__':cpu()

