"""Slot 15. A split seed carried inside clasped thorn branches."""
from Rootwake import *
def seed():
    part('Seed')
    rim('leaf',(-4,0,0),32,10,8,24)
    rim('gold',(1,0,0),31,4,5,24)
    for k in (0,35,-35,70,-70,112,-112):
        roll(k)
        z=48 if k==0 else 44
        column('bone',[(16,4,0,0,1),(26,7,0,0,1.65),(37,5,-3,0,1.92),(z,1,-1,0,1)],8,tag='Pearl')
        pipe('gold',[(6,0,22),(7,0,29),(1,0,37),(0,0,z)],[2,1.5,1,.3],5,'Vein')
    roll(0)
    for s in sides:
        path=[(5,0,-42),(7,s*10,-31),(10,s*29,-16),(9,s*35,5),(6,s*30,23),(6,s*17,36)]
        pipe('ink',path,[3,7,8,7,5,.3],9,'Tangle')
        pipe('gold',[add(v,(d,0,0)) for v,d in zip(path,[2,6,7,6,4,0])],[1,2,2,2,1,.2],6,'Vine')
        for i in range(3):
            p=path[1+i]
            barb('wood',p,add(p,(2,s*9,1)),add(p,(1,s*14,12)),6,8)
        # split shell
        profile=[(-27,2,2),(-18,8,7),(-5,14,11),(7,13,10),(17,8,7),(31,2,1)]
        loft('Kernel','amber',[[(13+cos(a*tau/10)*x,s*(y*(1+sin(a*tau/10))+1.5),z) for a in range(10)] for z,x,y in profile])
        pipe('note',[(15,0,-26),(22,s*6,-14),(26,s*5,-3),(22,s*3,12),(13,s*3,28)],[1,4,4,3,.6],8,'Heat')
        pipe('gold',[(13,s*4,-25),(20,s*17,-8),(18,s*18,4),(14,s*8,22)],[2,3,2,.7],6,'Flute')
    plate('sap',23,8,[(0,25),(-3,0),(0,-21),(3,0)],'Sap',.7)
    lens('leaf',(13,0,-29),10,11,12)
    rim('gold',(18,0,-29),8,3,4,12)
    lens('sun',(20,0,-29),5,5,10)
    return models.pop('Seed')
if __name__=='__main__':
    from RootStudy import render,Image,np
    models['Seed']=seed()
    POR.mkdir(exist_ok=True,parents=True)
    icon=render('Seed',look=(1,-.2,.18),N=914,index=15).resize((512,512),Image.Resampling.LANCZOS)
    y,x=np.ogrid[:512,:512]
    edge=np.clip(np.minimum(np.minimum(x,511-x),np.minimum(y,511-y))/24.,0,1)
    alpha=np.uint8(np.asarray(icon.getchannel('A'))*edge*edge*(3-2*edge))
    icon.putalpha(Image.fromarray(alpha))
    assert not np.any(alpha[[0,-1],:]) and not np.any(alpha[:,[0,-1]])
    assert icon.getchannel('A').getextrema()==(0,255)
    icon.save(POR/'Relic15.png')
    out=Image.new('RGB',(490,280),'#132437')
    for x,n in [(0,280),(280,156),(436,50)]:
        tile=icon.resize((n,n),Image.Resampling.LANCZOS)
        out.paste(tile,(x,(280-n)//2),tile)
    out.save(HERE/'RootRelic.png')
