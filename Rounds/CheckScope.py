"""Measure peripheral detail on the 720p practice range after Capture.ps1 -ZenithOnly.

This catches a rendering regression that alignment and magnification tests miss.
The target is stationary, both side strips exclude the HUD and the sight.
Pass --before DIRECTORY to print before and after values for a paired run.
"""
from pathlib import Path
import argparse
from PIL import Image, ImageStat

def measure(f):
    with Image.open(f) as image:
        if image.size!=(1280,720):
            raise ValueError(f'Expected a 720p capture, got {image.size}')
        y=image.convert('L')
        strips=[y.crop((x,281,x+311,455)) for x in (50,924)]
        mid=y.crop((570,320,710,400))
        return [ImageStat.Stat(box).stddev[0] for box in strips+[mid]]

def run(root,old):
    failed=[]
    for name in ('Sunspoke','Longspur','Tapper','Lockwing','Tine','Counterflow'):
        for view in ('Aim','Boost'):
            image='Rig'+name+view+'.png'
            stats=measure(root/image)
            previous=' prior '+str([round(n,2) for n in measure(old/image)]) if old else ''
            print(image, [round(n,2) for n in stats],previous)
            if min(stats[:2])<5 or stats[2]<12:
                failed.append(image)
    if failed:
        raise ValueError('Lost scene detail, inspect '+', '.join(failed))
    print('PASS left, right and central contrast on six sights at both magnifications')

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('frames',type=Path,nargs='?',default=Path('Saved/Screenshots'))
    p.add_argument('--before',type=Path)
    opt=p.parse_args()
    run(opt.frames,opt.before)
