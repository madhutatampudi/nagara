"""Assert on the -NagaraHeroQA log: python hero_qa_check.py <log>. Exit 1 on any failure."""
import re, sys
rows = []
for l in open(sys.argv[1], encoding="utf-8", errors="ignore"):
    m = re.search(r"NAGARA_HEROQA t=([\d.]+) speed=(\d+) montage=(\S+) section=(\S+) footL=([-\d.]+) footR=([-\d.]+) handL=([-\d.]+) handR=([-\d.]+) pelvisDrift=([\d.]+)", l)
    if m:
        g = m.groups(); rows.append((float(g[0]), int(g[1]), g[2], *map(float, g[4:9])))
run = [r for r in rows if r[1] >= 300 and r[0] < 6]
res = []
def chk(n, ok, d):
    res.append(ok); print("PASS " if ok else "FAIL ", n, d)
chk("log rows present", len(rows) >= 30, len(rows))
chk("running samples >= 8", len(run) >= 8, len(run))
if run:
    sw = lambda i: max(r[i] for r in run) - min(r[i] for r in run)
    chk("feet swing >= 40 cm", sw(3) >= 40 and sw(4) >= 40, "L %.0f R %.0f" % (sw(3), sw(4)))
    chk("hands swing >= 30 cm", sw(5) >= 30 and sw(6) >= 30, "L %.0f R %.0f" % (sw(5), sw(6)))
    chk("pelvis stays over capsule <= 40 cm", max(r[7] for r in run) <= 40, "worst %.0f" % max(r[7] for r in run))
mons = {r[2] for r in rows}
chk("light-attack montage plays", any("Combo" in m for m in mons), sorted(mons))
chk("heavy-attack montage plays", any("Charged" in m for m in mons), "")
print("OVERALL", "PASS" if all(res) else "FAIL")
sys.exit(0 if all(res) else 1)
