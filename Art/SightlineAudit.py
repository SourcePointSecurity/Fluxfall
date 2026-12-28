"""Development audit for disconnected trim and double-exposed faces."""
from Sightline import *
from collections import defaultdict
def sat(p,q):
    # Separating axis test for convex components, conservative on segmented lofts.
    _,_,a,fa=p
    _,_,b,fb=q
    def edges(verts,faces):
        return [sub(verts[v],verts[u]) for f in faces for u,v in zip(f,f[1:]+f[:1]) if u<v]
    def normals(verts,faces):
        for f in faces:
            u,v,w=[verts[k] for k in f[:3]]
            yield cross(sub(v,u),sub(w,u))
    def axes():
        yield from normals(a,fa);yield from normals(b,fb)
        for x in edges(a,fa):
            for y in edges(b,fb):yield cross(x,y)
    seen=set()
    for axis in axes():
        if dot(axis,axis)<1e-7:continue
        axis=unit(axis)
        key=tuple(round(v,6) for v in axis)
        if key in seen:continue
        seen.add(key)
        aa=[dot(x,axis) for x in a];bb=[dot(x,axis) for x in b]
        if max(min(aa)-max(bb),min(bb)-max(aa))>.01:return False
    return True
def audit_connect(model):
    blocks=models[model]
    boxes=[[ (min(col),max(col)) for col in zip(*points)] for _,_,points,_ in blocks]
    parent=list(range(len(boxes)))
    def find(i):
        while parent[i]!=i:
            parent[i]=parent[parent[i]]
            i=parent[i]
        return i
    for i,b in enumerate(boxes):
        for j in range(i):
            if find(i)==find(j):continue
            if any(lo>n or hi<m for (lo,hi),(m,n) in zip(b,boxes[j])):continue
            if sat(blocks[i],blocks[j]):parent[find(i)]=find(j)
    islands=defaultdict(list)
    for i in range(len(boxes)):islands[find(i)].append(i)
    for ids in sorted(islands.values(),key=len,reverse=True)[1:]:
        print('Unconnected',model,[blocks[i][0] for i in ids][:3],tuple(round((x+y)/2) for x,y in boxes[ids[0]]))
    return len(islands)
def audit_flat(model):
    planes=defaultdict(list)
    for label,mat,verts,faces in models[model]:
        for f in faces:
            pts=[verts[i] for i in f]
            a,b,c=pts[:3]
            n=unit(cross(sub(b,a),sub(c,a)))
            for d in range(3):
                if abs(n[d])<.999999:continue
                if max(abs(p[d]-a[d]) for p in pts)>.01:continue
                box=[(min(t),max(t)) for i,t in enumerate(zip(*pts)) if i!=d]
                planes[d,round(a[d],3),round(n[d])].append((label,mat,box))
    warnings=set()
    for plane,parts in planes.items():
        for i,(label,m,box) in enumerate(parts):
            for other,n,b in parts[:i]:
                if m==n:continue
                if any(min(u,v)-max(a,c)<.15 for (a,u),(c,v) in zip(box,b)):continue
                warnings.add((label,other,plane))
    for issue in sorted(warnings):print(model,issue)
    return len(warnings)
if __name__=='__main__':
    build()
    for key in models:
        print(key,audit_connect(key),audit_flat(key))

