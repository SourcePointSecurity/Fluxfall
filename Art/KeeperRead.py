"""Optional PNG and geometry validation. Python 3.10+ with Pillow."""
from pathlib import Path
import sys
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
import KeeperInstruments as k
from PIL import Image
k.build()
for i,(gun,style,ident,hue) in k.FAMILIES.items():
    name=gun+'_'+style
    portrait=Image.open(k.OUT.parent/'Portraits'/('Beacon%d.png'%ident))
    assert portrait.size==(640,400)and portrait.mode=='RGBA'
    l,t,r,b=portrait.getbbox()
    assert min(l,t,640-r,400-b)>10
    preview=k.g.data(name+'_preview',k.OUT)
    assert preview==''.join(k.g.serialized(k.baked(k.assembly(i)))).encode('ascii').splitlines()
    assert len(preview)<31000
    def counts(plain):
        sections=tris=0
        for part,p,r in k.assembly(i,plain):
            path=k.OUT if part in k.PARTS else k.SRC.parent/'Content/Models'
            rows=k.g.data(part,path)
            assert k.encode(k.g.library[part]).splitlines()==rows,part
            colors={tuple(map(int,row.split()[:3]))for row in rows}
            if part in k.PARTS:assert k.g.PALETTE[hue]in colors
            sections+=len(colors)
            tris+=len(rows)
        return tris,sections
    a,b=counts(True),counts(False)
    print(style,'base',a,'fitted',b,'extra triangles and swatches',b[0]-a[0],b[1]-a[1],'portrait',portrait.getbbox())
    assert b[0]==len(preview)
print('KeeperRead PASS')
