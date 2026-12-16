"""Refresh the local illustrated review and verify the script against the compiled-in subtitle text."""
import csv
import html
import re
from pathlib import Path

root = Path(__file__).resolve().parent
esc = html.escape


def rows(filename):
    with (root / filename).open(encoding="utf-8-sig", newline="") as source:
        data = list(csv.DictReader(source))
    assert all(None not in row and all(row.values()) for row in data), filename
    assert len({row["ID"] for row in data}) == len(data), filename
    return data


lines = rows("Lines.csv")
assets = rows("Assets.csv")
code = (root.parents[1] / "Source/Nagara/World/NagaraRouteSubsystem.cpp").read_text(encoding="utf-8")
runtime = re.findall(r'QueueForestLine\(TEXT\("(\w+)"\), NSLOCTEXT\("ForestDraft", "(\w+)", "([^"]+)"\), ([0-9.]+)f(, true)?\)', code)
assert runtime and all(key == translation for key, translation, *_ in runtime)
assert {key: (text, float(sec), "Bridge worker" if worker else "Warrior")
        for key, _, text, sec, worker in runtime} == {
            row["ID"]: (row["Line"], float(row["Seconds"]), row["Speaker"])
            for row in lines if row["Status"] == "Preview"}

page = ['''<!doctype html><html lang="en"><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>NAGARA • Leave room for one more</title>
<style>
:root{color-scheme:dark;--gold:#e7c692;--ink:#f1ebdd;--muted:#afc4b5;--rule:#384941}
*{box-sizing:border-box}body{margin:0;color:var(--ink);background:#101b18;font:17px/1.65 "Segoe UI",sans-serif}
nav{display:flex;gap:1.6em;align-items:center;justify-content:center;background:#0b1512;padding:17px;flex-wrap:wrap}
nav a,small,button{font:600 12px/1.4 "Segoe UI",sans-serif;letter-spacing:1.8px;text-transform:uppercase}
a,small,strong{color:var(--gold)}nav a{text-decoration:none}a:hover{text-decoration:underline}
header{background:linear-gradient(90deg,#081612ee,#08161236),url(References/Bridge.png) center 55%/cover;
padding:10vw 8vw 7vw;min-height:470px}h1,h2,blockquote{font-family:Georgia,serif;font-weight:400}
h1{font-size:clamp(48px,7vw,98px);line-height:1.02;letter-spacing:-.04em;margin:24px 0}
header p{max-width:37em;font-size:19px;text-shadow:0 1px 3px #000}
main{max-width:1180px;margin:auto;padding:48px 5vw}p,blockquote{max-width:780px;margin:1.3em auto}
h2{border-top:1px solid var(--rule);padding:36px 0 0;margin:72px auto 24px;font-size:clamp(32px,4vw,54px);line-height:1.1}
img{display:block;width:100%;height:auto}figure{margin:36px 0}figcaption,.note{font-size:14px;color:var(--muted);margin:8px 0}
blockquote{font-size:clamp(22px,3vw,33px);line-height:1.38;border-left:2px solid var(--gold);padding:0 0 0 22px}
.table{overflow:auto}table{width:100%;border-collapse:collapse;font-size:15px;min-width:680px}
td,th{text-align:left;vertical-align:top;border-bottom:1px solid var(--rule);padding:14px 10px}
th,td:first-child{color:var(--gold)}td:first-child{white-space:nowrap}article{border-bottom:1px solid var(--rule);padding:24px 0}
article p{margin:6px 0}article blockquote{margin:18px 0}button{background:transparent;color:var(--ink);border:1px solid var(--rule);padding:10px;cursor:pointer}
button[aria-pressed=true]{background:var(--gold);color:#10241d}
@media print{body,header,nav{background:white!important;color:black}small,th,td:first-child,.note,strong,figcaption,a{color:#284b37}
nav,button{display:none}header{min-height:auto}header p{text-shadow:none}figure,article,tr{break-inside:avoid}h2{break-after:avoid}.table{overflow:visible}table{min-width:0;font-size:10pt}}
</style><nav><a href="#story">World 01</a><a href="#scenes">Scenes</a><a href="#record">Voice script</a>
<a href="#assets">Production list</a><a href="Review.md">Review log</a></nav>
<header id="story"><small>NAGARA &nbsp; / &nbsp; The Forgotten Yuga &nbsp; · &nbsp; Story proposal</small>
<h1>Leave room<br>for one more</h1><p>A crossing, a rescue and a question about who gets a say in rebuilding the city.</p></header>
<main><small>15 December 2026 &nbsp; / &nbsp; World 1 &nbsp; · &nbsp; Six in-game references</small>''']


def prose(text):
    s = esc(text)
    s = re.sub(r'\*\*(.+?)\*\*', r'<strong>\1</strong>', s)
    return re.sub(r'\[([^\]]+)\]\(([^)]+)\)', r'<a href="\2">\1</a>', s)


def grid(headers, body):
    page.append('<div class="table"><table><thead><tr>' + ''.join('<th>'+esc(k)+'</th>' for k in headers) + '</tr></thead><tbody>')
    for row in body:
        page.append('<tr>' + ''.join('<td>'+esc(cell)+'</td>' for cell in row) + '</tr>')
    page.append('</tbody></table></div>')


plan = (root / 'Plan.md').read_text(encoding='utf-8')
for link in re.findall(r'\]\(([^)]+)\)', plan):
    assert (root / link).exists(), link
for line in plan.splitlines()[5:]:
    if not line.strip():
        continue
    if line.startswith('## '):
        if line.startswith('## 01'):
            page.append('<div id="scenes"></div>')
        page.append('<h2>'+esc(line[3:])+'</h2>')
    elif line.startswith('!['):
        caption, src = re.match(r'!\[(.*?)\]\((.*?)\)', line).groups()
        page.append(f'<figure><a href="{src}"><img loading="lazy" alt="{esc(caption)}" src="{src}"></a><figcaption>{esc(caption)} · Before integration</figcaption></figure>')
    elif line.startswith('|'):
        if line.startswith('| Order'):
            grid(['Order','Deliverable','Acceptance'], [[cell.strip() for cell in r.strip('|').split('|')]
                 for r in plan.splitlines() if re.match(r'\| \d',r)])
    else:
        page.append('<p>'+prose(line)+'</p>')

page.append('<h2 id="record">Voice script</h2><p class="note">Subtitle timings in seconds. All performances await recording. <a href="Lines.csv">Open cue sheet</a></p>')
for category in ['All','Preview','Proposed']:
    page.append(f'<button aria-pressed="{str(category=="All").lower()}" value="{category}">{category}</button> ')
for row in lines:
    r = {k:esc(v) for k,v in row.items()}
    page.append(f'''<article data-set="{r["Status"]}"><small>{r["ID"]} &nbsp; · &nbsp; {r["Speaker"]} &nbsp; / &nbsp; {r["Seconds"]} s &nbsp; / &nbsp; {r["Status"]}</small>
    <p>{r["Cue"]}</p><blockquote>“{r["Line"]}”</blockquote><p class="note">{r["Direction"]} &nbsp; / &nbsp; {r["Sound or action"]}</p></article>''')
page.append('<h2 id="assets">Production list</h2><a href="Assets.csv">Open full asset register</a>')
keys = ['ID','Priority','Status','Deliverable','Acceptance']
grid(keys, [[row[k] for k in keys] for row in assets])
page.append('''</main><script>
for(const b of document.querySelectorAll('button')) b.onclick=()=>{
 for(const item of document.querySelectorAll('article')) item.hidden=b.value!=='All'&&item.dataset.set!==b.value;
 for(const other of document.querySelectorAll('button'))other.setAttribute('aria-pressed',String(other===b));
}</script></html>''')
(root / 'World1.html').write_text('\n'.join(page),encoding='utf-8')
print(len(runtime), "subtitle cues checked,", len(lines), "written lines,", len(assets), "assets")
