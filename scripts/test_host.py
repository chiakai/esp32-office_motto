"""Compile production rendering code and the same FreeType C units for Windows host."""
from pathlib import Path
import json, os, subprocess, sys
ROOT=Path(__file__).resolve().parents[1]
os.chdir(ROOT)
build=ROOT/'test/.build'; build.mkdir(parents=True,exist_ok=True)
env=os.environ.copy(); env['ZIG_GLOBAL_CACHE_DIR']=str(build/'zig-cache'); env['ZIG_LOCAL_CACHE_DIR']=str(build/'zig-local')
zig=Path(sys.executable).parent.parent/'Lib/site-packages/ziglang/zig.exe'
flags=['-Iinclude','-Ilib/FreeType/include','-I.pio/libdeps/poc/ArduinoJson/src','-DFT2_BUILD_LIBRARY','-O1','-UNDEBUG']
manifest=json.loads((ROOT/'lib/FreeType/library.json').read_text())
objects=[]
for item in manifest['build']['srcFilter'][1:]:
    source=ROOT/'lib/FreeType/src'/item[2:-1]; obj=build/(source.stem+'.o'); objects.append(str(obj))
    subprocess.run([str(zig),'cc',*flags,'-c',str(source),'-o',str(obj)],env=env,check=True)
# Compile the production dispatcher against host doubles without linking the ESP-IDF transport.
source=(ROOT/'src/WebServerManager.cpp').read_text(encoding='utf8')
(build/'web_route.inc').write_text(source[source.index('int WebServerManager::route('):],encoding='utf8')
exe=build/'host_tests.exe'
subprocess.run([str(zig),'c++',*flags,'-std=c++17','test/host_tests.cpp','src/FontManager.cpp','src/TextLayoutEngine.cpp',*objects,'-o',str(exe)],env=env,check=True)
subprocess.run([str(exe)],env=env,check=True)
