import os,csv,json,hashlib,zipfile,collections,struct,wave,shutil,re
from pathlib import Path
ROOT=Path('out/FREEzzzSampler'); rows=list(csv.DictReader((ROOT/'Library.tsv').open(),delimiter='\t'))
sources=json.loads((ROOT/'Sources.json').read_text())
byid={r['id']:r for r in rows}
used=set();starter=[];selection=[]
def exact(pack,n):
 for r in rows:
  if r['pack']==pack and r['name']==n and r['path'] not in used:return r
 raise ValueError((pack,n))
def pick(pack,sub='',target=None):
 a=[r for r in rows if r['pack']==pack and (not sub or '/'+sub+'/' in r['path']) and r['path'] not in used]
 if not a:raise ValueError((pack,sub,target))
 if target is not None:
  a.sort(key=lambda r:(abs(int(r['root_midi'])-target) if int(r['root_midi'])>=0 else 999,abs(int(r['hi_vel'])-95) if int(r['hi_vel'])>=0 else 99,int(r['frames'])))
 else:a.sort(key=lambda r:(0 if 'medium' in r['name'].lower() else 1,int(r['frames'])))
 return a[0]
def add(bank,label,r,trigger=None):
 used.add(r['path']);idx=1+sum(x['bank']==bank for x in selection);choke=0
 if bank in ['A','B'] and ('Hat' in r['name'] or 'HAT' in label):choke=1
 if trigger is None:trigger='GATE' if int(r['root_midi'])>=0 and int(r['loop_start'])>=0 else 'ONESHOT'
 selection.append(dict(bank=bank,pad=idx,label=label,path=r['path'],root_midi=r['root_midi'],trigger=trigger,loop_start=r['loop_start'],loop_end_exclusive=r['loop_end_exclusive'],choke_group=choke,gain_q8=192))
for n,label in [('Kick_BD5050','KICK'),('Snare_SD5050','SNAR'),('Clap_CP','CLAP'),('Hat_Closed_CH','CH'),('Hat_Open_OH50','OH'),('Rim_RS','RIM'),('Tom_Low_LT50','TOML'),('Tom_Mid_MT50','TOMM'),('Tom_High_HT50','TOMH'),('Conga_Low_LC50','CNGL'),('Conga_Mid_MC50','CNGM'),('Conga_High_HC50','CNGH'),('Cowbell_CB','COW'),('Maraca_MA','MARA'),('Claves_CL','CLAV'),('Cymbal_CY5050','CYM')]:add('A',label,exact('TR808_Fischer',n))
for n,label in [('Kick_medium','KICK'),('Snare_medium','SNAR'),('Rimshot_medium','RIM'),('Closed_Hat_medium','CH'),('Open_Hat_medium','OH'),('Pedal_Hat_medium','PED'),('Tom_14_medium','TOMH'),('Tom_15_medium','TOMM'),('Tom_18_medium','TOML'),('Floor_Tom_22_medium','FLOOR'),('Crash_medium','CRASH'),('Ride_medium','RIDE'),('Ride_Bell_medium','BELL'),('Kick_Open_medium','KICK2'),('Snare_Edge_medium','EDGE'),('Side_Stick_medium','STICK')]:add('B',label,exact('BigRusty',n))
for sub,label in [('Bongos','BONGO'),('CajonFlamenco','CAJON'),('Castanets','CAST'),('Claves','CLAVE'),('Conga','CONGA'),('Darbuka','DARBU'),('EggShaker','SHAKE'),('HandClap','CLAP'),('HighConga','CONGH'),('LowConga','CONGL'),('Maracas','MARAC'),('MutedConga','MUTE'),('MutedLowConga','MUTEL'),('Tambourine','TAMB')]:add('C',label,pick('WorldPercussion',sub))
add('C','TIMP',pick('Timpani'));add('C','BELL',pick('TubularBells'))
for name,label in [('808_Long_F','808F'),('808_Punchy_C','808C'),('808_Short_G','808G'),('Sub_Bass_C','SUB')]:add('D',label,exact('Phazite',name))
for pack,label in [('LatelyBass','FM'),('SynthBass1','ANLG'),('SynthBass2','DX'),('FingerBassYR','FING'),('PickedBassYR','PICK'),('SynthBassLead','LEAD')]:
 for note in [36,48]:add('D',label+str(note//12-1),pick(pack,target=note))
for pack,label in [('SynthSquare','SQR'),('SynthBassLead','LEAD'),('SynthFifths','FIFTH'),('SynthCalliope','CALL'),('SynthBrass1','BRASS'),('SynthBrass2','DXBR'),('SynthCrystal','CRYST'),('SynthSciFi','SCIFI')]:
 for note in [60,72]:add('E',label[:5]+str(note//12-1),pick(pack,target=note))
for pack,label in [('UprightPianoKW','PIANO'),('PianoFB','HONKY'),('FM-Piano1','FM1'),('FM-Piano2','FM2'),('ChurchOrganEmulation','ORGAN'),('Kalimba','KALIM'),('EGuitarFSBS-clean-bridge-small','GUIT'),('EGuitarFSBS-jazz-bridge-small','JAZZ')]:
 for note in [60,67]:add('F',label[:5]+str(note%12),pick(pack,target=note))
for pack,label in [('SynthStrings1','STR1'),('SynthStrings2','STR2'),('SynthPadChoir','CHOIR'),('SweepPad','SWEEP'),('NewAge','NEW'),('SynthPadBowed','BOWED'),('ConcertHarp','HARP'),('SynthSoundtrack','SOUND')]:
 for note in [48,60]:add('G',label[:5]+str(note//12-1),pick(pack,target=note))
for cat,n,label in [('FX','Whoosh','WHOOSH'),('FX','Impact_Boom','IMPACT'),('FX','Riser_4_Bars_128_BPM','RISER'),('FX','Sweep_Up_1_Bar_128_BPM','UP'),('FX','Sweep_Down_1_Bar_128_BPM','DOWN'),('FX','Cymbal_Swell','SWELL'),('FOLEY','Wood_Knock','WOOD'),('FOLEY','Metal_Hit','METAL'),('FOLEY','Glass_Clink','GLASS'),('LOOPS','Boom_Bap_90_BPM','BB90'),('LOOPS','Trap_140_BPM','TR140'),('LOOPS','House_124_BPM','HS124'),('LOOPS','Breakbeat_108_BPM','BR108'),('LOOPS','Drum_and_Bass_174_BPM','DB174'),('LOOPS','Percussion_110_BPM','PC110'),('LOOPS','Pop_Rock_120_BPM','RK120')]:add('H',label,exact('Phazite',n))
assert collections.Counter(x['bank']for x in selection)==dict.fromkeys('ABCDEFGH',16)
(ROOT/'Kits').mkdir(exist_ok=True)
with (ROOT/'Kits/Factory.tsv').open('w',newline='',encoding='ascii') as f:w=csv.DictWriter(f,fieldnames=list(selection[0]),delimiter='\t',lineterminator='\n');w.writeheader();w.writerows(selection)
for p in ['Projects','Recordings','Exports']:(ROOT/p).mkdir(exist_ok=True)
# source license notices: all original attribution retained when possible, plus references from sources.
lic=ROOT/'Licenses';lic.mkdir(exist_ok=True)
for p in sources['packs']:
 d=lic/p['id'];d.mkdir(exist_ok=True)
 (d/'SOURCE.txt').write_text(f"{p['author']}\nLicense: CC0-1.0\nSource: {p['source']}\nDownload: {p['url']}\nArchive SHA-256: {p['sha256']}\n")
 orig=Path('sources/extracted')/p['id']
 for f in orig.rglob('*'):
  if f.is_file() and (f.name.lower().startswith(('license','licence','readme','credits','copying')) or (p['id']=='Phazite' and f.name=='sources.json')) and f.stat().st_size<1_000_000:
   name=re.sub(r'[^A-Za-z0-9._-]+','_',f.name)
   dest=d/name
   if not dest.exists():shutil.copyfile(f,dest)
(ROOT/'README-RU.txt').write_text("""FREEzzz MONO — библиотека звуков V1
Распакуй папку FREEzzzSampler в корень microSD. Не форматируй карту и не удаляй другие файлы.
Звуки: Samples/КАТЕГОРИЯ/Набор/.../*.wav, RIFF WAVE PCM mono 44100 Hz 16 bit.
Режим BROWSE (клавиша 7) будущей программы MONO будет читать этот каталог.
Kits/Factory.tsv — 8 банков готовых назначений на 16 пэдов: A 808, B акустические ударные, C перкуссия, D басы, E синтезаторы, F клавиши/гитары, G пэды/струнные, H FX и ритмические лупы.
Library.tsv — потоковый индекс, Peaks.bin — 120 пар min/max амплитуд на файл для waveform, Sources.json — происхождение и sha256.
Папки Projects, Recordings, Exports — для будущих проектов, записей и экспорта. Не перемещай Samples, если хочешь сохранить предустановленные пути.
Все исходные наборы опубликованы как CC0. Включены исходные заметки об авторах; лицензии в Licenses/. Никакой коммерческой библиотеки Akai и нет фрагментов известных песен.
Формат проверен на компьютере. Прошивка MONO ещё не собрана, поэтому доступ к библиотеке на физическом устройстве пока не проверен.
""",encoding='utf-8')
(ROOT/'README-DE.txt').write_text("""FREEzzz MONO — Sample-Bibliothek V1
Den Ordner FREEzzzSampler in das Wurzelverzeichnis der microSD entpacken. Keine anderen Dateien löschen oder Karte formatieren.
WAV: PCM, mono, 44100 Hz, 16 Bit. Acht Bank-Presets in Kits/Factory.tsv. Die zukünftige Firmware liest Library.tsv zeilenweise und die Dateien in Samples.
Quellen: Sources.json und Licenses/. CC0-1.0. Das Dateiformat wurde am Computer geprüft; Hardwarebetrieb ist noch nicht geprüft.
""",encoding='utf-8')
(ROOT/'FORMAT.txt').write_text("""MONO SAMPLE SD FORMAT 1
Root /FREEzzzSampler
Index Library.tsv: ASCII, tab delimiter, LF, header row. Read incrementally, not whole into RAM.
path relative to root, valid on FAT. Audio header canonical RIFF PCM fmt=1 mono 44100 16-bit. No dependency on index for browsing; allow recursive WAV browse and user imports. Count frames in file.
root_midi -1 means unknown/unpitched; lo/hi key/vel -1 means unspecified. loop_end_exclusive, loop_start in output 44100 Hz frames, -1 means absent. Loop metadata is informational; do not loop until user selects gate/loop. peak_q15 is max absolute int16; max 32768. Peaks.bin: at peak_offset, 120 consecutive signed int8 min/max pairs. No header. New user samples may not have entries; generate previews on demand. 
Kits/Factory.tsv: bank ASCII A-H, pad 1-16; path relative to root; trigger ONESHOT or GATE; loop bounds in index units; choke_group=0 independent; gain_q8=192 => 0.75 linear. Do not copy all bank samples to RAM. Absolute path /FREEzzzSampler/+path. Names ASCII. 
Do not overwrite existing user projects; do not format SD. 
""",encoding='ascii')
# Validate every byte, all paths and preset refs, all waveform offsets.
assert len(rows)==len(set(r['path'].lower()for r in rows))==1438
assert (ROOT/'Peaks.bin').stat().st_size==len(rows)*240
lookup={r['path']:r for r in rows}
total=0
for i,r in enumerate(rows):
 p=ROOT/r['path']; assert p.stat().st_size==int(r['bytes'])
 with wave.open(str(p),'rb') as w:assert (w.getnchannels(),w.getsampwidth(),w.getframerate(),w.getnframes())==(1,2,44100,int(r['frames'])); assert len(w.readframes(w.getnframes()))==int(r['frames'])*2
 assert int(r['peak_offset'])==i*240
 assert int(r['loop_start'])<0 or 0<=int(r['loop_start'])<int(r['loop_end_exclusive'])<=int(r['frames'])
 total+=p.stat().st_size
for r in selection:assert r['path'] in lookup
# Small starter pack is a separately complete SD subset. Full index overwrites starter index safely when replaced.
def makezip(root, filename, only=None):
 with zipfile.ZipFile(filename,'w',compression=zipfile.ZIP_DEFLATED,compresslevel=5,allowZip64=False) as z:
  paths=sorted(root.rglob('*'))
  for i,p in enumerate(paths):
   name=root.name+'/'+p.relative_to(root).as_posix()
   if p.is_dir():
    if not any(p.iterdir()):z.writestr(name+'/',b'')
   elif p.is_file():z.write(p,name)
 return Path(filename).stat().st_size
full_size=sum(p.stat().st_size for p in ROOT.rglob('*') if p.is_file())
assert full_size < 3_000_000_000
print('VERIFIED',len(rows),'samples',full_size,'bytes',len(selection),'factory pads',flush=True)
# small starter: 16 TR808 sounds, compatible subset header and peaks with recalculated offsets
start=Path('starter/FREEzzzSampler');start.mkdir(parents=True,exist_ok=True)
starterrows=[];pbytes=(ROOT/'Peaks.bin').read_bytes()
for j,s in enumerate(selection[:16]):
 r=dict(lookup[s['path']]); old=int(r['peak_offset']);r['peak_offset']=j*240;r['id']=j+1
 q=start/r['path'];q.parent.mkdir(parents=True,exist_ok=True);shutil.copyfile(ROOT/r['path'],q)
 starterrows.append((r,pbytes[old:old+240]))
with (start/'Library.tsv').open('w',newline='',encoding='ascii') as f:
 w=csv.DictWriter(f,fieldnames=list(rows[0]),delimiter='\t',lineterminator='\n');w.writeheader();w.writerows([r for r,b in starterrows])
(start/'Peaks.bin').write_bytes(b''.join(b for r,b in starterrows))
(start/'Kits').mkdir(exist_ok=True)
with (start/'Kits/Factory.tsv').open('w',newline='',encoding='ascii') as f:
 w=csv.DictWriter(f,fieldnames=list(selection[0]),delimiter='\t',lineterminator='\n');w.writeheader();w.writerows(selection[:16])
(start/'README-RU.txt').write_text('Пробный набор 16 пэдов 808. Распакуй FREEzzzSampler в корень SD. Полная библиотека заменяет этот индекс и добавляет остальные наборы; свои проекты сохрани.\n',encoding='utf-8')
shutil.copyfile(ROOT/'FORMAT.txt',start/'FORMAT.txt')
shutil.copytree(ROOT/'Licenses/TR808_Fischer',start/'Licenses/TR808_Fischer',dirs_exist_ok=True)
for p in ['Projects','Recordings','Exports']:(start/p).mkdir(exist_ok=True)
print('STARTER',makezip(start,'MONO-Starter-808-SD.zip'),flush=True)
print('FULL',makezip(ROOT,'MONO-Sample-Library-SD.zip'),flush=True)
with zipfile.ZipFile('MONO-Sample-Library-SD.zip') as z:
 assert z.testzip() is None
 assert sum(i.filename.lower().endswith('.wav')for i in z.infolist())==1438
print('ZIP verified',flush=True)
