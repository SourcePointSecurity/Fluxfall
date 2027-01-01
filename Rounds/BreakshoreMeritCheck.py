"""Validate the disposable MeritTrial and water captions in untouched Unreal frames.

python -B Rounds/BreakshoreMeritCheck.py Saved/Verification/Visuals/TwelveA
Use --log for a separate MeritCheck.log or --surf-only for just the eight water captions.
"""
from argparse import ArgumentParser
from pathlib import Path
import re
from PIL import Image
from BreakshoreReadFrame import luminance,percentile


def read_run(path):
    rows=[]
    final=None
    for line in path.read_text(encoding='utf8',errors='replace').splitlines():
        if "MeritTrial FAIL" in line:
            raise ValueError(line)
        if "LogTemp: Display: MeritTrial " not in line:
            continue
        message=line.split("LogTemp: Display: MeritTrial ",1)[1]
        pairs=re.findall(r'\b([a-z]+)=([0-9.]+)',message)
        data={k:float(v) if '.' in v else int(v) for k,v in pairs}
        assert len(data)==len(pairs) and final is None,message
        if message.startswith('receipt '):
            rows.append(data)
        elif message.startswith('complete PASS '):
            final=data
        else:
            raise ValueError(message)
    assert final is not None and len(rows)==6,'missing or duplicate receipts'
    required=dict(modes=3,goals=3,reports=3,payouts=3,caps=2,forfeits=1,retries=1,controls=2,writes=0)
    assert all(final[k]==v for k,v in required.items()),final
    assert final['checks']>50 and 0<final['elapsed']<90,final
    for i,r in enumerate(rows):
        assert r['case']==i and r['mode']==(i if i<3 else 0),r
        assert r['bounty']==[3,3,3,2,0,0][i] and r['extra']==int(i<3),r
        assert 0<=r['balance']<=999999 and r['balance']>=r['bounty']+r['extra'],r
        if i==3 or i==4:
            assert r['balance']==999999,r
        assert r['lines']>=2 and r['training']>=1,r
    return rows

def status(img,cx,cy,width,gold=False):
    # The surf replay presents a frontal row in a fixed lens. Find the
    # caption itself using the two live HUD hues. The sea and camera can
    # move while the test runs, so do not sample a single fixed pixel.
    k=img.width/1280
    p=img.load()
    strokes=[]
    for y in range(round((cy-9)*k),round((cy+9)*k)):
        for x in range(round((cx-36)*k),round((cx+36)*k)):
            r,g,b=p[x,y][:3]
            ink=(r>215 and 138<g<210 and b<150 and r-g>36 and g-b>45) if gold else (
                r<160 and g>210 and b>194 and g-r>65 and b-r>60)
            if ink:strokes.append((x,y))
    assert len(strokes)>width*2*k*k,(cx,cy,'missing word',len(strokes))
    x0,y0=map(min,zip(*strokes))
    x1,y1=map(max,zip(*strokes))
    assert width-4<(x1-x0+1)/k<width+4 and 6.5<(y1-y0+1)/k<12,(x0,y0,x1,y1,k)
    mid_y=round((y1+y0)/2)
    # Dark pixels *inside* the word rectangle, never a distant sky sample.
    # Sample the lower quartile to avoid including antialiased edges.
    core=[luminance(p[x,y]) for x,y in strokes]
    backdrop=[luminance(p[x,y]) for y in range(y0,y1+1) for x in range(x0,x1+1)]
    under=percentile(backdrop,.23)
    # Both ends must have dark material at the letters' own height.
    side=[luminance(p[x+offset,y]) for x,offset in ((x0,-round(1.6*k)),(x1,round(1.6*k)))
          for y in range(mid_y-round(2*k),mid_y+round(2*k)+1)]
    edge=percentile(side,.55)
    return ((percentile(core,.66)+.05)/(under+.05),under,edge,len(strokes))
def surf(folder):
    labels=(('Conduct',('Soaked',)),('Rime',('Soaked','Soaked')),('Steam',('Soaked','Soaked')))
    values=[]
    for number,(reaction,ordinary) in enumerate(labels,1):
        with Image.open(folder/f'Surf{number}Flow.png') as img:
            assert img.width*9==img.height*16 and img.height>=720,img.size
            row=[(reaction,528,85,[53,27,37][number-1],number==3)]
            row+=[(tag,640+index*113,105-index*20,43,False) for index,tag in enumerate(ordinary)]
            for tag,cx,cy,width,gold in row:
                ratio,under,edge,ink=status(img,cx,cy,width,gold)
                print(f'Surf{number}Flow {tag} contrast={ratio:.2f} backdrop={under:.4f} edge={edge:.4f} strokes={ink}')
                values.append((ratio,under,edge))
    return values

def inspect(img,rect,kind='ink'):
    k=img.width/1280
    left,top,right,bottom=(round(v*k) for v in rect)
    pixel=img.load()
    n=0
    for y in range(top,bottom):
        for x in range(left,right):
            r,g,b=pixel[x,y][:3]
            if kind=='gold':
                good=r>190 and r-b>38 and g-b>25
            elif kind=='teal':
                good=g>178 and b>155 and g-r>50
            else:
                good=g>140 and max(r,b)>156
            n+=int(good)
    return n/(k*k)


def proof(folder,rows):
    shots=0
    def load(name):
        nonlocal shots
        shots+=1
        img=Image.open(folder/f'Merit{name}.png')
        assert img.width*9==img.height*16 and img.height>=720,(name,img.size)
        return img
    for i in range(3):
        with load(f'{i}Goals') as img:
            # Two distinct map rows for station controls and timed rewards.
            cyan=inspect(img,(92,13,1188,29),'teal')
            gold=inspect(img,(92,29,1188,47),'gold')
            assert cyan>390 and gold>390,('missing chart line',i,cyan,gold)
        with load(f'{i}Prompt') as img:
            cue=inspect(img,(936,567,1254,601),'teal')
            assert cue>85,('challenge indicator',i,cue)
    def tab(img,index):
        for j in range(3):
            x=421+252*j
            focus=inspect(img,(x+3,167,x+236,171),'teal')
            assert (focus>400)==(index==j),('tab color',index,j,focus)
    for i,r in enumerate(rows):
        with load(f'{i}Report') as img:
            tab(img,0)
            title=inspect(img,(94,54,620,136))
            assert title>250,('mode and title',i,title)
            for j in range(min(6,r['lines'])):
                y=216+49*j
                name=inspect(img,(435,y+7,576,y+41))
                amount=inspect(img,(578,y+7,1160,y+41))
                assert name>20 and amount>40,('reported row missing',i,j,name,amount)
            assert inspect(img,(412,591,930,642))>120,('advance timer',i)
    for i in (0,2):
        with load(f'{i}Training') as img:
            tab(img,2)
            assert inspect(img,(431,609,675,639),'gold')>70,('favorite control',i)
            assert inspect(img,(704,606,950,646),'gold')>60,('review paused',i)
    with load('6Retry') as img:
        assert inspect(img,(386,293,894,351))>170,('retry headline',)
        assert inspect(img,(386,350,894,385))>120,('KO rule',)
    return shots


def main():
    p=ArgumentParser(description=__doc__)
    p.add_argument('flight',type=Path,help='directory containing SurfCheck and MeritCheck')
    p.add_argument('--log',type=Path)
    p.add_argument('--surf-only',action='store_true')
    args=p.parse_args()
    if not __debug__:
        raise RuntimeError("Do not disable Python assertions")
    screenshots=Path('Saved/Screenshots')
    values=surf(args.flight/'SurfCheck'/screenshots)
    assert len(values)==8 and min(v[0] for v in values)>=4.5,('insufficient contrast',values)
    assert max(max(v[1:]) for v in values)<.125,('bright background at glyphs',values)
    print(f'Water caption PASS frames=3 labels=8 minContrast={min(v[0] for v in values):.2f}')
    if not args.surf_only:
        rows=read_run(args.log or args.flight.parent.parent/'MeritCheck.log')
        count=proof(args.flight/'MeritCheck'/screenshots,rows)
        print(f'Merit receipts PASS shots={count} receipts={len(rows)} controls=2 caps=2')

if __name__=='__main__':
    main()
