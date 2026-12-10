"""NAGARA - raider blade offset from the -NagaraBladeMeasure log: offset = inverse(raider hand_r) * hero blade frame, per sample, as a UE
FRotator (pitch, yaw, roll) and the angle between the two samples. Usage: python blade_offset_from_log.py <log>  (2026-12-10)"""
import re, sys, math
q = {}
for line in open(sys.argv[1], errors="ignore"):
    m = re.search(r"NAGARA_MEASURE (\w+) k=(\d) q=(\S+) (\S+) (\S+) (\S+)", line)
    if m: q[(m.group(1), int(m.group(2)))] = tuple(float(m.group(i)) for i in range(3, 7))
def mul(a, b):
    ax, ay, az, aw = a; bx, by, bz, bw = b
    return (aw*bx+ax*bw+ay*bz-az*by, aw*by-ax*bz+ay*bw+az*bx, aw*bz+ax*by-ay*bx+az*bw, aw*bw-ax*bx-ay*by-az*bz)
inv = lambda a: (-a[0], -a[1], -a[2], a[3])
def rot(a):
    x, y, z, w = a
    t = z*x - w*y
    pitch = math.degrees(math.asin(max(-1, min(1, 2*t))))
    yaw = math.degrees(math.atan2(2*(w*z+x*y), 1-2*(y*y+z*z)))
    roll = math.degrees(math.atan2(-2*(w*x+y*z), 1-2*(x*x+y*y)))
    return pitch, yaw, roll
off = {}
for k in (0, 1):
    if ("raiderHand", k) in q and ("heroBlade", k) in q:
        off[k] = mul(inv(q[("raiderHand", k)]), q[("heroBlade", k)])
        print("k=%d offset quat %s  FRotator(P=%.1f, Y=%.1f, R=%.1f)" % (k, tuple(round(c, 4) for c in off[k]), *rot(off[k])))
        if ("heroHand", k) in q:
            hh = mul(inv(q[("heroHand", k)]), q[("heroBlade", k)])
            print("   hero blade relative to hero hand: FRotator(P=%.1f, Y=%.1f, R=%.1f)" % rot(hh))
if 0 in off and 1 in off:
    d = mul(inv(off[0]), off[1]); print("frames differ by %.1f deg" % (2*math.degrees(math.acos(min(1, abs(d[3]))))))
