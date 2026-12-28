"""Paired with Arena.cpp and the original GalleriaQA.py."""
import re
def readplans():
    allmaps=[]
    for f,n in zip(['Arena.cpp','RelayYard.inl','UndertowYard.inl','LongreachYard.inl','WhitecapYard.inl'],[40,4,8,12,16]):
        body=(flux()/f).read_text(encoding='utf-8-sig')
        m=re.findall(r'\{\s*("[^"]{9}"(?:\s*,\s*"[^"]{9}"){8})\s*\}',body)
        assert len(m)==n,(f,len(m),n)
        allmaps.extend(''.join(re.findall('"([^"]+)"',row)) for row in m)
    return allmaps
def region(d):
    return ([0,1,3,2,0,1,2,3][d%8] if d<36 else [0,1,3,2,0,1,2,3][d-36] if d<44 else
        [2,0,3,1][(d-44)//2] if d<52 else [3,1,0][(d-52)//4] if d<64 else [1,2,1,3][(d-64)//4])
def parcels(m,d,climate,turn,flip):
    bank=passage=False
    for lot,r in enumerate(m):
        x,y=lot%9-4,(lot//9-4)*flip
        major=region(d)
        if d<40:
            if r=='M':
                if d<32:yield 'Atrium',major,0
                if d>=36:yield 'Drift',major,0
                continue
            for j in range(turn):x,y=-y,x
            if (x,y)==(1,0):continue
            if r=='C':
                if not bank:r='V'
                elif not passage:r='T'
            if r=='V':bank=True
            if r=='T':passage=True;yield 'Tram',major,0
            if r=='W':yield 'Terminal',int((lot+d)%2==0),0
            if r in 'HB':
                if (lot+d+climate)%4==0:yield 'Shop',1,0
                else:yield 'Studio',(0,2,3)[lot%3],(lot+d)%3
        elif r=='L':yield 'Shop',1,0
        elif d<44:
            if r=='H':yield 'Line',major,0
            if r=='T':yield 'Tram',major,0
        elif d<52:
            if r in 'ABQR':yield 'Tide',major,0
            if r=='H':yield 'Terminal',int((lot+d)%2==0),0
        elif d<64:
            if r in 'GV':yield 'Wind',major,0
            if r in 'HB':yield 'Terminal',int((lot+d)%2==0),0
        else:
            if r in 'AB':yield 'Depot',major,0
            if r=='G':yield 'Hangar',major,0
