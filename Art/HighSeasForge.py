"""Original High Seas vector dies. Render the small atlas and machine the Blender blanks."""
import json,math,sys
from pathlib import Path
from HighSeas import BOOK,ROOT
from CallingMarks import palette,points,circle,star,spin,make_tile,WHITE
from CallingPins import plates
from CallingGlyphs import TINT
from CallingAtelier import PLATES,engrave,branch_art

# Plate faces use the eight Fluxfall vitreous-enamel finishes. Uppercase
# commands mirror an individual die about its vertical axis. Paths use 128 units.
DIES={
'compass':
 'b@64 64 43|d@64 64 32|G5 64 33 56 33 72|B16 20 51 39 39 52|B16 108 51 89 39 76|i64 6 78 64 50 64|g50 64 64 123 78 64|w@64 64 10',
'helmet':
 'b64 11 Q20 10 21 53 L29 86 16 101 39 116 89 116 112 101 99 86 107 53 Q107 10 64 11|G8 42 27 38 27 78 8 75|g@64 56 37|d@64 56 29|E41 49 58 31 58 49|E39 60 58 60 58 82 42 72|i44 98 84 98 74 109 54 109',
'kite':
 'b64 7 118 39 66 101 10 39|e64 7 64 48 10 39|g64 48 118 39 66 101|i64 12 70 43 112 40 70 53 65 94 58 53 17 40 58 44|g46 98 64 106 83 98 77 119 64 112 50 119',
'net':
 'B8 23 22 12 66 66 57 80|b12 39 25 95 64 118 103 95 116 39 64 52|G18 42 25 40 87 95 80 101|G39 51 49 51 98 83 90 89|I17 66 25 61 69 102 58 108|g@64 24 13|w@64 24 5',
'reef':
 'b53 112 48 77 21 69 8 39 24 36 34 56 48 60 44 16 61 19 66 55 78 44 79 22 95 18 94 49 67 72 69 85 99 74 106 55 121 63 109 91 78 103 78 115|i30 104 98 104 89 118 39 118|g@16 36 9|e@53 16 10|g@87 21 9|e@112 60 8',
'ferry':
 'b8 68 64 50 120 68 102 101 64 115 26 101|e16 71 60 62 59 102 31 92|i26 56 26 28 102 28 102 56 64 43|g53 10 75 10 75 28 53 28|D33 35 53 35 33 47|g60 59 68 59 68 109 60 109|G20 83 47 91 46 98 24 90',
'lantern':
 'g@64 23 16|d@64 23 8|b37 28 91 28 107 44 93 94 104 109 88 117 40 117 24 109 35 94 21 44|i30 43 98 43 87 94 41 94|g64 43 82 75 65 93 47 77|w64 63 73 79 64 88 55 78|G9 37 20 48 12 73 7 60|e34 104 94 104 88 111 40 111',
'cutlass':
 'b14 91 Q66 66 112 9 Q115 61 51 104|i114 11 Q110 68 53 102 L47 90 Q96 59 114 11|g28 62 Q73 80 68 119 L50 115 46 98 24 80|g13 101 29 84 48 101 29 118|e@18 112 10|w*33 30 20 7 4',
'gull':
 'b7 20 Q38 18 62 51 L74 31 91 28 111 34 90 44 79 66 Q102 66 118 48 Q115 91 80 98 L63 117 53 99 22 102 38 81 Q14 58 7 20|i10 24 Q38 40 47 65 L40 71 20 56|e48 74 73 39 94 33 82 53 67 77|g88 29 119 34 88 40|d@79 34 4|i52 88 104 78 76 92',
'sluice':
 'B12 26 34 14 34 105 14 110|g8 21 64 10 120 21 107 34 21 34|b38 36 90 36 90 81 38 81|G42 38 51 38 51 81 42 81|i56 43 72 43 72 88 84 88 64 117 44 88 56 88|E6 93 35 78 42 91 16 108',
'keel':
 'b64 9 111 47 91 94 64 119 37 94 17 47|e64 14 64 112 43 81 30 48|i64 17 102 49 76 73|g64 31 73 66 64 114 55 66|G4 57 23 73 31 93 15 85|I11 105 38 103 53 117 23 116',
'vent':
 'b11 110 44 72 84 72 117 110 95 118 33 118|e34 96 46 73 82 73 93 95 65 105|g@64 90 14|b56 86 42 31 64 6 86 31 72 86|i64 9 71 30 64 77 57 30|B4 26 27 35 43 70 17 55|G16 4 35 8 35 24 22 20',
'pearl':
 'b54 112 17 69 8 37 25 23 45 23 63 8 83 23 103 23 120 37 110 69 77 112|E29 30 47 33 54 68 27 48|G12 55 34 60 57 101 28 80|g36 110 65 94 94 110 81 119 46 119|i@64 68 26|w@56 60 9',
'bell':
 'g@64 17 12|b20 93 Q36 78 35 45 Q34 23 64 23 Q96 23 94 45 Q93 76 108 93|i43 76 46 46 Q49 32 63 32 L55 76|g@64 103 16|g16 81 112 81 106 98 22 98|E18 27 27 35 21 51 22 67 9 59 8 40',
'cannon':
 'b29 63 28 42 94 14 111 45 47 81|i39 45 91 22 96 32 42 56|g85 13 104 8 121 43 105 51|b55 87 99 71 117 104 68 102|g@39 85 30|d@39 85 20|e*39 85 20 10 6|w@39 85 7',
'scope':
 'b12 74 98 10 119 53 28 96|g79 19 98 7 122 52 101 62|e36 56 73 26 79 37 43 67|i13 68 32 60 47 88 28 98|g62 77 82 69 101 111 88 117 71 85 51 118 37 115|w*31 26 20 7 4',
'eel':
 'b13 37 C27 1 109 2 111 36 C113 64 73 71 46 76 Q24 83 49 94 Q87 106 113 77 Q98 127 38 116 Q3 105 13 78 Q19 62 71 49 Q98 40 76 32 Q55 28 44 49 L24 51|i20 30 43 21 37 40 18 43|d@31 32 5|g75 30 47 69 65 67 52 103 92 54 72 56',
'squid':
 'b64 5 Q29 29 36 74 L64 90 92 74 Q100 29 64 5|B34 40 12 58 10 77 42 65|g@64 56 17|d@64 56 9|w@61 53 4|B36 70 49 81 31 101 13 100 15 84 24 91|E52 80 61 84 51 112 28 117 32 107 43 104|i64 78 72 93 64 121 56 93',
'lens':
 'g@64 64 51|d@64 64 43|b@64 64 36|i9 69 64 17 119 69 64 104|b@64 64 28|e@64 64 17|d@64 64 10|w@56 54 6|G9 24 24 9 32 24',
'floe':
 'b8 73 31 32 47 44 65 7 106 63 121 77 85 114 46 119|i65 10 71 76 39 69|e26 45 35 79 10 72|g16 77 69 86 114 76 86 94 48 94|s24 90 59 101 48 116|e74 100 99 92 80 113',
'hook':
 'b48 14 75 14 76 79 Q77 107 99 82 L85 76 114 51 Q127 116 75 118 Q47 116 47 84|g@61 25 19|d@61 25 9|i55 42 65 43 64 81 55 92|g32 49 88 49 84 62 29 62|e13 63 47 83 39 94 14 83',
'cross':
 'b44 8 84 8 84 41 117 41 117 85 84 85 84 118 44 118 44 85 11 85 11 41 44 41|i55 18 73 18 73 54 107 54 107 73 73 73 73 108 55 108 55 73 20 73 20 54 55 54|g9 64 40 63 52 42 64 83 77 50 86 65 119 65 119 72 82 72 78 64 65 100 51 58 45 71 9 72',
'crescent':
 'b99 11 C38 19 41 96 111 88 C86 132 17 119 11 64 Q8 8 64 7|e36 22 Q17 64 56 100 Q16 88 20 56 Q21 32 36 22|g*86 51 34 12 4|w*86 51 18 7 4|i*37 74 13 5 4',
'cloud':
 'b23 82 Q-5 60 27 40 Q38 10 64 17 Q88 14 96 38 Q125 40 119 67 L108 82|e18 55 Q42 38 52 62 L39 70 15 69|i38 36 Q61 9 85 35 L64 32 54 45|g63 40 96 40 74 64 97 64 46 122 55 84 31 84|I20 90 31 90 22 111 11 110'
}

def drafts():
    assert len(DIES)==len(BOOK)==24
    # Process-local, no previous data file or atlas changes.
    PLATES.update({c.name:DIES[c.motif] for c in BOOK})
    for c in BOOK:
        yield c.id,c.name,'calling%02d'%c.id,engrave(c.name,points,spin,circle,star),palette(c.hue)
    for c in BOOK:
        for j,r in enumerate(c.routes):
            idx=3*c.id+j
            form=dict(form=r.form,tone=r.tone,**{'class':c.name})
            drawing=branch_art(idx,form,points,spin,circle,star)
            yield idx,r.art,'glyph_%02d'%idx,drawing,palette(TINT[r.tone])

def forge(verify=False):
    from PIL import Image
    import cv2
    cv2.setNumThreads(1)
    sheets=[Image.new('RGBA',(192*6,192*4)),Image.new('RGBA',(160*18,160*4))]
    models=[]
    for idx,name,key,layers,colors in drafts():
        isglyph=idx>=288
        w,cols,k=(160,18,idx-288) if isglyph else (192,6,idx-96)
        icon=make_tile(layers,colors).resize((w,w),Image.Resampling.LANCZOS)
        sheets[int(isglyph)].paste(icon,(k%cols*w,k//cols*w))
        if verify:continue
        if isglyph:
            peak=max(math.hypot(x-64,y-64)for _,p,_ in layers for x,y in p)
            scale=min(.27,15.68/peak)
            colors=[(min(r,251),g,b) for r,g,b in colors]
            colors[WHITE]=(255,53,92)
            for sign in (-1,1):
                layers.append((WHITE,circle(64+sign*16.26/scale,64,.72/scale,10),0))
            bits=plates(key,colors,layers=layers,scale=scale)
            for vertices,_ in bits:
                for p,(x,y,z) in enumerate(vertices):
                    vertices[p]=(round((x-.838)*5.38,5),y,z)
        else:
            colors=[tuple(round(v*.85)for v in c) if c[2]>220 and c[1]>180 and c[0]<140 else c for c in colors]
            bits=plates(key,colors,layers=layers)
        assert 48<sum(len(f) for _,f in bits)<4350
        models.append(dict(key=key,title=name,palette=colors,plates=bits,pin=not isglyph))
    for sheet,suffix in zip(sheets,('Marks','Glyphs')):
        path=ROOT/f'Content/Portraits/HighSeas{suffix}.png'
        if verify:
            with Image.open(path) as img:assert img.tobytes()==sheet.tobytes(),path
        else:
            sheet.save(path,optimize=True)
    if not verify:
        path=ROOT/'Saved/HighSeas'
        path.mkdir(parents=True,exist_ok=True)
        (path/'dies.json').write_text(json.dumps(models,separators=(',',':')),encoding='ascii')
    print('High Seas   24 original calling marks and 72 form glyphs','verified' if verify else 'ready for Blender')

if __name__=='__main__':
    forge('--verify' in sys.argv)
