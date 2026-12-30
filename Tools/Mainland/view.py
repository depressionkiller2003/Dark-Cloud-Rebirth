from plan import *
import csv
spec=json.loads((out/'Mainland.json').read_text())
for road,(_,_,pts) in zip(spec['roads'],routes):
 road['line']=[[int(x),int(y)] for x,y,h in path(pts,36) if all(math.hypot(x-u,y-v)>diam/2 for u,v,z,diam in sites.values())]
ht="""<!doctype html><html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">
<title>Rebirth • Mainland development map</title><style>
*{box-sizing:border-box}body{margin:0;background:#101e1e;color:#faf0dd;font:16px/1.42 'Segoe UI',sans-serif}main{margin:auto;display:grid;grid-template-columns:minmax(0,1fr) minmax(390px,30%);max-width:1720px;min-height:100vh}figure{position:relative;align-self:start;position:sticky;top:0;width:100%;max-width:100vh;aspect-ratio:1;margin:auto}img,svg{width:100%;height:100%;display:block}svg{position:absolute;inset:0;pointer-events:none}aside{padding:28px;background:#162827;border-left:1px solid #82754d}small,h2{font:600 12px/1.5 'Segoe UI';letter-spacing:2px;color:#e7bc72}h1{font:38px Georgia;margin:6px 0 12px}h2{margin:20px 0 6px}button{font:inherit;color:inherit;background:transparent;text-align:left;border:1px solid #4e6259;border-radius:4px;display:block;width:100%;padding:9px 10px;cursor:pointer;margin-bottom:6px}button:hover,button.active{border-color:#edbf6c;background:#293d33}button b{font-size:15px}button span{float:right;color:#f0ce8c;font-size:15px}button em{display:block;font:14px 'Segoe UI';color:#c0d1c8}p{color:#c7d3c9;margin:6px 0;font-size:15px}a{color:#f1ca87}input{accent-color:#f1ca87;width:100%}strong{color:#fff0cd}table{width:100%;border-collapse:collapse;font-size:15px}td{padding:5px 0;border-bottom:1px solid #3a4f49}td:last-child{text-align:right;color:#f0ce8c}#pin{fill:#fff;stroke:#123c37;stroke-width:19}#track{fill:none;stroke:#ffef83;stroke-width:43;stroke-linecap:round}#line{fill:none;stroke:#b35928;stroke-width:14;stroke-dasharray:24 22}footer{margin-top:18px;font-size:14px}@media(max-width:950px){main{display:block}figure{position:relative;max-width:none}aside{padding:20px}}
</style><main><figure><img src="Mainland.png" alt="A road loop links Norune Village in the southwest, Matataki Village in the north, Queens on the east coast and Muska Lacka in the southeast. A planned boat route leads from Queens to an island offshore."><svg viewBox="0 0 8000 8000"><polyline id="track"/><polyline id="line"/><circle r="49" id="pin" visibility="hidden"/></svg></figure>
<aside><small>DARK CLOUD REBIRTH &nbsp; / &nbsp; DEVELOPMENT MAP</small><h1>The mainland</h1><p>The map spans 8 × 8 km including water. Each village has fixed road entrances so players can rebuild it in their own way.</p>
<h2>TRAVEL BETWEEN ENTRANCES</h2><p>Choose a route to trace it on the map.</p><div id="roads"></div>
<label for="speed">Speed &nbsp; <strong id="readout"></strong></label><input type="range" id="speed" min="1" max="10" step=".1" value="5.5"><p id="total"></p>
<h2>BUILDING AREAS &nbsp; / &nbsp; DIAMETER</h2><table id="areas"></table>
<h2>OTHER CONNECTIONS</h2>
<p>Three bridges and a southern pass connect the four villages. Short side paths lead to dungeon doors, each opening into a separate level.</p>
<p>A boat from Queens could take players to the island offshore. The planned route to Yellow Drops starts near Muska Lacka.</p>
<footer><a href="Mainland.png" target="_blank">Full resolution map</a> &nbsp; · &nbsp; <a href="Mainland.json">Coordinates</a></footer>
<p>Planning view. Terrain colours, water and routes indicate future work. Times exclude travel inside villages.</p>
</aside></main><script>
const data=MAPDATA, $=id=>document.getElementById(id), speeds=$('speed');
let active=-1;
function render(){
const speed=+speeds.value;let total=0;
$('readout').textContent=speed.toFixed(1)+' m/s';
data.roads.forEach((r,i)=>{let el=$('r'+i);el.className=i===active?'active':'';
el.setAttribute('aria-pressed',i===active?'true':'false');
let s=Math.round(r.outside_m/speed);total+=r.outside_m;
el.innerHTML='<span>'+Math.floor(s/60)+'m '+String(s%60).padStart(2,'0')+'s</span><b>'+r.from+' → '+r.to+'</b><em>'+r.outside_m.toLocaleString('en-GB')+' m · '+['across the western bridge','through the forest','across the estuary','through the southern pass'][i]+'</em>'});
$('total').textContent=(total/1000).toFixed(2)+' km on the four roads · '+Math.round(total/speed/60)+' min moving';
const pts=data.roads[active]?.line||[];
for(let key of ['track','line'])$(key).setAttribute('points',pts.map(p=>p.join(',')).join(' '));
$('pin').setAttribute('visibility',pts.length?'visible':'hidden');
if(pts.length){$('pin').setAttribute('cx',pts[0][0]);$('pin').setAttribute('cy',pts[0][1])}
}
data.roads.forEach((r,i)=>{let el=document.createElement('button');el.id='r'+i;el.onclick=()=>{active=active===i?-1:i;render()};$('roads').appendChild(el)});
Object.entries(data.sites).forEach(([k,v])=>{let row=$('areas').insertRow();row.insertCell().textContent=['Norune','Matataki'].includes(k)?k+' Village':k;row.insertCell().textContent=v.diameter_m+' m'});
speeds.oninput=render;render();
</script></html>"""
(out/'Development.html').write_text(ht.replace('MAPDATA',json.dumps(spec)),encoding='utf8')
(out/'Atlas.html').write_bytes(Path(__file__).with_name('opening.html').read_bytes())
ref=root/'BuildLogs/NoruneChecks/index.json'
if ref.exists() and not (out/'Norune art review.csv').exists():
 assets=json.loads(ref.read_text(encoding='utf-8-sig'));seen=set()
 with (out/'Norune art review.csv').open('w',encoding='utf-8-sig',newline='') as f:
  wr=csv.writer(f);wr.writerow(['Reference','Group','DCFM screenshot','Review phase','Decision','Status'])
  for bucket,names in assets.items():
   for i,n in enumerate(names):
    if n in seen:continue
    seen.add(n)
    phase=next((j+1 for j,g in enumerate(['Sky Distant','Scene Texture Village','Interior Inside','Cast Events Skin','Festival Home Props Sequence','Ruin After','Aux Other Extra']) if bucket in g.split()),7)
    wr.writerow([n,bucket,f'../Norune - DCFM screenshots/Screens/{bucket}{i:03d}.jpg',phase,'','Awaiting review'])
