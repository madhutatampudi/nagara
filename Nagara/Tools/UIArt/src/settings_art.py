import sys; sys.path.insert(0, r"C:\Users\madhu\AppData\Local\Temp\claude\7d2a0e28524b1b27\98518160-b3c5-4914-a8c8-8007d40fbee3\scratchpad\ui")
from imgio import *; import numpy as np
O=r"C:\Users\madhu\AppData\Local\Temp\claude\7d2a0e28524b1b27\98518160-b3c5-4914-a8c8-8007d40fbee3\scratchpad\ui"
a = load(r"D:\AI\Game\Docs\Characters\Reference\setteing.jpg")
k = 1/0.686; ox=500
def P(x,y): return int(x*k)+ox, int(y*k)          # preview -> full
def box(px0,py0,px1,py1):
    x0,y0 = P(px0,py0); x1,y1 = P(px1,py1); return x0,y0,x1,y1
def blur(F, k=15):
    for ax in (0,1):
        pad=[(0,0)]*3; pad[ax]=(k//2,k//2); Fp=np.pad(F,pad,mode='edge'); cs=np.cumsum(Fp,axis=ax,dtype=np.float64)
        z=np.zeros_like(np.take(cs,[0],axis=ax)); cs=np.concatenate([z,cs],axis=ax); n=F.shape[ax]
        F=((np.take(cs,range(k,k+n),axis=ax)-np.take(cs,range(0,n),axis=ax))/k).astype(np.float32)
    return F
def erase(img,x0,y0,x1,y1,xl,xr,vmix):
    x0-=22; x1+=22; y0-=4; y1+=4; xl-=24; xr+=24
    out=img.copy()
    L=img[y0:y1,xl-3:xl+3].mean(axis=1); R=img[y0:y1,xr-3:xr+3].mean(axis=1)
    T=img[y0-8:y0-2,x0:x1].mean(axis=0); B=img[y1+2:y1+8,x0:x1].mean(axis=0)
    h=y1-y0
    tx=((np.arange(x0,x1)-xl)/(xr-xl))[None,:,None]; ty=((np.arange(y0,y1)-(y0-5))/(h+10))[:,None,None]
    F=(1-vmix)*((1-tx)*L[:,None,:]+tx*R[:,None,:])+vmix*((1-ty)*T[None,:,:]+ty*B[None,:,:])
    F=blur(F)
    hh,ww=F.shape[:2]; fy=np.minimum(np.arange(hh),np.arange(hh)[::-1])[:,None]; fx=np.minimum(np.arange(ww),np.arange(ww)[::-1])[None,:]
    w=np.clip(np.minimum(fy,fx)/14.0,0,1)[...,None].astype(np.float32); w=w*w*(3-2*w)
    F=img[y0:y1,x0:x1]*(1-w)+F*w
    out[y0:y1,x0:x1]=F; return out
def flat(img,x0,y0,x1,y1,col):
    out=img.copy(); out[y0:y1,x0:x1]=col; return out
def alpha_by_lum(c, inner, lo, hi):
    lum=c[...,:3].max(axis=2); al=np.clip((lum-lo)/(hi-lo),0,1)
    x0,y0,x1,y1=inner; al[y0:y1,x0:x1]=1; c=c.copy(); c[...,3]=al; return c

# --- tabs (active emerald, idle dark), text erased
def tab(px0,px1,txt_px0,txt_px1,name,vmix):
    x0,y0,x1,y1 = box(px0,176,px1,252); pad=6
    c=a[y0-pad:y1+pad, x0:x1].copy()
    tx0,ty0,tx1,ty1 = box(txt_px0,196,txt_px1,240)
    c=erase(c, tx0-x0, ty0-(y0-pad), tx1-x0, ty1-(y0-pad), tx0-x0-14, tx1-x0+14, vmix)
    c=alpha_by_lum(c,(0,0,c.shape[1],c.shape[0]),0.035,0.09)
    save(c, O+"\\"+name); return c.shape
print("tabs", tab(100,388,150,336,"T_UI_TabActive.png",0.5), tab(405,693,482,615,"T_UI_TabIdle.png",0.3))
# --- BACK button
x0,y0,x1,y1 = box(536,776,866,866); pad=4
c=a[y0-pad:y1+pad,x0:x1].copy(); tx0,ty0,tx1,ty1 = box(640,798,765,848)
c=erase(c,tx0-x0,ty0-(y0-pad),tx1-x0,ty1-(y0-pad),tx0-x0-18,tx1-x0+18,0.5)
c=alpha_by_lum(c,(0,0,c.shape[1],c.shape[0]),0.04,0.1); save(c,O+r"\T_UI_BtnBack.png"); print("back",c.shape)
# --- frame: panel with title text, tabs, rows, back erased to the interior black
X0,Y0,X1,Y1 = box(44,48,1356,896)
f=a[Y0:Y1,X0:X1].copy()
sx0,sy0,sx1,sy1 = box(120,758,330,774); bl = a[sy0:sy1,sx0:sx1].reshape(-1,4).mean(axis=0)
def fl(p0,q0,p1,q1):
    global f
    x0,y0,x1,y1 = box(p0,q0,p1,q1); f=flat(f,x0-X0,y0-Y0,x1-X0,y1-Y0,bl)
fl(300,68,1100,142)     # SETTINGS word
fl(70,170,1330,246)     # tabs
fl(62,252,1338,765)     # rows + scroll
fl(300,768,1100,878)    # back
bx0,by0,bx1,by1 = box(60,240,1340,256); band=f[by0-Y0:by1-Y0, bx0-X0:bx1-X0]
band[...,1]=np.minimum(band[...,1], band[...,0]*0.85); band[...,2]=np.minimum(band[...,2], band[...,0]*0.5)
f[...,3]=1; save(f,O+r"\T_UI_SettingsFrame.png"); print("frame",f.shape)
