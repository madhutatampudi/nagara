import bpy, numpy as np
def load(path):
    im = bpy.data.images.load(path); w,h = im.size
    a = np.empty(w*h*4, dtype=np.float32); im.pixels.foreach_get(a)
    a = a.reshape(h,w,4)[::-1]          # row 0 = top
    bpy.data.images.remove(im); return a.copy()
def save(a, path):
    a = np.ascontiguousarray(a[::-1]).astype(np.float32); h,w,_ = a.shape
    im = bpy.data.images.new("o", w, h, alpha=True); im.pixels.foreach_set(a.reshape(-1))
    im.filepath_raw = path; im.file_format = 'PNG'; im.save(); bpy.data.images.remove(im)
def down(a, w):
    h = int(a.shape[0]*w/a.shape[1]); ys = (np.arange(h)*a.shape[0]/h).astype(int); xs=(np.arange(w)*a.shape[1]/w).astype(int)
    return a[ys][:,xs]
