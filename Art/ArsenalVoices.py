"""Render 404 compact mechanical effects for seven ateliers.

Cue order per receiver is report, magazine release, ready and technique hit.
Use --write for production and --preview for a short local listening strip.
"""
from ArsenalDesign import FAMILIES,house,POWER
from ArsenalForms import FORMS
from AtelierSound import Foley,Bank
import sys

FIRST=2096
TIDE=2600
# Chamber pressure, body resonance, high-frequency hiss, cold exit time.
AIR=((179,680,6410,.103),(258,1180,8620,.091),(127,498,5340,.118),
     (148,548,4230,.152),(241,980,7230,.087),(189,962,10100,.176),
     (109,426,3180,.193),(274,1380,6860,.14),(218,1070,8340,.112),(181,728,4170,.148))
PIN={'Lyre':(2330,4,.061),'Gong':(931,2,.063),'Crook':(1312,3,.044),'Piston':(715,2,.047),
     'Wreath':(1785,7,.056),'Talon':(1422,4,.043),'Cage':(912,6,.078),'Palm':(1560,4,.068),
     'Fin':(1088,3,.069),'Iris':(2547,7,.057),'Spire':(2047,5,.061),'Globe':(1185,6,.074)}
def seal(i,a,v,z,t):
    type=house(i)
    hz,teeth,travel=PIN[v.motion]
    form=FORMS[i]
    hz*=.75+abs(form.twist)*.007+form.teeth*.021
    if type==0:
        a.strike(t,.073,hz,1.36*z,.43,.93)
        a.strike(t+.007,.064,hz*1.43,.46*z,.24,.87)
    if type==1:
        a.hiss(t,.055,490,3500,.36*z,.0018,.43,91.)
        a.ratchet(t+.005,travel*.685,teeth,hz,.47*z,-1)
    if type==2:
        a.strike(t,.076,hz*.47,1.08*z,1.36,.52)
        a.hiss(t+.006,.067,1350,9630,.34*z,.003,.35,167.)
    if type==3:
        a.zip(t,.075,hz*.565,hz*.186,.4*z,151.,.115)
        a.grit(t+.002,travel*.66,teeth,hz*1.42,.26*z)
    if type==4:
        a.zip(t,.07,hz*.71,hz*1.417,.235*z,246.,.072,.00078)
        a.strike(t+.004,.067,hz,.54*z,.53,.71)
    if type==5:
        # Friction under a short hauling stroke and a hard belaying stop.
        a.ratchet(t,travel*.74,teeth+1,hz*.64,.47*z,-1)
        a.hiss(t+.002,.061,346,3200,.31*z,.0038,.45,86+form.teeth)
        a.strike(t+.035,.044,hz*.43,1.24*z,.87,.65)
    if type==6:
        # Brittle flakes shear away before the heavier shutter engages.
        a.grit(t,.043,teeth+3,hz*1.63,.29*z)
        a.strike(t+.005,.056,hz*1.18,.72*z,.61,.81)
        a.hiss(t+.013,.046,4010,14700,.14*z,.0021,.27)
def report(i,a,v):
    pitch,chamber,cut,length=AIR[POWER.index(v.arm)]
    f=FORMS[i]
    k=.73+.013*f.teeth+.0041*f.lift+.0017*f.stroke
    power=1.17 if v.rate>410 else 1. if v.rate>161 else .77
    a.zip(.0001,length,pitch*2.11*k,pitch*.34,power*1.71,48.,.051,.00093,.18)
    a.strike(.0018,.047,chamber*k,1.48,1.,.58)
    a.hiss(0,length*.63,pitch*.83,cut,.74,.0007,.17)
    a.hiss(.0056,length*1.64,87,725*k,.65,.0054,.31)
    a.hiss(.0004,.037,3100,11050,.41,.0002,.16)
    if v.pellets>1:a.grit(.001,.017,v.pellets,1850*k,.32)
    if v.flight=='Line':a.hiss(.0021,.051,1700,8400,.21,.0015,.23)
    if v.flight=='Bore':a.strike(.004,.086,302*k,1.27,1.2,.72)
    if v.flight=='Bank':a.zip(.026,.093,2054*k,437,.26,157.,.042)
    if v.flight=='Skip':a.strike(.055,.062,723*k,.68,.72,.45)
    if v.flight=='Seed':a.hiss(.009,.103,296,1942,.48,.0042,.38,226)
    if v.flight=='Meteor':a.zip(.003,.159,435*k,66,.94,81,.13,.0038,.22)
    if v.flight=='Spiral':a.zip(.009,.102,279*k,1124,.41,179,.235)
    if v.flight=='Sine':a.hiss(.004,.108,730,2326,.43,.0021,.31,62)
    if v.flight=='Hook':a.zip(.012,.119,1910*k,612,.42,53,.102,.004,.29)
    if v.flight=='Vault':a.hiss(.008,.125,1130,5450,.51,.0084,.29,91.)
    if v.flight=='Braid':
        a.zip(.005,.119,1381*k,324,.27,119,.151)
        a.zip(.006,.104,521,1271*k,.218,163,.064)
    if v.flight=='Weft':
        a.zip(.004,.087,234*k,735*k,.29,41,.37)
        a.hiss(.01,.096,660,4720,.38,.003,.37,148)
    if v.flight=='Facet':
        a.grit(.011,.054,5,3120*k,.24)
        a.hiss(.018,.088,2170,12710,.29,.0013,.23,327)
    seal(i,a,v,.64,.021+min(.059,v.rate*.000069))
def reload(i,a,v):
    form=FORMS[i];hz,teeth,tooth=PIN[v.motion]
    span=a.length
    k=.75+form.lift*.019
    # Unseat, scrape, pass over the detent, then finish against the backstop.
    a.strike(0,.063,654*k,1.95,1.22,.76)
    a.strike(.018,.037,hz*k,.83,.77,.91)
    a.hiss(.026,span*.38,345,7300,.48,.024,.38,87.)
    a.ratchet(.047,tooth*1.47,teeth,hz,.55)
    a.zip(.068,span*.41,hz*.429,hz*.216,.41,198,.169,.014)
    a.hiss(span*.39,.135,166,2469,.41,.032,.43)
    a.ratchet(span*.55,span*.165,3+form.teeth//2,hz*.83,.49,-1)
    a.strike(span*.72,.071,413*k,1.92,1.29,.79)
    a.zip(span*.72,.097,307*k,102,1.33,0,.094,.0014,.2)
    seal(i,a,v,1.32,span*.753)
def ready(i,a,v):
    hz,teeth,sweep=PIN[v.motion]
    a.strike(.0001,.049,hz*.76,.91,.65,.71)
    a.ratchet(.011,sweep*.6,teeth,hz,.49)
    a.hiss(.001,.072,710,5580,.18,.0064,.416,77.)
    seal(i,a,v,.89,.032)
def contact(i,a,v):
    g=v.gift
    hz=PIN[v.motion][0]
    latch=.69+.013*FORMS[i].lift
    a.strike(.0001,.047,hz*latch,.63,.41,.77)
    a.hiss(0,.04,420,4357,.54,.00076,.35)
    a.zip(.0011,.087,312*latch,78,.78,91,.11,.0008,.39)
    if g=='Pierce':a.ratchet(.0021,.063,4,hz,1.,-1)
    if g=='Chain':
        a.grit(.0021,.074,12,hz*1.79,.37)
        a.hiss(.005,.17,850,9100,.49,.0013,.28,224.)
    if g=='Blast':
        a.zip(.001,.21,244,43,1.81,47,.13,.001,.206)
        a.hiss(.004,.16,127,1478,.83,.002,.34)
    if g=='Freeze':
        a.grit(.002,.103,15,hz*1.858,.38)
        a.hiss(.004,.14,3810,13490,.31,.007,.42)
    if g=='Scorch':
        a.hiss(.0022,.194,292,5830,.71,.009,.35,81)
        a.grit(.025,.115,8,hz*1.32,.26)
    if g=='Quick':a.zip(.0052,.117,477,1905,.58,116,.19,.003,.82)
    if g=='Needle':a.strike(.0032,.108,2127*latch,1.77,.38,.96)
    if g=='Return':
        a.ratchet(.0023,.072,5,hz*1.26,.63)
        a.strike(.079,.066,571*latch,1.46,.67,.86)
    if g=='Stagger':
        a.strike(.0066,.098,210*latch,1.79,1.31,.5)
        a.strike(.055,.068,472*latch,1.17,1.12,.64)
    if g=='Execute':a.hiss(.008,.162,284,7140,.59,.009,.31,152.)
    if g=='Surge':a.zip(.005,.17,1182,191,.71,274,.148,.003,.415)
    seal(i,a,v,.59,.073)
def render(start,stop,base,preview,name):
    bank=Bank('--write' in sys.argv,'--preview' in sys.argv)
    for i in range(start,stop):
        v=FAMILIES[i]
        lengths=(.158+min(.131,v.rate*.00022),.394+FORMS[i].lift*.0037+.006*FORMS[i].teeth,
                 .113+.00011*FORMS[i].stroke,.176+.0017*FORMS[i].lift)
        for k,fn in enumerate((report,reload,ready,contact)):
            a=Foley(base+4*(i-start)+k,lengths[k])
            fn(i,a,v)
            bank.record(a,(.081 if v.rate>106 else .071,.055,.044,.058)[k])
    bank.finish(base,4*(stop-start),preview,name)
def main():
    if '--tide' not in sys.argv:render(0,67,FIRST,(0,13,29,36,58,66),'ArsenalVoices')
    render(67,len(FAMILIES),TIDE,(0,5,10,17,21,33),'ArsenalTide')
if __name__=='__main__':main()
