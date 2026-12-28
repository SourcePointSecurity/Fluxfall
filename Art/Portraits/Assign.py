# Semantic grouping of the original editable assemblies (object or disconnected shell index).
names="vega moss lux flint nyx sol rook iris tern briar lyra beryl".split()
parts='base chest head left right tool'.split()
heads=['16-18 31-33 41-60','16-18 31-33 39-50 54-56','16-18 31-33 39-41 44-47 50-83',
 '13-16 25-28 34 61-89','13-16 25-28 34 51-66','13-16 25-28 41 58-96',
 '13-16 25-28 34 69-102','13-16 25-28 35 86-108','92-120 128-135 143-170',
 '101-125 156-182 195-203 216-249 258-261','151-233 254-264 287-297 302-309 321-329',
 '256-368 386-406 409-410 429-442 445-446 471-483']
arms=['4-6 19-21','4-6 19-21 51-53 57-59','4-6 19-21 42-43 48-49','35-60','35-38 43-46','42-57','35-49 52-66','36-45 48-57','32-44 69-81 121-127 136-142','32-44 69-81 126-155 250-257','78-102 114-138 247-253 265-268 280-286 298-301','85-132 170-212 369-385 407-408 411-421 443-444 447-457']
def contains(s,i):
 for a in s.split():
  e=a.split('-')
  if int(e[0])<=i<=int(e[-1]):return True
 return False
def assign(k,data):
 cradle=next(i for i,x in enumerate(data) if x[0]=='Cradle')
 prev=1
 for i,(n,p,t) in enumerate(data):
  x,y,z=(sum(q)/len(q) for q in zip(*p))
  if k<10 and i>=cradle:
   if n=='Retainer':a=2 if z>0 else (3 if y<0 else 4) if abs(y)>26 else 1
   elif n in ('Lock nut','Drive','Check'):a=prev
   else:a=0 if i<cradle+29 else 1
  elif k>=10 and i<=26:a=0
  elif contains(heads[k],i):a=2
  elif contains(arms[k],i):a=3 if y<0 else 4
  else:a=1
  prev=a
  yield a


