import os,ctypes as C,ctypes.util,json,hashlib,sys
from pathlib import Path,PurePosixPath
from concurrent.futures import ThreadPoolExecutor
L=C.CDLL(ctypes.util.find_library('archive'))
def bind(n,restype,argtypes):f=getattr(L,n);f.restype=restype;f.argtypes=argtypes;return f
ptr=C.c_void_p;strp=C.c_char_p
new=bind('archive_read_new',ptr,[]);af=bind('archive_read_support_filter_all',C.c_int,[ptr]);fmt=bind('archive_read_support_format_all',C.c_int,[ptr]);openf=bind('archive_read_open_filename',C.c_int,[ptr,strp,C.c_size_t]);nh=bind('archive_read_next_header',C.c_int,[ptr,C.POINTER(ptr)]);path=bind('archive_entry_pathname',strp,[ptr]);size=bind('archive_entry_size',C.c_int64,[ptr]);ft=bind('archive_entry_filetype',C.c_uint,[ptr]);data=bind('archive_read_data',C.c_ssize_t,[ptr,ptr,C.c_size_t]);skip=bind('archive_read_data_skip',C.c_int,[ptr]);free=bind('archive_read_free',C.c_int,[ptr]);err=bind('archive_error_string',strp,[ptr])
def extract(pack):
 src=pack['archive'];root=Path('sources/extracted')/pack['id'];root.mkdir(parents=True,exist_ok=True)
 a=new();af(a);fmt(a)
 if openf(a,os.fsencode(src),1024*64)!=0:raise RuntimeError(src,err(a))
 e=ptr();buf=C.create_string_buffer(1024*1024);n=0;total=0
 try:
  while True:
   r=nh(a,C.byref(e))
   if r==1:break
   if r<0:raise RuntimeError(src,err(a))
   name=path(e).decode('utf-8','replace').replace('\\','/');p=PurePosixPath(name)
   if p.is_absolute() or '..' in p.parts or ft(e)!=0o100000 or size(e)>250_000_000:skip(a);continue
   if p.suffix.lower() not in ['.wav','.wave','.flac','.aif','.aiff','.sfz','.txt','.md','.json'] or '/__MACOSX/' in '/'+name or p.name.startswith('._'):skip(a);continue
   dest=root.joinpath(*p.parts);dest.parent.mkdir(parents=True,exist_ok=True)
   with open(dest,'wb') as f:
    while True:
     rc=data(a,buf,len(buf))
     if rc==0:break
     if rc<0:raise RuntimeError(src,err(a))
     f.write(buf.raw[:rc])
   if p.suffix.lower() in ['.wav','.wave','.flac','.aif','.aiff']:n+=1;total+=dest.stat().st_size
 finally:free(a)
 print('EXTRACT',pack['id'],n,total,flush=True)
 return n,total
if __name__=='__main__':
 packs=json.loads(Path('downloaded.json').read_text())
 with ThreadPoolExecutor(max_workers=4) as ex: list(ex.map(extract,packs))
