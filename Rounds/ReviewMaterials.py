"""Compare in-engine material bindings to the paired foreground captures.

Run with python -B Rounds/ReviewMaterials.py Saved --gloves
or python -B Rounds/ReviewMaterials.py Saved --studio after Capture.ps1.
For an isolated 1440p run use Saved/Review1440/Saved.
"""
import re, argparse
from pathlib import Path
from statistics import median
from PIL import Image, ImageChops, ImageStat

def require(ok,msg):
    if not ok:raise ValueError(msg)

class Evidence:
    def __init__(self, folder):
        self.folder = folder
        self.dims = None

    def mips(self, trial, scene, path, size, count):
        log = self.folder / 'Verification' / (trial+'Shots.log')
        lines = log.read_text(encoding='utf-8-sig', errors='replace').splitlines()
        require(any('complete PASS' in s for s in lines), f'Unfinished run {log}')
        records = []
        for line in lines:
            if 'FluxTexture scene='+scene+' ' not in line:continue
            props = dict(re.findall(r'(\w+)=(\w+)', line))
            require(props['name']==path and int(props['width'])==size, line)
            records.append(tuple(int(props[k]) for k in ('part','resident','loaded','total','format')))
        require({q[0] for q in records}==set(range(count)), f'Incomplete {scene} material coverage in {log}')
        for _,pixels,loaded,total,_ in records:
            require(0<=loaded<=total and total>1, f'Illegal mip counts in {log}')
            require(pixels==(max(1,size>>(total-loaded)) if loaded else 0),f'Incorrect mip estimate in {log}')
        values=[q[1] for q in records]
        print(scene, path, 'width', size, 'observed resident range', min(values), max(values),
              'full samples', values.count(size), 'of',len(values), 'pixel format', sorted({q[-1] for q in records}))
        require(max(values)==size,f'Highest detail never observed in {trial}')
        require(median(values)>=size/2,f'Most samples below half detail in {trial}')

    def crop(self, shot, area):
        image = self.folder/'Screenshots'/(shot+'.png')
        with Image.open(image) as im:
            if not self.dims:self.dims=im.size
            require(im.size==self.dims, f'Unexpected change of dimensions at {shot}')
            width,height=im.size
            scale=min(width/1280,height/720)
            px=(width-1280*scale)/2
            py=(height-720*scale)/2
            region=tuple(round(v*scale+(py if i%2 else px)) for i,v in enumerate(area))
            return im.crop(region).convert('RGB')

    def compare(self, label, names, current, legacy, area):
        results=[]
        for name in names:
            a=self.crop(current+name,area)
            b=self.crop(legacy+name,area)
            d=ImageChops.difference(a,b)
            require(d.getbbox() is not None, f'Identical {label} crops on {name}')
            detail=max(ImageStat.Stat(a).stddev)
            require(detail>6,f'Low contrast at {current+name}')
            results.append(sum(ImageStat.Stat(d).mean)/3)
        print(label,len(results),'pairs',self.dims,'average channel difference (0-255), min/median/max',
              [round(x,3) for x in (min(results),median(results),max(results))])
        # This is a change detector. Choose the preferred lighting and pose by eye.
        require(median(results)>.01,f'Material change too small to detect in {label}')

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('saved',type=Path)
    parser.add_argument('--gloves',action='store_true')
    parser.add_argument('--studio',action='store_true')
    parser.add_argument('--guns',action='store_true')
    parser.add_argument('--portraits',action='store_true')
    a=parser.parse_args()
    if not any([a.gloves,a.studio,a.guns,a.portraits]):parser.error('Choose at least one material group')
    review=Evidence(a.saved)
    if a.gloves:
        review.mips('Argent','Glove','T_Argent',2048,3)
        names=[str(i)+w for i in range(3) for w in 'Meter Reload Cast Twin TwinCast Pair Glance'.split()]
        review.compare('gauntlets',names,'Argent','ArgentLens',(185,255,1175,660))
    if a.studio or a.portraits:
        review.mips('Studio','Portrait','T_Lacquer',4096,16)
        names='VEGA MOSS LUX FLINT NYX SOL ROOK IRIS TERN BRIAR LYRA BERYL ECHO FERRIS KORA VALE'.split()
        review.compare('operator and finish',names,'Studio','LegacyStudio',(634,92,1208,501))
    if a.studio or a.guns:
        review.mips('Lacquer','Weapon','T_Lacquer',4096,47)
        review.mips('OldLacquer','Weapon','T_Workshop',512,47)
        ids=[f'{k:02d}' for k in [0,6,19,26,*range(28,39)]]
        review.compare('receiver',ids,'Lacquer','Coarse',(345,82,1212,540))
    print('Material binding and paired image checks passed')

if __name__=='__main__':
    main()
