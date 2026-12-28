"""Read real factory/coat swatches. Test the fixed color masks & draw a linear base-color study."""
from ReceiverStudy import *
import re
# Check every declared swatch, including the district and Passage rewards.
header=(HERE.parent/'Source/Flux/Finish.h').read_text('utf-8-sig')
table=header.split('FSwatch Coats[]={',1)[1].split('};',1)[0]
coats=re.findall(r'\{TEXT\("([^"]+)"\),0x(\w+),0x(\w+),\d+\}',table)
assert len(coats)==table.count('TEXT(')>=20 and coats[0][0]=='Factory', len(coats)
print('Checking',len(coats),'finish masks')
def fixed(c):
    r,g,b=c
    return sum(c)<=106 or (r>225 and g<65) or (b>220 and g>180 and r<140)
def dye(c,style):
    if style==0 or fixed(c):return c
    v=min(1.38,max(.5,sum(c)/240))
    def linear(x):return x/12.92 if x<=.04045 else ((x+.055)/1.055)**2.4
    def srgb(x):return 12.92*x if x<=.0031308 else 1.055*x**(1/2.4)-.055
    return tuple(min(255,round(255*srgb(v*linear(x/255)))) for x in bytes.fromhex(coats[style][1]))
for name in MODELS:
    assert (OUT/(name+'_preview.tri')).is_file(),name
    cols={c for c,*_ in read(name+'_preview')}
    assert {PALETTE[k] for k in ('ice','black','void','red')}<=cols
    for style in range(len(coats)):
        assert all((dye(c,style)==c)==(fixed(c) or not style) for c in cols)
    print(name,'verified all',len(coats),'fixed/paintable masks')
if __name__=='__main__':
    s=Sheet(2,4,720,286)
    for i,name in enumerate(MODELS):
        tri=read(name+'_preview')
        for row,style in enumerate((0,2,4,3)):
            source=((dye(c,style),a,b,d) for c,a,b,d in tri)
            s.view(row*2+i,source,look=(.47,1,-.23),origin=((15.5 if i==0 else 8),0,(0 if i==0 else -1)),scale=(7.78 if i==0 else 10.1))
    s.save('ReceiverFinishes')
