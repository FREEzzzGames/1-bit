#!/usr/bin/env python3
"""Pass a small, fixed, freestanding memory layout to LLVM's Wasm linker."""
import os
import sys
import shutil
args=[]
for a in sys.argv[1:]:
    if 'stack-size=' in a or a.startswith(('--initial-memory=', '--max-memory=', '--initial-heap=')):
        if args and args[-1]=='-z':
            args.pop()
    else:
        args.append(a)
args.extend(['-z', 'stack-size=12288','--export=__heap_base','--initial-memory=65536','--max-memory=65536'])
os.execv(shutil.which('wasm-ld'), ['wasm-ld', *args])
