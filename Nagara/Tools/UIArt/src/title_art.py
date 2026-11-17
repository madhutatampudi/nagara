import sys; sys.path.insert(0, r"C:\Users\madhu\AppData\Local\Temp\claude\7d2a0e28524b1b27\98518160-b3c5-4914-a8c8-8007d40fbee3\scratchpad\ui")
from imgio import *; import numpy as np
O=r"C:\Users\madhu\AppData\Local\Temp\claude\7d2a0e28524b1b27\98518160-b3c5-4914-a8c8-8007d40fbee3\scratchpad\ui"
a = load(r"D:\AI\Game\Docs\Characters\Reference\start menu.jpg")
def erase(img, x0,y0,x1,y1, xl, xr, vmix):
    x0-=22; x1+=22; y0-=4; y1+=4; xl-=24; xr+=24
    """fill box by blending horizontal (row-wise) and vertical interpolation"""
    out = img.copy()
    L = img[y0:y1, xl-3:xl+3].mean(axis=1); R = img[y0:y1, xr-3:xr+3].mean(axis=1)
    T = img[y0-8:y0-2, x0:x1].mean(axis=0); B = img[y1+2:y1+8, x0:x1].mean(axis=0)
    h=y1-y0; w=x1-x0
    tx = ((np.arange(x0,x1)-xl)/(xr-xl))[None,:,None]; ty = ((np.arange(y0,y1)-(y0-5))/(h+10))[:,None,None]
    H = (1-tx)*L[:,None,:] + tx*R[:,None,:]
    V = (1-ty)*T[None,:,:] + ty*B[None,:,:]
    F = (1-vmix)*H + vmix*V
    k = 15
    for ax in (0,1):
        pad = [(0,0)]*3; pad[ax]=(k//2,k//2)
        Fp = np.pad(F, pad, mode='edge'); cs = np.cumsum(Fp, axis=ax, dtype=np.float64)
        z = np.zeros_like(np.take(cs,[0],axis=ax)); cs = np.concatenate([z,cs],axis=ax)
        n = F.shape[ax]; F = ((np.take(cs, range(k,k+n), axis=ax) - np.take(cs, range(0,n), axis=ax))/k).astype(np.float32)
    hh,ww=F.shape[:2]; fy=np.minimum(np.arange(hh),np.arange(hh)[::-1])[:,None]; fx=np.minimum(np.arange(ww),np.arange(ww)[::-1])[None,:]
    w=np.clip(np.minimum(fy,fx)/14.0,0,1)[...,None].astype(np.float32); w=w*w*(3-2*w)
    F=img[y0:y1,x0:x1]*(1-w)+F*w
    out[y0:y1, x0:x1] = F
    return out
# --- the three buttons (full-res boxes found from the 1000px probe)
btn = {"start":(436,630),"settings":(675,868),"quit":(912,1108)}
txt = {"start":(1120,500,1700,575),"settings":(1180,738,1640,810),"quit":(1300,975,1530,1050)}
# check quit text box by probing later; for now erase start+settings in their own crops
BX0,BX1 = 955,1865
def crop_btn(name, vmix):
    y0,y1 = btn[name]; pad=22
    c = a[y0-pad:y1+pad, BX0:BX1].copy()
    tx0,ty0,tx1,ty1 = txt[name]
    c = erase(c, tx0-BX0, ty0-(y0-pad), tx1-BX0, ty1-(y0-pad), tx0-BX0-18, tx1-BX0+18, vmix)
    return c
def with_alpha(c, inner):
    """inner=(x0,y0,x1,y1) box that stays opaque; elsewhere alpha from brightness"""
    lum = c[...,:3].max(axis=2)
    al = np.clip((lum-0.035)/0.05, 0, 1)
    x0,y0,x1,y1 = inner; al[y0:y1, x0:x1] = 1
    h,w = al.shape; fy=np.minimum(np.arange(h),np.arange(h)[::-1])[:,None]; fx=np.minimum(np.arange(w),np.arange(w)[::-1])[None,:]
    m=np.clip(np.minimum(fy,fx)/20.0,0,1); al=al*(m*m*(3-2*m))
    c = c.copy(); c[...,3] = al; return c
cs = crop_btn("start", 0.5); save(with_alpha(cs,(145,44,cs.shape[1]-145,cs.shape[0]-36)), O+r"\T_UI_BtnFocus.png")
cn = crop_btn("settings", 0.3); save(with_alpha(cn,(145,44,cn.shape[1]-145,cn.shape[0]-36)), O+r"\T_UI_BtnIdle.png")
print("btn sizes", cs.shape, cn.shape)

# ---- frame with the three buttons erased
FX0,FX1,FY0,FY1 = 740,2080,190,1350
f = a[FY0:FY1, FX0:FX1].copy()
ex0,ey0,ex1,ey1 = 962-FX0, 425-FY0, 1859-FX0, 1120-FY0
f = erase(f, ex0,ey0,ex1,ey1, ex0-24, ex1+24, 0.0)
lum = f[...,:3].max(axis=2)
al = np.clip((lum-0.16)/0.14, 0, 1)
ix0,iy0,ix1,iy1 = 852-FX0, 340-FY0, 1962-FX0, 1215-FY0
al[iy0:iy1, ix0:ix1] = 1
f[...,3] = al
save(f, O+r"\T_UI_TitleFrame.png"); print("frame", f.shape)

# ---- backdrop: reference with the frame area filled from the surrounding mist
b = a.copy()
b = erase(b, 700,150,2120,1390, 640, 2180, 0.0)
b[...,3]=1
small = down(b,44); small[...,3]=1
save(small, O+r"\_bd_small.png")
im = bpy.data.images.load(O+r"\_bd_small.png"); im.scale(1600,872)
im.filepath_raw = O+r"\T_UI_Backdrop.png"; im.file_format='PNG'; im.save()
