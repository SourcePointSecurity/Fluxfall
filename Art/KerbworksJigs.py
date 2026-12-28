"""Offline contact jigs. Built from the Arena solid dimensions in centimeters.
The jigs are for modeling and measurement only. None ship in the game model path.
"""
from Kerbworks import *
def supports(i):
    b=[]
    def shape(center,size,role,rot=(0,0,0),tube=False):b.append((center,size,role,rot,tube))
    def cyl(z,d,h,m):shape((0,0,z),(d,d,h),m,tube=True)
    if i==0:
        shape((0,0,57),(418,104,114),'hull')
        shape((0,0,107),(424,110,15),'stripe')
        shape((0,0,9),(427,117,18),'steel')
        for s in sides:
            shape((s*159,0,58),(22,118,118),'dark')
            shape((s*159,0,106),(12,120,9),'lamp')
            for k in range(-2,3):shape((39*k,s*53,58),(17,4,43),'steel',(25,0,0))
    if i==1:
        shape((0,0,126),(456,205,252),'steel')
        for s in sides:
            for k in range(-7,8):shape((28*k,s*105,126),(18,7,219),'hull')
            for a in sides:
                shape((s*219,a*102,126),(24,23,258),'stripe')
                shape((s*230,a*46,126),(7,82,212),'deck')
                shape((s*235,a*73,126),(5,6,212),'dark')
            shape((0,s*111,182),(421,9,42),'stripe')
            shape((-148,s*117,182),(85,4,10),'enamel')
        shape((0,0,247),(464,220,15),'dark')
    if i==2:
        cyl(180,252,360,'hull')
        for z in (15,67,301,349):cyl(z,272,28,'dark')
        cyl(268,254,38,'stripe')
        cyl(303,275,8,'lamp')
        cyl(387,114,56,'steel')
        for s in sides:shape((s*130,0,158),(28,28,316),'steel',tube=True)
    if i==3:
        shape((0,0,86),(182,182,172),'deck')
        shape((0,0,159),(189,189,29),'stripe')
        for s in sides:
            shape((s*73,0,88),(15,192,176),'dark')
            shape((0,s*73,88),(192,15,176),'dark')
            for j in range(5):
                shape((s*93,0,44+j*17),(6,96,9),'steel')
                shape((0,s*93,44+j*17),(96,6,9),'steel')
    if i==4:
        shape((0,-71.5,185),(1174,143,370),'steel')
        shape((0,6.5,197),(1167,18,143),'deck')
        shape((0,17.5,224),(1156,7,17),'stripe')
        for j in range(-2,3):
            shape((263*j,25.5,184),(47,26,367),'dark')
            shape((263*j,42.5,307),(28,11,32),'lamp')
    if i==5:
        shape((0,-51,53),(486,102,106),'hull')
        shape((0,-51,97),(490,112,19),'stripe')
    if i==6:
        shape((0,-165.5,52),(654,331,104),'deck')
        shape((0,-165.5,102),(648,324,4),'hull')
        shape((0,4.5,63),(598,10,21),'stripe')
        for j in range(-1,2):shape((j*189,13.5,63),(99,8,9),'lamp')
    if i==7:
        cyl(202,228,404,'deck')
        for z in (26,104,349,403):cyl(z,258,37,'steel')
        for z in (139,315):cyl(z,230,13,'lamp')
        for s in sides:
            shape((0,s*107,203),(87,23,274),'enamel')
            shape((s*102,0,203),(23,86,307),'stripe')
            shape((s*102,0,421),(39,138,76),'hull',(24*s,0,0))
        cyl(425,115,24,'lamp')
    if i==8:
        cyl(133,206,266,'dark')
        for j in range(7):
            cyl(46+28*j,215,23,'steel')
            cyl(35+28*j,210,9,'lamp')
        for x in sides:
            for y in sides:shape((x*74,y*74,134),(29,29,260),'hull')
        for z in (14,247):cyl(z,236,31,'hull')
        cyl(263,165,9,'lamp')
        cyl(270,98,28,'steel')
    if i==9:
        shape((0,0,65),(313,158,130),'hull')
        for k,h in enumerate((183,267,154,212,161),-2):
            shape((k*55,k*8,h*.44),(78,130,h),'enamel',(5*k,15*k,7*k))
            shape((k*55,-48,h*.32),(72,83,h*.67),'deck',(6*k,-9*k,6*k))
    if i==10:
        shape((0,0,151),(218,136,302),'steel')
        shape((0,0,280),(248,159,52),'dark')
        shape((0,0,277),(251,162,9),'lamp')
        for s in sides:
            shape((0,s*69,172),(184,9,130),'dark')
            for j in range(4):shape((-18,s*75,129+j*25),(80+j*19,5,5),'lamp')
            shape((s*112,0,174),(9,64,161),'stripe')
            shape((s*118,0,174),(6,12,134),'lamp')
        shape((0,0,24),(234,146,41),'deck')
    return b
