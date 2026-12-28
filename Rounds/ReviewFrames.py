"""Review dim or clipped crops in Fluxfall captures with Python 3.10 and Pillow.
Use --sky to assert four representative display counters meet the exposure floor.
All measurements are sRGB code values (0–255). No post-processing or resaving.
"""
from pathlib import Path
import argparse, csv, statistics
from PIL import Image
def inspect(p):
    with Image.open(p) as im:
        w,h=im.size
        x,y=w/1280,h/720
        region=(377,170,902,496)
        box=tuple(round(c*(x if j%2==0 else y)) for j,c in enumerate(region))
        lum=im.crop(box).convert("L").histogram()
    total=sum(lum)
    def percent(k):
        pos=0
        for i,v in enumerate(lum):
            pos+=v
            if pos>=total*k:return i
        return 255
    mean=sum(v*k for k,v in enumerate(lum))/total
    return p.name,w,h,percent(.50),round(mean,3),round(100*sum(lum[:5])/total,3),round(100*sum(lum[251:])/total,3),percent(.90)
if __name__=='__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('shots',type=Path)
    cli.add_argument('--sky',action='store_true')
    cli.add_argument('--csv',type=Path)
    opt=cli.parse_args()
    subset=[opt.shots/f'Skyvault{i}.png' for i in (105,111,117,123)] if opt.sky else sorted(opt.shots.glob('*.png'))
    assert subset
    rows=[inspect(p) for p in subset]
    rows.sort(key=lambda r:r[5],reverse=True)
    if opt.csv:
        assert opt.csv.suffix=='.csv'
        with opt.csv.open('w',newline='',encoding='utf8') as stream:
            writer=csv.writer(stream)
            writer.writerow(['file','width','height','median','mean','under5_percent','above250_percent','p90'])
            writer.writerows(rows)
    print('Sampled',len(rows),'frames, median of central means',round(statistics.median(r[4] for r in rows),2))
    for r in rows[:14]:print(*r)
    if opt.sky:
        assert all(r[3]>=16 and 18<=r[4]<=154 and r[5]<24 and r[6]<12 and r[7]>=34 for r in rows),'Trade display visibility needs review'
        print('All four trade display crops passed')

