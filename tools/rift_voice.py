"""Recreate the original RIFT announcer stingers using the standard US RMS Flite voice in FFmpeg."""
from pathlib import Path
import array
import subprocess
import base64

names = ['Round one', 'Round two', 'Round three', 'Final round', 'Fight!', 'Knock out!',
         'Victory!', 'Defeat', 'Rift strike!', 'Overdrive!', 'Champion!', 'Sudden death!']
out = ['#pragma once','namespace rift {','struct Phrase { int samples; const char *code; };','constexpr Phrase speech[] = {']
for word in names:
    stream = 'flite=text=' + word + ':voice=rms'
    filters = ('silenceremove=start_periods=1:start_threshold=-48dB,areverse,'
               'silenceremove=start_periods=1:start_threshold=-48dB,areverse,'
               'asetrate=13700,aresample=8500,highpass=f=60,lowpass=f=3900,'
               'aecho=0.8:0.65:60|108:0.29|0.17')
    wav = subprocess.check_output(['ffmpeg','-nostdin','-v','error','-f','lavfi','-i',stream,
                                   '-af',filters,'-ar','8500','-f','s16le','-'])
    samples = array.array('h', wav)
    print(word, len(samples))
    assert 1800<len(samples)<=10900
    gain=15500/max(map(abs,samples))
    # Four-bit adaptive differential PCM, decoded once into a bank when the cue starts.
    last,delta=0,64
    raw=bytearray()
    for i,x in enumerate(samples):
        diff=x*gain-last
        k=min(7,int(abs(diff)/delta))
        q=k|(8 if diff<0 else 0)
        if i%2==0:raw.append(q)
        else:raw[-1]|=q<<4
        last=max(-24000,min(24000,last+(-1 if q&8 else 1)*((2*k+1)*delta//2)))
        delta=max(12,min(4600,(delta*[210,220,236,255,300,370,480,610][k])>>8))
    data=base64.b64encode(raw).decode('ascii')
    out.append('  {%d, // %s'%(len(samples),word))
    out += ['    "'+data[i:i+112]+'"' for i in range(0,len(data),112)]
    out.append('  },')
out+=['};','} // namespace rift']
Path('firmware/Rift/Speech.h').write_text('\n'.join(out)+'\n')
