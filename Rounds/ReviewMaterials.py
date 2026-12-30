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
        self.bindings = False

    def mips(self, trial, scene, path, size, count):
        log = self.folder / 'Verification' / (trial+('Check' if self.bindings else 'Shots')+'.log')
        lines = log.read_text(encoding='utf-8-sig', errors='replace').splitlines()
        require(any('complete PASS' in s for s in lines), f'Unfinished run {log}')
        # Old receivers use the brushed base. Five different dies are mounted
        # on the second set of 67 receivers, even under ClassicLacquer.
        groups = [(0, count, path, size)]
        if scene == 'Weapon':
            groups = [(0, 67, path, size)]
            offsets = (0, 11, 22, 33, 50, 67)
            for i, die in enumerate(('Bell','Ivy','Coal','Nacre','Astral')):
                groups.append((67+offsets[i],67+offsets[i+1],'T_Atelier_'+die,2048))
        expected = {i: (name,width) for start,end,name,width in groups for i in range(start,end)}
        require(set(expected)==set(range(count)), f'Invalid material manifest for {scene}')
        records = {}
        for line in lines:
            if 'FluxTexture scene='+scene+' ' not in line:continue
            props = dict(re.findall(r'(\w+)=(\w+)', line))
            i=int(props['part'])
            require(i in expected and i not in records, f'Duplicate or unknown slot {i} in {log}')
            name,width=expected[i]
            require(props['name']==name and int(props['width'])==width, line)
            pixels,loaded,total,fmt=(int(props[k]) for k in ('resident','loaded','total','format'))
            require(0<=loaded<=total and total>1, f'Illegal mip counts in {log}')
            require(pixels==(max(1,width>>(total-loaded)) if loaded else 0),f'Incorrect mip estimate in {log}')
            records[i]=(pixels,fmt)
        require(records.keys()==expected.keys(), f'Incomplete {scene} material coverage in {log}')
        for start,end,name,width in groups:
            values = [records[i][0] for i in range(start,end)]
            formats = sorted({records[i][1] for i in range(start,end)})
            print(scene, name, 'width', width, 'observed resident range', min(values), max(values),
                  'full samples', values.count(width), 'of',len(values),'pixel format',formats)
            require(max(values)==width,f'Highest detail never observed in {trial} {name}')
            require(median(values)>=width/2,f'Most samples below half detail in {trial} {name}')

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
    parser.add_argument('--bindings',action='store_true',help='Check Verify.ps1 mip logs without paired captures')
    a=parser.parse_args()
    if not any([a.gloves,a.studio,a.guns,a.portraits]):parser.error('Choose at least one material group')
    review=Evidence(a.saved)
    review.bindings=a.bindings
    if a.gloves:
        review.mips('Argent','Glove','T_Argent',2048,3)
        names=[str(i)+w for i in range(3) for w in 'Meter Reload Cast Twin TwinCast Pair Glance'.split()]
        if not a.bindings:review.compare('gauntlets',names,'Argent','ArgentLens',(185,255,1175,660))
    if a.studio or a.portraits:
        review.mips('Studio','Portrait','T_OpWeave',4096,48)
        names='VEGA MOSS LUX FLINT NYX SOL ROOK IRIS TERN BRIAR LYRA BERYL ECHO FERRIS KORA VALE'.split()
        if not a.bindings:review.compare('operator and finish',names,'Studio','LegacyStudio',(634,92,1208,501))
    if a.studio or a.guns:
        review.mips('Lacquer','Weapon','T_Lacquer',4096,134)
        review.mips('OldLacquer','Weapon','T_Workshop',2048,134)
        ids=[f'{k:02d}' for k in [0,6,19,26,*range(28,39)]]
        if not a.bindings:review.compare('receiver',ids,'Lacquer','Coarse',(345,82,1212,540))
    print('Material binding checks passed' if a.bindings else 'Material binding and paired image checks passed')

if __name__=='__main__':
    main()
