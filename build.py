"""Build only the open renderer and its mathematical colour table."""
import os, subprocess, shutil
from pathlib import Path
from palette import cube

def compile_renderer():
    zig=os.environ.get('ZIG','zig')
    out=Path('build')
    out.mkdir(exist_ok=True)
    for name in ['ink.bin','camp17.bin','local_tiles.bin']:
        file=out/name
        if file.is_symlink() or file.exists() and file.stat().st_size > (1048576 if name=='local_tiles.bin' else 0):
            raise ValueError('Use a clean build directory')
    (out/'ink.bin').write_bytes(b'')
    (out/'camp17.bin').write_bytes(b'')
    lut=cube()
    assert len(lut)==1048576
    (out/'local_tiles.bin').write_bytes(lut)
    subprocess.run([zig,'cc','-target','aarch64-linux-gnu.2.28','-I'+os.environ['GLES_INCLUDE'],
        '-O2','-fPIC','-shared','-Wall','-Werror','-Wno-unused-function','-Wno-unused-variable',
        '-Wno-unused-but-set-variable','-s','src/lab.c','-o','build/render.so','-ldl','-lm'],check=True)
if __name__=='__main__':
    os.chdir(Path(__file__).resolve().parent)
    compile_renderer()
