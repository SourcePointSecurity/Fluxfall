"""Painter projection for pose selection and silhouette comparisons.
Use the in-engine trial to review final occlusion, depth and material response.
"""
from SpellhandPose import *
from PIL import Image,ImageDraw,ImageFont
def study(v,w=700,legacy=False,backdrop=True):
    s,k,g,d,m,fov,t=map(int,v[:7])
    h=round(w*9/16)
    y,x=np.meshgrid(np.arange(h),np.arange(w),indexing='ij')
    daylight=(s!=2)
    top,mid,floor=((151,172,190),(212,214,194),(75,109,128))if daylight else((41,44,79),(138,98,128),(26,42,58))
    color=np.where(y[:,:,None]<h*.49,np.array(top)+(np.array(mid)-np.array(top))*np.minimum(1,y[:,:,None]*2/h),np.array(floor)*np.minimum(1.3,1.45-(y[:,:,None]/h-.5)))
    im=Image.fromarray(color.astype('uint8'))
    d1=ImageDraw.Draw(im)
    if backdrop:
        for i in range(16):
            h1=h*(.4-.16*(.5+.5*cos(i*i)))
            d1.rectangle((w*i/16,h1,w*(i+.85)/16,h*.55),fill=('#536781' if daylight else '#373c59'))
        for i in range(-10,10):d1.line((w/2,h*.49,w*(.5+i*.16),h),fill=('#a8b8ba'if daylight else '#384a58'))
    power=(1,.92,.98)[s]
    F=w*.5/math.tan(math.radians(fov*.5))
    triangles=[]
    figs=list(figures(v,legacy,k+1 if k<8 else None))+[('kestrel_preview',weapon(0,t/80,max(0,min(1,(94-fov)/26))))]
    for name,(xyz,basis) in figs:
        q,c=mesh(name)
        p=q@basis+xyz
        normal=np.cross(p[:,1]-p[:,0],p[:,2]-p[:,0])
        normal/=np.maximum(.000001,np.linalg.norm(normal,axis=1)[:,None])
        use=(p[:,:,0].min(1)>1)&((normal*p[:,0]).sum(1)<0)
        a=p[:,:,1]/np.maximum(.0001,p[:,:,0])*F+w/2;b=-p[:,:,2]/np.maximum(.0001,p[:,:,0])*F+h/2
        use&=(a.max(1)>0)&(b.max(1)>0)&(a.min(1)<w)&(b.min(1)<h)
        lamp=((c[:,0]>225)&(c[:,1]<65))|((c[:,2]>220)&(c[:,1]>180)&(c[:,0]<140))
        c=c.copy()
        lum=np.clip(.46+normal@[-.52,-.27,.636],.27,1.24)
        c*=lum[:,None]*power
        c[lamp]=tint(k)if name.startswith(('spellhand','garden','fathom','crown')) else (95,226,255)
        c=np.clip(c,0,255).astype(int)
        points=np.stack([a,b],axis=2).astype(int).reshape(-1,6)
        triangles.extend(zip(p[use,:,0].mean(1).tolist(),points[use].tolist(),c[use].tolist()))
    for z,p,c in sorted(triangles,key=lambda t:-t[0]):d1.polygon(p,tuple(c))
    for i in (-1,1):
        d1.line((w/2+i*5,h/2,w/2+i*13,h/2),fill='white',width=2)
        d1.line((w/2,h/2+i*5,w/2,h/2+i*13),fill='white',width=2)
    return im
def proof():
    layout=[(0,9,0,94,31),(1,8,0,94,32),(2,10,0,94,29),
      (0,1,0,68,32),(1,0,0,68,30),(2,3,0,68,28),
      (0,6,1,78,32),(1,4,1,78,34),(2,5,1,78,28)]
    cells=[study(native()[s,k,0,m,f,t],816)for s,k,m,f,t in layout]
    out=Image.new('RGB',(3*400,3*314))
    for i,im in enumerate(cells):
        out.paste(im.crop((42,72,440,384)),((i%3)*400,(i//3)*314))
    out.save(HERE/'SpellhandStudy.png')
if __name__=='__main__':proof()
