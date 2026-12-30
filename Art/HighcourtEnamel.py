"""Packed studio materials. Each Highcourt die uses the same projected
pitch and channel assignment as the corresponding Unreal instance.
"""
import bpy
from HighcourtTimeline import *

@lru_cache(None)
def texture(element=''):
    name='T_Highcourt'+('_'+element if element else '')+'.tga'
    image=bpy.data.images.load(str(ART/name),check_existing=True)
    image.colorspace_settings.name='Non-Color'
    image.alpha_mode='CHANNEL_PACKED'
    dim=2048 if element else 4096
    assert tuple(image.size)==(dim,dim)
    if not image.packed_file:image.pack()
    assert image.packed_file
    image.filepath_raw='//'+name
    return image
def linear(s):
    return tuple(x/3294.6 if x<=10 else ((x/255+.055)/1.055)**2.4 for x in bytes.fromhex(s))+(1.,)
def warning(color,channel,host,slot,frame):
    tell,hit,opened,hot,phase=cues()[frame,:5]
    if host:
        if host in PORTABLE:
            fit=hosts()[host][frame,slot,-3:]
            if max(fit)>0:return tuple(fit)
        return (.18,2.61,3.) if opened>.28 else (1.8+tell*3+1.2*hit,.23+tell,.11+.29*tell)
    eye=channel=='eye'
    signal=.59*tell+.81*hit+.38*hot if eye else tell+.33*hot
    power=int(.5+12*((1.67 if eye else .96)+phase*.27+signal*1.31+opened*.65))/12
    cut=int(.5+opened*12)*(.078 if eye else .031)
    return tuple((a*(1-cut)+b*cut)*power for a,b in zip(color,(.091,.864,1.)))
def animate(p,color,channel,host,slot):
    socket=p.inputs['Emission Color']
    p.inputs['Emission Strength'].default_value=1.
    last=None
    for frame in range(FRAMES):
        glow=warning(color,channel,host,slot,frame)
        if glow==last and frame<FRAMES-1:continue
        if last is not None and frame>before+1:
            socket.default_value=(*last,1.)
            socket.keyframe_insert(data_path='default_value',frame=frame)
        socket.default_value=(*glow,1.)
        socket.keyframe_insert(data_path='default_value',frame=frame+1)
        last=glow
        before=frame
@lru_cache(None)
def coat(element,role,code,host=0,slot=-1):
    type_=SURFACE.get(role,-1)
    ink=linear(code)
    tag=element+'  '+role+'  '+code
    if host:tag+=f'  {host:02d}.{slot:02d}'
    m=bpy.data.materials.new(tag)
    m['Pigment']=code
    m['Surface']=role
    m.diffuse_color=ink
    if role=='pilot':m.diffuse_color=(1.,.09,.037,1.)
    if role=='fixed':m.diffuse_color=(1.,.85,.47,1.)
    if not m.node_tree:m.use_nodes=True
    tree=m.node_tree
    p=tree.nodes.get('Principled BSDF')
    out=tree.nodes.get('Material Output')
    p.inputs['Base Color'].default_value=m.diffuse_color
    if type_>=8 or role=='pilot':
        p.inputs['Metallic'].default_value=.06
        p.inputs['Roughness'].default_value=.2
        animate(p,ink,role,host,slot)
        return m
    if type_<0:
        metal,rough=(.57,.36)
        if role=='fixed':
            metal,rough=.15,.19
            p.inputs['Emission Color'].default_value=(1.,.86,.54,1.)
            p.inputs['Emission Strength'].default_value=1.3
        p.inputs['Metallic'].default_value=m.metallic=metal
        p.inputs['Roughness'].default_value=m.roughness=rough
        return m

    # A studio light has no derivative-based distance cutoff. Keep the
    # micro-engraving at portrait distance, attenuating it through mipmaps.
    s=type_
    metal=(.47,.54,.38,.87,.18,.025,.078,.76)[s]
    rough=(.399,.399,.57,.276,.247,.619,.473,.345)[s]
    relief=(.86,.55,.59,.35,0.,0.,.16,.94)[s]
    stamp=(.83,.62,0.,.24,.43,1.,.18,0.)[s]
    wear=(1.,1.,1.,1.,0.,.11,.22,1.)[s]
    scuff=(.51-.17*(s==3))*wear
    foil=stamp*(.72+.19*(s==5))
    m.metallic=metal
    m.roughness=rough
    p.location=(980,246)
    out.location=(1310,263)
    p.inputs['Coat Weight'].default_value=(.29,.25,.063,.14,.73,.017,.04,.13)[s]
    p.inputs['Coat Roughness'].default_value=.18 if s==4 else .27
    p.inputs['Emission Color'].default_value=ink
    p.inputs['Emission Strength'].default_value=.36 if s==4 else .053
    def node(kind,title,x,y):
        q=tree.nodes.new('ShaderNode'+kind)
        q.location=(x,y)
        q.label=title
        return q
    wire=tree.links.new
    def probe(name,label,x,y,src):
        tx=node('UVMap',name,x-214,y)
        tx.uv_map=name
        img=node('TexImage',label,x,y)
        img.image=texture(src)
        wire(tx.outputs['UV'],img.inputs['Vector'])
        sep=node('SeparateColor','Blue  •  pigment',x+282,y)
        wire(img.outputs['Color'],sep.inputs['Color'])
        return img.outputs['Color'],sep.outputs['Blue'],img.outputs['Alpha']
    def madd(title,src,mul,bias,x,y):
        n=node('Math',title,x,y)
        n.operation='MULTIPLY_ADD'
        wire(src,n.inputs[0]);n.inputs[1].default_value=mul;n.inputs[2].default_value=bias
        return n.outputs[0]
    stock,finish,cut=probe('Press','4K  /  Combed alloy',-1520,446,'')
    die,print_,gild=probe('Die','2K  /  '+element,-1520,-83,element)
    glide=.43*(1.-.64*(s==4))
    shade=madd('Variation',finish,glide,1.05-glide*.5,-977,476)
    grain=madd('Ink depth',print_,stamp*.57,1.-stamp*.23,-977,251)
    patina=madd('Edge wear',cut,scuff,0.,-974,27)
    press=madd('Foil',gild,foil,0.,-974,-198)
    layer=node('Math','Grain',-678,486)
    layer.operation='MULTIPLY'
    wire(shade,layer.inputs[0]);wire(grain,layer.inputs[1])
    dye=node('VectorMath','Fired pigment',-432,498)
    dye.operation='SCALE'
    dye.inputs[0].default_value=ink[:3]
    wire(layer.outputs[0],dye.inputs['Scale'])
    oxid=node('MixRGB','Exposed metal',-154,511)
    wire(patina,oxid.inputs[0])
    wire(dye.outputs['Vector'],oxid.inputs[1])
    oxid.inputs[2].default_value=(.086,.109,.13,1.) if s==2 else (.39,.47,.54,1.)
    leaf=node('MixRGB','Pressed leaf',103,515)
    wire(press,leaf.inputs[0]);wire(oxid.outputs[0],leaf.inputs[1])
    glint=1. if s==3 else .53 if s==4 else 0.
    leaf.inputs[2].default_value=tuple(a*(1-glint)+glint*min(1.,b*1.28+.27)
         for a,b in zip((.89,.55,.173),ink))+(1.,)
    wire(leaf.outputs[0],p.inputs['Base Color'])
    wear_gloss=madd('Polish',finish,-.16,rough+.08,-444,242)
    reflection=madd('Leaf polish',gild,-.12*stamp,0.,-444,24)
    gloss=node('Math','Roughness',-144,226)
    gloss.operation='ADD'
    wire(wear_gloss,gloss.inputs[0]);wire(reflection,gloss.inputs[1])
    wire(gloss.outputs[0],p.inputs['Roughness'])
    metalbase=madd('Substrate',cut,.26*wear,metal,-445,-206)
    leafmetal=madd('Foil metal',gild,stamp*(.34+.29*(s==5)),0.,-444,-440)
    alloy=node('Math','Alloy',-125,-96)
    alloy.operation='ADD'
    alloy.use_clamp=True
    wire(metalbase,alloy.inputs[0]);wire(leafmetal,alloy.inputs[1])
    wire(alloy.outputs[0],p.inputs['Metallic'])
    # Invert green with the texture-coordinate convention. Keep the blue
    # elevation constant because both tiles carry pigment in that byte.
    a=.12+.47*relief
    b=.51*stamp
    profile=node('VectorMath','Coined edge',-413,-713)
    profile.operation='MULTIPLY_ADD'
    wire(stock,profile.inputs[0])
    profile.inputs[1].default_value=(a,-a,0.)
    profile.inputs[2].default_value=(.5*(1-a-b),.5*(1+a+b),1.)
    carve=node('VectorMath','Engraving',-112,-659)
    carve.operation='MULTIPLY_ADD'
    wire(die,carve.inputs[0])
    carve.inputs[1].default_value=(b,-b,0.)
    wire(profile.outputs[0],carve.inputs[2])
    normal=node('NormalMap','Stamped relief',161,-582)
    normal.uv_map='Press'
    wire(carve.outputs[0],normal.inputs['Color'])
    wire(normal.outputs[0],p.inputs['Normal'])
    return m

def finishes(i,rgb,host,k):
    if not host:
        roles={code:name for name,code in palette(i).items()}
        return [coat(DESIGN[i][2],roles[code],code) for code in rgb]
    paints=[]
    for code in rgb:
        if code=='ff355c':
            paints.append(coat('Foundation','pilot',code,host,k))
        elif code in ('fff0ff','ff9042'):
            paints.append(coat('Foundation','fixed',code))
        else:paints.append(coat('Foundation','chassis',code))
    return paints
def indexed(v,indices):
    # Weld exact positions at matching shades. Leave coincident panels as
    # independent faces when their material changes or a seam is doubled.
    p=v.reshape(-1,3)
    dye=np.repeat(indices,3)
    key=np.column_stack([p,dye])
    u,labels=np.unique(key,axis=0,return_inverse=True)
    labels=labels.reshape(-1,3)
    points=u[:,:3]
    _,valid=np.unique(np.sort(labels,axis=1),axis=0,return_index=True)
    if len(valid)<len(labels):
        clones=np.ones(len(labels),bool)
        clones[valid]=False
        labels[clones]=np.arange(clones.sum()*3).reshape(-1,3)+len(points)
        points=np.vstack((points,v[clones].reshape(-1,3)))
    assert (np.diff(np.sort(labels,axis=1),axis=1)>0).all()
    return points,labels
def fabricate(i,name,colors,v,t=0,k=-1):
    mesh=bpy.data.meshes.new(name)
    pigments,slots=np.unique(colors,axis=0,return_inverse=True)
    slots=slots.astype('i4').reshape(-1)
    codes=[bytes(c).hex() for c in pigments]
    paint=finishes(i,codes,t,k)
    points,faces=indexed(v,slots)
    mesh.from_pydata((.01*points).tolist(),[],faces.tolist())
    for mat in paint:mesh.materials.append(mat)
    mesh.polygons.foreach_set('material_index',slots)
    assert not mesh.validate(),name
    assert len(mesh.polygons)==len(v)
    if not t:
        # Project using the highest-area plane. X, Y and Z ties follow
        # the host renderer. V travels upwards inside Blender, so reverse
        # it once per layer along with the normal's green component.
        d=np.abs(np.cross(v[:,1]-v[:,0],v[:,2]-v[:,0]))
        xy=d[:,2]>np.maximum(d[:,0],d[:,1])
        yz=(~xy)&(d[:,0]>d[:,1])
        u=np.where(yz[:,None],v[:,:,1],v[:,:,0])
        w=np.where(xy[:,None],v[:,:,1],v[:,:,2])
        coordinates=np.stack([u,w],axis=2)/(96.*natural_size(KINDS[i]))+.5
        for label,scale in (('Press',1.),('Die',2.25)):
            layer=mesh.uv_layers.new(name=label)
            uv=coordinates*scale
            uv[:,:,1]=1.-uv[:,:,1]
            layer.data.foreach_set('uv',np.ascontiguousarray(uv,'f').ravel())
        mesh.uv_layers.active_index=0
        mesh.uv_layers[0].active_render=True
    mesh.polygons.foreach_set('use_smooth',np.ones(len(v),dtype='?'))
    mesh.set_sharp_from_angle(angle=radians(34.5))
    mesh.update()
    mesh['Faces']=len(v)
    mesh['File']=name+'.tri'
    return mesh
@lru_cache(None)
def hostmesh(t,slot,name):
    colors,v=mesh(name)
    return fabricate(-1,name,colors,v,t,slot)
def base(t,k,h):
    dynamic=((mesh(h.model)[0]==[255,53,92]).all(axis=1)).any()
    return hostmesh(t,k if dynamic else -1,h.model)
def overlay(i,j):
    return fabricate(i,file(i,j)[:-4],*raw(i,j))
def pack_stock():
    for name in ('',)+ELEMENTS:
        img=texture(name)
        img.use_fake_user=True
