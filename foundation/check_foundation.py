#!/usr/bin/env python3
"""Validate a locally provisioned Thor foundation and write a relocatable GCC wrapper.
Vendor packages must be obtained and installed independently under their own licenses.
"""
import argparse,hashlib,json,os,shlex,subprocess
from pathlib import Path
p=argparse.ArgumentParser()
p.add_argument('--runtime',required=True,type=Path)
p.add_argument('--deps',required=True,type=Path)
p.add_argument('--wrapper',required=True,type=Path)
a=p.parse_args();r=a.runtime.resolve();d=a.deps.resolve();w=a.wrapper.absolute()
assert os.name=='posix','Thor Linux only'
g=r/'toolchains/gcc13/usr';cuda=r/'cuda13/toolkit'
files=[g/'bin/aarch64-linux-gnu-g++-13',cuda/'bin/nvcc',r/'cuda13/compat/libcuda.so.1',r/'cuda13/rt/lib/libcudart.so.13',r/'cuda13/cublas/lib/libcublas.so.13',r/'cuda13/cublas/lib/libcublasLt.so.13',r/'cudnn/lib/libcudnn.so.9',d/'cmake/data/bin/cmake',d/'ninja-1.13.2.data/scripts/ninja']
for f in files:assert f.is_file(),f
for f in (g/'include/c++/13',g/'include/aarch64-linux-gnu/c++/13',g/'include/aarch64-linux-gnu',g/'include',g/'lib/gcc/aarch64-linux-gnu/13',g/'lib/aarch64-linux-gnu',r/'cuda13/toolkit/include',d/'cudnn-frontend/include',r/'python/common',r/'link-libs'):assert f.is_dir(),f
metadata=json.loads((Path(__file__).parent/'cublas-headers-source.json').read_text())
for x in metadata['headers']:
 f=r/'cuda13/cublas/include'/x['name'];assert f.is_file() and hashlib.sha256(f.read_bytes()).hexdigest()==x['sha256'],f
for name,target in {'libcublas.so':'cuda13/cublas/lib/libcublas.so.13','libcublasLt.so':'cuda13/cublas/lib/libcublasLt.so.13','libcudart.so':'cuda13/rt/lib/libcudart.so.13','libcuda.so':'cuda13/compat/libcuda.so.1','libnvrtc.so':'cuda13/toolkit/lib/libnvrtc.so.13'}.items():assert (r/'link-libs'/name).resolve()==(r/target).resolve(),name
assert not w.exists() and not w.is_symlink(),'Use a new wrapper path; never overwrite an installed compiler'
w.parent.mkdir(parents=True,exist_ok=True)
q=shlex.quote
cmd=[str(g/'bin/aarch64-linux-gnu-g++-13'),'-B'+str(g/'lib/gcc/aarch64-linux-gnu/13')+'/','-B'+str(g/'bin')+'/','-B'+str(g/'lib/aarch64-linux-gnu')+'/']
for f in ('include/c++/13','include/aarch64-linux-gnu/c++/13','include/aarch64-linux-gnu','include'):cmd+=['-isystem',str(g/f)]
cmd+=['-L'+str(g/'lib/aarch64-linux-gnu')]
script='#!/bin/sh\nexport LD_LIBRARY_PATH='+q(str(g/'lib/aarch64-linux-gnu'))+':${LD_LIBRARY_PATH:-}\nexec '+shlex.join(cmd)+' "$@"\n'
with w.open('x',encoding='utf-8') as f:f.write(script)
w.chmod(0o755)
for name,cmd in [('GCC',[str(w),'--version']),('CUDA',[str(cuda/'bin/nvcc'),'--version'])]:
 out=subprocess.check_output(cmd,text=True,timeout=30);print(name,out.strip().splitlines()[0])
print('Foundation preflight passed; wrapper:',w)
