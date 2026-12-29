from pathlib import Path
import struct,hashlib,json,sys
D=Path(sys.argv[1])
raw=(D/'places.bin').read_bytes();assert len(raw)%64==0
N=64;grid=[[] for _ in range(N*N)]
for k in range(0,len(raw),64):
 r=raw[k:k+64];x,y,rank=struct.unpack_from('<iiB',r);assert 0<=x<524288 and 0<=y<524288
 grid[(y//8192)*N+x//8192].append(r)
with (D/'place_grid.idx').open('wb') as i,(D/'place_grid.bin').open('wb') as b:
 n=0
 for a in grid:
  i.write(struct.pack('<II',n,len(a)))
  for v in a:b.write(v);n+=1
(D/'README.txt').write_text('FREEzzz Maps BW / Cardputer ADV\nOpenStreetMap data © OpenStreetMap contributors, ODbL 1.0.\nhttps://www.openstreetmap.org/copyright\nSource: Geofabrik Baden-Württemberg 2026-12-27.\nhttps://download.geofabrik.de/europe/germany/baden-wuerttemberg.html\nDerived binary map and routing indexes.\nNot live navigation. Route estimates only; observe road signs and restrictions.\nCopy this FREEzzzMaps folder to the root of microSD.\n')
m={'source':'https://download.geofabrik.de/europe/germany/baden-wuerttemberg-261227.osm.pbf','source_sha256':'678d4486c84f984213d7c721dd06ab4717952ccf2032568d28e4f689b5d707e7','format':1,'license':'ODbL 1.0, © OpenStreetMap contributors','files':{}}
for p in sorted(D.glob('*')):
 if p.is_file() and p.name!='manifest.json':m['files'][p.name]={'bytes':p.stat().st_size,'sha256':hashlib.file_digest(p.open('rb'),'sha256').hexdigest()}
(D/'manifest.json').write_text(json.dumps(m,indent=2))
