if dst==2:
    # A koi lantern spins above the high platform. Low stalls shelter the
    # market on either side of a rain-silvered roof.
    skyline('b02180','0d145d',-.17,.36)
    bg.inputs[1].default_value=.74
    scene.cycles.max_bounces=3
    scene.view_settings.exposure=.16
    sun.location=(-1100,3800,5700);face(sun,(0,0,0));sun.data.energy=1.61
    sun.data.color=(.38,.47,1.)
    for j in range(16):
        y=-11600+1490*j
        place('range',(8730.+771*sin(j),y,-1200.),(0,83*j,0),(2.3,2.77,5.7+1.72*sin(j*4.82)))
        place('needle',(5460.+894*cos(6*j),.68*y,-550),(0,37*j,0),(1.71,1.46,3.76+1.58*sin(j*1.14)))
    ground=stone(1,(0,0,-160.),(31110.,41000.,303.))
    n=ground.data.materials[0].node_tree.nodes['Principled BSDF']
    n.inputs['Roughness'].default_value=.251
    n.inputs['Base Color'].default_value=color('1b244c')
    n.inputs['Metallic'].default_value=.59
    tower(570.,1280.,-14.,204.)
    car(-480.,-1631.,2280.,78.,7.,0.)
    line((-766.,-2970.,2079.),(112.,1040.,2582.),26.,11)
    # Vertical ducts over a smaller shop at the end of the lane.
    place('station',(2360.,-690.,-7.),(0,176.,0),(1.38,1.42,1.21))
    place('frieze',(1382.,-646.,723.),(0.,176.,0.),(.73,1.21,.91))
    place('sign',(1341.,-705.,1023.),(0.,176.,0.),(.65,1.28,.81))
    place('wares',(591.,-414.,-7.),(0.,180.,0.),(.84,.78,.89))
    for j in range(3):
        x,y=(-1340.+345*j,2036.-171*j)
        place('crate',(x,y,-6.),(0,24.*j,0))
        place('firepan',(x+75,y,114.),(0,24*j,0))
    for side in [-1,1]:
        for j in range(5):
            x=2220.*j-1530.;y=4560.*side
            home(x,y,-10.,-89*side,1.38)
            place('roofline',(x-481.,y-701*side,1263.),(0,-90*side,0),(.81,)*3)
            place('sign',(x,y-857*side,936.),(0,-90*side,0),(1.01,1.72,1.77))
            place('wares',(x-150.,y-1211*side,5.),(0,-91*side,0),(1.29,1.57,1.26))
            place('lamp',(x-884.,y-2490*side,193.),(0,210,0),(.83,.83,1.73))
            line((x-820.,y-2480*side,0),(x-820.,y-2480*side,1430.),68.,7)
            for h in [381,690,1240]:
                line((x-861,y-2480*side,h),(x-774,y-2480*side,h),73.,10 if side<0 else 11)
        for j in range(7):
            x=-2540.+572*j
            stone(11 if side>0 else 10,(x,-1410.+j*116 if side<0 else 1440.-j*112,3),(473,26,6))
    for j in range(5):
        x=1060+j*331.
        place('tree',(x,-2590.,0.),(0,57*j,0),(1.32,1.42,1.13))
    place('roofline',(214.,-2460.,412.),(0,166.,0),(1.14,)*3)
    place('window',(242.,-2480.,108.),(0,174.,0),(1.2,1.5,1.24))
    for j in range(23):
        y=-3180.+288*j
        u=(j/22.-.5)**2
        z=1750.+1050*u
        x=1930.+200*sin(j*.21)
        dot((x,y,z),(31,31,61),'ff4287' if j%3 else 'f67a38',5.1)
        line((x,y,z),(1930.+200*sin((j+1)*.21),y+288,1750.+1050*((j+1)/22.-.5)**2),9)
    for j in range(246):
        x,y=rng.uniform(-3900,3760),rng.uniform(-3600,3600)
        z=rng.uniform(3,2380)
        r=.36+.34*abs(x)/3900
        o=dot((x,y,z),(r,r,rng.uniform(12,57)),'829fff' if y<0 else 'fca0cc',rng.uniform(.48,1.31))
        o.rotation_euler[0]=-.16
    for t in range(30):
        x,y=rng.uniform(-3150,2700),rng.uniform(-1930,1930)
        dot((x,y,-8.5),(rng.uniform(1.1,4.),rng.uniform(16,76.),.86),'468db4' if y<0 else 'ff4082',.72)
    change('FFF0FF','70fcff',3.22);change('FF355C','ff316e',4.32)
    bulb((-280.,1460.,1179.),(.25,.5,1.),3.21e7,420.)
    bulb((-199.,-1780.,548.),(.92,.036,.24),7.91e7,328.)
    bulb((640.,-508.,710.),(.14,.25,1.),2.53e7,348.)
    bulb((-1905.,1987.,620.),(.97,.21,.33),3.47e7,780.)
    bulb((1768.,180.,774.),(.69,.11,.92),4.9e7,132.)
    eye,target,lens=(-4690.,-93.,310.),(0.,0.,1111.),26.

