from pathlib import Path
import subprocess as sp, os, hashlib
d=Path('build').resolve()
d.mkdir(exist_ok=True)

zig=os.getenv('ZIG','zig')
def part(s,x,y):return s[s.index(x):s.index(y,s.index(x))]
def build(tag,folder):
 a=(folder/'src/lab.c').read_text()
 b=(folder/'src/specialize.h').read_text()
 if tag=="baseline":
  b=b.replace("fast24=cache_ok","fast24=0 && cache_ok")
 src=part(a,'typedef struct { U type, synced;', 'static inline int reuse_uniform')
 src+=part(b,'typedef struct { I src,dst;', 'static char *sources')
 src+=part(b,'static int upload_needed','static U restore_program')
 src+='\nstatic void sync24test(U p,U f,Copy *c){\n U mask19=1u<<f;\n'
 src+=part(b,' split_draws++;split_generic+=extend;', 'static void split_end').replace(' split_draws++;split_generic+=extend;','').replace('Slot s=c->map[i];','visited++; Slot s=c->map[i];')
 mapping=part(b,'        if((U)src<64)c->index24' if 'index24' in b else '        c->map[c->count++]','\n    }\n }')
 dst=d/(tag+'.c')
 dst.write_text(Path('tests/slots.c').read_text().replace('// GENERATED',src).replace('// MAP',mapping))
 sp.run([zig,'cc',str(dst),'-O2','-o',str(d/(tag+'.exe'))],check=True)
for name,folder in [('baseline',Path('.')),('candidate',Path('.'))]:
 build(name,folder)
def run(tag):
 r=sp.run([str(d/(tag+'.exe')),str(d/(tag+'.trace'))],capture_output=True,text=True)
 print(tag,r.stdout,r.stderr,flush=True)
 r.check_returncode()
 return r.stdout
log=''
for name in ['baseline','candidate']:
 log+=name+' '+run(name)
x=(d/'baseline.trace').read_bytes()
assert len(x)>100000 and x==(d/'candidate.trace').read_bytes()
log+='IDENTICAL '+str(len(x))+' bytes '+hashlib.sha256(x).hexdigest()
print(log.splitlines()[-1])
