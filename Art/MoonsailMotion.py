"""Optional CPU motion proof. Requires Pillow and NumPy."""
import sys
sys.dont_write_bytecode=True
from MoonsailStudy import *
from math import sin
def main():
    target=ART.parent/'QA'
    target.mkdir(exist_ok=True)
    reel=[]
    for t in range(0,865,5):
        shot=draw(t,yaw=-8+24*sin(t*.015),w=436,h=348)
        reel.append(shot.quantize(colors=128,dither=Image.Dither.NONE))
    reel[0].save(target/'Moonsail.gif',save_all=True,loop=0,duration=100,append_images=reel[1:])
    print(len(reel),'frames. Timeline step 5/50 seconds.')
if __name__=='__main__':main()
