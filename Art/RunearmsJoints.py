"""Blender overlap check of late families. TackleFit also checks the gloves."""
import sys
from pathlib import Path
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
import TackleForge as tf
from TackleFit import joined
tf.assemble(range(24,36))
loose=[]
for i in range(24,36):
    name=tf.identifier(i)
    if not joined(name):loose.append(name)
assert not loose,loose
print('PASS 12 connected Dawnwheel, Storm censer, Rook shield and Tide lash models.')
