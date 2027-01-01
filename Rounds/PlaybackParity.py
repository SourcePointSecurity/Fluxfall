"""Compare every film frame in the offline field libraries with the game's own reel.

Run python -B Rounds/PlaybackParity.py to test the source tree, or pass the
directory containing the installed Crew.html, Partners.html and Wardens.html.
The default checks 160 films. Add --classes for all 989 class previews as well.
The clips can differ in resolution and use lossy compression. Compare both
pictures at 192 by 108 and verify the native timing, extent and file digests
independently. Requires the same OpenCV and NumPy as PreviewParity.py.
"""
from pathlib import Path
import argparse
import struct
import cv2
import numpy as np

from ClassFilms import delivery_files
from PartnerFilms import partner_files
from PilotFilms import operator_files
from WardenFilms import warden_files
from PreviewParity import require, frame_score

ROOT = Path(__file__).resolve().parents[1]


def picture(image):
    return cv2.resize(image, (192,108), interpolation=cv2.INTER_AREA)


def compare(movie, source, pilot=False):
    raw = source.read_bytes()
    name = movie.stem
    version,w,h,fps,n = struct.unpack_from('<5I', raw)
    require(version in (0x314c5246,0x324c5246) and 6<=fps<=30 and 3<=n<=140
            and w*9==h*16 and w<=1280 and h>=180, name+' native header')
    sizes = struct.unpack_from(f'<{n}I', raw, 20)
    start = 20+n*4
    require(start+sum(sizes)+4*(version==0x324c5246)==len(raw), name+' native length')
    dims = (960,540) if pilot else (w,h)
    cap = cv2.VideoCapture(str(movie), cv2.CAP_FFMPEG, [cv2.CAP_PROP_N_THREADS,1])
    smallest,largest,change = 1.,0.,0.
    previous = None
    try:
        require(cap.isOpened(), name+' video open')
        params = (cv2.CAP_PROP_FRAME_WIDTH,cv2.CAP_PROP_FRAME_HEIGHT,
                  cv2.CAP_PROP_FPS,cv2.CAP_PROP_FRAME_COUNT)
        require(all(abs(cap.get(k)-v)<.001 for k,v in zip(params,(*dims,fps,n))),name+' video header')
        for index,length in enumerate(sizes):
            where = f'{name} frame {index}'
            packet = np.frombuffer(raw,dtype=np.uint8,count=length,offset=start)
            native = cv2.imdecode(packet,cv2.IMREAD_COLOR)
            ok,decoded = cap.read()
            require(ok and native is not None and native.shape==(h,w,3)
                    and decoded.shape==(*reversed(dims),3),where+' dimensions')
            a,b = picture(native),picture(decoded)
            corr,error = frame_score(a,b)
            require(corr>=.965 and error<=9.,f'{where} correlation {corr:.5f} error {error:.3f}/255')
            smallest,largest = min(smallest,corr),max(largest,error)
            if previous is not None:
                change = max(change,cv2.norm(b,previous,cv2.NORM_L1)/b.size)
            previous=b
            start+=length
        require(not cap.grab(),name+' trailing frames')
        require(change>.1,name+' static clip')
    finally:
        cap.release()
    return n,smallest,largest


def run(guide,classes=False):
    groups = [('Crew',operator_files,60),('Partner',partner_files,28),('Warden',warden_files,72)]
    if classes:
        groups.append(('Classes',delivery_files,989))
    counts=[]
    for label,reader,count in groups:
        movies = [f for f in reader(guide/(label+'Media'), ROOT) if f.suffix=='.mp4']
        require(len(movies)==count and len(set(movies))==count,'wrong number of '+label+' clips')
        rows=[]
        for i,film in enumerate(movies,1):
            rows.append(compare(film,ROOT/'Content'/'Reels'/(film.stem+'.ffr'),label=='Crew'))
            if i%100==0:
                print(label,i,'clips matched',flush=True)
        frames = sum(r[0] for r in rows)
        print(f'PASS {label} {count} films {frames} frames '
              f'min correlation {min(r[1] for r in rows):.5f} peak mean error {max(r[2] for r in rows):.3f}/255',flush=True)
        counts.append((len(rows),frames))
    print('PASS',sum(r[0] for r in counts),'films and',sum(r[1] for r in counts),'frames checked')


if __name__=='__main__':
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('guide',type=Path,nargs='?',default=ROOT/'Previews')
    ap.add_argument('--classes',action='store_true')
    args = ap.parse_args()
    cv2.setNumThreads(1)
    run(args.guide.resolve(),args.classes)
