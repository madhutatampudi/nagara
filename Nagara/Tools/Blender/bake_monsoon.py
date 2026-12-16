"""CUDA spectral gravity wave bake. Run once on a PyTorch GPU host. No game data required."""
import torch as t, math, hashlib, struct, zlib, pathlib
t.manual_seed(816)
t.set_default_device('cuda')
# Periodic stream travelling over the skin. Quantise dispersion frequencies to
# integer harmonics of the loop, so both height and slope join at the seam.
n=1024
k=t.fft.fftfreq(n,d=4/n)*math.tau
y,x=t.meshgrid(k,k,indexing='ij')
r=(x*x+y*y).sqrt().clamp_min(1.e-4)
freq=(t.sqrt(9.81*r*t.tanh(.48*r)) * 1.65/math.tau).round().clamp(1,12)
a=t.randn(n,n,dtype=t.complex64)*(0.21+((.8*x+.6*y)/r)**4)*t.exp(-12/r-(r/100)**2)/r**1.82
a[0,0]=0
frames=[]
for f in range(64):
    phase=math.tau*f/64
    wave=a*t.exp(-1j*(freq*phase))
    slopex,slopey,crest=t.fft.ifft2(t.stack([1j*x*wave,1j*y*wave,r*wave])).real
    sx,sy,cz=[q/q.std() for q in (slopex,slopey,crest)]
    foam=t.sigmoid((cz+0.31*(sx*sx+sy*sy)-2.1)*3.7)
    field=t.stack([sx*.169+.5,sy*.169+.5,foam]).clamp(0,1)
    frames.append(t.nn.functional.avg_pool2d(field,4))
atlas=t.stack(frames).view(8,8,3,256,256).permute(0,3,1,4,2).reshape(2048,2048,3)
assert t.isfinite(atlas).all() and atlas.std()>.16
buf=(atlas*255).round().byte().cpu().numpy()
def chunk(tag,v):
    return struct.pack('>I',len(v))+tag+v+struct.pack('>I',zlib.crc32(tag+v))
data=b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>2I5B',2048,2048,8,2,0,0,0))+chunk(b'IDAT',zlib.compress(b''.join(b'\0'+row.tobytes() for row in buf)))+chunk(b'IEND',b'')
pathlib.Path('T_W1_Torrent.png').write_bytes(data)
print(t.cuda.get_device_name(),len(frames),hashlib.sha256(data).hexdigest())
