"""Indexed color triangles for the standalone Arsenal. No Javascript decompressor required."""
import base64,struct
V=struct.Struct('<3h')
T=struct.Struct('<3B3H')
def pack(triangles):
    pts={}
    faces=bytearray()
    for r,g,b,*v in triangles:
        idx=[]
        for i in (0,3,6):
            p=tuple(v[i:i+3])
            idx.append(pts.setdefault(p,len(pts)))
        faces+=T.pack(r,g,b,*idx)
    raw=struct.pack('<I',len(pts))+b''.join(V.pack(*p) for p in pts)+faces
    return base64.b64encode(raw).decode('ascii')

def unpack(payload):
    raw=memoryview(base64.b64decode(payload,validate=True))
    n,=struct.unpack_from('<I',raw)
    start=4+n*V.size
    vertices=list(V.iter_unpack(raw[4:start]))
    for r,g,b,x,y,z in T.iter_unpack(raw[start:]):
        yield (r,g,b,*vertices[x],*vertices[y],*vertices[z])
