"""Unfurl and hit foley for eight capes. 48 kHz signed mono, deterministic."""
from HighwaterSound import Scene,read,write,RATE
import numpy as np
import hashlib,sys
def effect(n):
    i=(n-1710)%8
    wake=n<1718
    span=(.662 if wake else .282)+(.025,.155,.063,.122,.12,.101,.08,.25)[i]
    s=Scene(n,span)
    s.air(.002,.21 if wake else .104,.45,115+i*10,2604,.042 if wake else .004,.47)
    s.snap(.013,.81+.062*i,.38)
    if wake:
        s.air(.092,.32,.46,430,3810,.086,.44)
        s.air(.131,.24,.37,872,7226,.111,.44)
        s.grains(.124,.211,23,.24,11291,1693)
    else:s.body(.001,.91,.52)
    at=.125 if wake else .004
    if i==0:
        s.body(at,.79,.85);s.fizz(at,.193,926,.47)
        s.grains(at,.205,35,.36,8534,482)
    if i==1:
        for j,r in enumerate([3261,5105,2064,4091]):
            s.ring(at+.032*j,r,.171+.011*j,.267)
        s.grains(at,.212,40,.31,12526,3428)
    if i==2:
        for j in range(9):
            s.fizz(at+.019*j,.024+.0021*j,4168-j*301,.27)
        s.bend(at,.21,.48,620,74,.003,.36,2.1,1.42)
    if i==3:
        s.air(at,.27,.92,315,4622,.022,.22)
        for j in range(11):
            s.bend(at+.017*j,.048,.284,s.r.uniform(245,1090),s.r.uniform(1520,3145),.003,.29,.46)
    if i==4:
        s.ring(at,1346,.33,.38)
        s.body(at+.014,1.1,.81)
        s.bend(at,.163,.342,168,914,.017,.46,.67)
    if i==5:
        for j in range(5):
            s.air(at+.044*j,.06,.62,342+j*234,5400,.018,.59)
        s.bend(at,.244,.311,1870,676,.007,.58,.85)
    if i==6:
        for j in range(6):
            s.snap(at+.021*j,1.43-j*.116,.181+j*.039)
        s.fizz(at,.148,3611,.383)
        s.body(at+.123,.66,.57)
    if i==7:
        s.bend(at,.264,.43,713,103,.064,.63,1.72,.2)
        s.air(at+.12,.26,.45,1257,9674,.062,.42)
        s.ring(at+.048,2152,.32,.283)
    s.room(.116,.196 if wake else .131,5240)
    return s.finish(.059 if wake else .067,.64)
def main():
    known=set()
    for n in range(1710,1726):
        a=effect(n)
        if '--verify' not in sys.argv:write(n,a)
        b=read(n)
        assert len(a)==len(b) and abs(b[0])+abs(b[-1])<.0001
        assert np.max(abs(b*32768-np.rint(a*32767)))<=1
        assert .02<np.std(b)<.074 and max(abs(b))<.68 and .20<len(b)/RATE<1
        known.add(hashlib.sha256(b.tobytes()).hexdigest())
    assert len(known)==16
    print("PASS 16 distinct cloak one-shots, 48 kHz mono 16 bit, bounded headroom and fades.")
if __name__=='__main__':main()
