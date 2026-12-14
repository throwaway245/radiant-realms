#!/usr/bin/env python3
"""Build right-facing villager animation strips using Arc Lands citizens as reference.

Visual reference source: the original citizen_idle.png, citizen_walk.png, and
citizen_mine.png strips in app/assets/arclands/Characters/. Do not use the
removed synthetic reference_villager image. Preserve the source character's
proportions, palette choices, and pixel-outline language. Strips match the loader grids:
idle 11x19x27, walk 8x32x30, mine 8x51x28. All painted colors belong to
Ekko-64; outlines are #0d0d0f, two pixels except at ground contact.
"""
from PIL import Image, ImageDraw
import os

# Ekko-64 palette (Lospec), exact hex values.
PAL = ['#fffffa','#e5e3e3','#bab2b6','#948690','#6b606e','#504254','#322b3b','#1e1b27','#0d0d0f','#4f4540','#695e57','#9a8d7a','#d5c9ab','#fbf2d0','#b5ae91','#83816c','#5a5c58','#383849','#94a285','#738369','#546851','#374c46','#2a3941','#242832','#c0d9d9','#789aac','#567183','#3e515e','#f5db93','#d9b56f','#bb9256','#9c7444','#795636','#553b2c','#362a29','#262026','#38222d','#542434','#752b39','#96413d','#b56246','#d88e4f','#efc15f','#c2b752','#a0a34b','#7e8940','#5e7745','#3d654d','#517f4e','#719d50','#97bd56','#2d416e','#3b6992','#518da3','#83c5cf','#befbfb','#242849','#372b54','#4d3454','#67455f','#866170','#ad827f','#e7b19e','#f2d3b5']
def c(i): return tuple(bytes.fromhex(PAL[i][1:]))
OUT=c(8); HAT=c(30); HATD=c(31); HATL=c(29); SKIN=c(62); SKINL=c(63); SKIND=c(61); HAIR=c(33)
TUNIC=c(46); TUNICS=c(47); TUNICL=c(49); GOLD=c(29); BELT=c(33); BUCKLE=c(28)
PANTS=c(51); PANTSD=c(56); BOOT=c(34); WOOD=c(31); METAL=c(26); METALL=c(25)
class Canvas:
 def __init__(self,w,h): self.w=w; self.h=h; self.p={}
 def dot(self,x,y,col):
  if 0<=x<self.w and 0<=y<self.h: self.p[x,y]=col
 def rect(self,x0,y0,x1,y1,col):
  for y in range(y0,y1+1):
   for x in range(x0,x1+1): self.dot(x,y,col)
 def line(self,x0,y0,x1,y1,col):
  n=max(abs(x1-x0),abs(y1-y0),1)
  for i in range(n+1): self.dot(round(x0+(x1-x0)*i/n),round(y0+(y1-y0)*i/n),col)
 def outline(self):
  solid=set(self.p)
  for _ in range(2):
   rim=set()
   for x,y in solid:
    for dx in (-1,0,1):
     for dy in (-1,0,1):
      q=(x+dx,y+dy)
      if q not in self.p and 0<=q[0]<self.w and 0<=q[1]<self.h and q[1]!=self.h-1: rim.add(q)
   for q in rim:self.p[q]=OUT
   solid |= rim
 def image(self):
  im=Image.new('RGBA',(self.w,self.h),(0,0,0,0)); p=im.load()
  for (x,y),col in self.p.items():p[x,y]=(*col,255)
  return im

def figure(w,h,mode='idle',phase=0):
 g=Canvas(w,h); floor=h-1
 # A profile silhouette: brim projects to the right, single eye/nose face right.
 if mode=='idle': ox,oy=2,2; stride=0; bob=(1 if phase in (1,2,7,8) else 0)
 elif mode=='walk': ox,oy=8,4; stride=[-2,-1,0,1,2,1,0,-1][phase]; bob=[0,1,2,1,0,1,2,1][phase]//2
 else: ox,oy=12,2; stride=0; bob=0
 oy+=bob
 # Familiar straw hat silhouette: broad brim, softly stepped crown, light band.
 g.rect(ox+2,oy+2,ox+12,oy+3,HATD)
 g.rect(ox+3,oy+1,ox+11,oy+2,HAT)
 g.rect(ox+4,oy,ox+9,oy+1,HAT)
 g.rect(ox+5,oy,ox+8,oy,HATL)
 g.rect(ox+9,oy+2,ox+13,oy+2,HATL)
 # Round chibi head; nose and one readable eye point to the right.
 g.rect(ox+4,oy+4,ox+10,oy+8,SKIN)
 g.rect(ox+9,oy+6,ox+12,oy+7,SKIN)
 g.rect(ox+5,oy+8,ox+9,oy+8,SKIN)
 g.dot(ox+8,oy+5,HAIR)             # visible profile eye
 g.dot(ox+11,oy+6,SKIND)           # nose
 g.dot(ox+9,oy+7,SKINL)            # cheek highlight
 g.rect(ox+3,oy+4,ox+4,oy+7,HAIR) # hair at back of head
 # Broad little tunic, collar, belt and buckle; dimensions echo original citizen.
 g.rect(ox+5,oy+8,ox+8,oy+9,SKIN)
 g.rect(ox+3,oy+9,ox+11,oy+16,TUNIC)
 g.rect(ox+3,oy+10,ox+4,oy+15,TUNICL)
 g.rect(ox+9,oy+10,ox+11,oy+15,TUNICS)
 g.rect(ox+6,oy+9,ox+10,oy+9,GOLD)
 g.rect(ox+4,oy+15,ox+11,oy+15,BELT);g.rect(ox+9,oy+15,ox+10,oy+15,BUCKLE)
 # Forearm and hand on the visible, facing side.
 if mode=='mine':
  g.rect(ox+9,oy+10,ox+11,oy+11,TUNICS)
  g.rect(ox+10,oy+11,ox+11,oy+14,SKIN);g.dot(ox+11,oy+14,SKINL)
 else:
  arm_y=oy+11+(stride//2 if mode=='walk' else 0)
  g.rect(ox+10,arm_y,ox+11,arm_y+2,TUNICS)
  g.rect(ox+11,arm_y+2,ox+12,arm_y+4,SKIN);g.dot(ox+12,arm_y+4,SKINL)
 # Stocky blue breeches and broad boots, stepped like the source sprite.
 leg_y=oy+16
 for j,dx in enumerate((0,5)):
  shift=(stride if j==0 else -stride) if mode=='walk' else 0
  lift=(1 if mode=='walk' and ((phase in (2,3) and j==0) or (phase in (6,7) and j==1)) else 0)
  x=ox+4+dx+shift
  g.rect(x,leg_y-lift,x+3,leg_y+2-lift,PANTS)
  g.rect(x+2,leg_y-lift,x+3,leg_y,PANTSD)
  by=min(floor-1,leg_y+3-lift)
  g.rect(x+shift//2,by,x+3+shift//2,floor-1,BOOT)
 # Pickaxe is always on the facing/right side, visibly held in the right hand.
 if mode=='mine':
  # Follow an overhead-to-chop arc, staying in the oversized mine frame.
  a=[-1,-2,-3,-2,-1,0,1,2][phase]
  hx=ox+10; hy=oy+12
  endx=hx+16; endy=hy+a*3
  g.line(hx,hy,endx,endy,WOOD)
  g.line(endx-3,endy-2,endx+3,endy+2,METAL)
  g.dot(endx+3,endy+2,METALL);g.dot(endx-3,endy-2,METALL)
 g.outline()
 return g.image()

def strip(frames,w,h):
 out=Image.new('RGBA',(w*len(frames),h),(0,0,0,0))
 for i,im in enumerate(frames):out.alpha_composite(im,(i*w,0))
 return out
idle=strip([figure(19,27,'idle',i) for i in range(11)],19,27)
walk=strip([figure(32,30,'walk',i) for i in range(8)],32,30)
mine=strip([figure(51,28,'mine',i) for i in range(8)],51,28)
base=os.path.dirname(os.path.abspath(__file__))
idle.save(os.path.join(base,'villager_idle.png'));walk.save(os.path.join(base,'villager_walk.png'));mine.save(os.path.join(base,'villager_mine.png'))
# preview with all frames, nearest-neighbor visual review is easy in image viewer
preview=Image.new('RGBA',(414,111),(30,27,39,255))
for y,im in ((8,idle),(39,walk),(73,mine)):preview.alpha_composite(im,(3,y))
preview.save(os.path.join(base,'villager_spritesheet.png'))
print('generated right-facing profile strips:',idle.size,walk.size,mine.size)
