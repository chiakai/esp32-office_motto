"""Copy build outputs with hashes; never flashes a device."""
from pathlib import Path
import hashlib,json,shutil
root=Path(__file__).resolve().parents[1]
version=(root/'include/Version.h').read_text().split('"')[1]
out=root/'artifacts'/version; out.mkdir(parents=True,exist_ok=True)
manifest={'version':version,'hardware_acceptance':'PARTIAL','git_commit':None,'files':{}}
for name in ['firmware.bin','bootloader.bin','partitions.bin','littlefs.bin']:
    source=root/'.pio/build/poc'/name
    shutil.copyfile(source,out/name)
    data=source.read_bytes()
    manifest['files'][name]={'bytes':len(data),'sha256':hashlib.sha256(data).hexdigest()}
sources={}
for folder in ['src','include','scripts','test','partitions','boards','data/web']:
    for path in (root/folder).rglob('*'):
        if path.is_file() and '.build' not in path.parts and '__pycache__' not in path.parts:
            sources[path.relative_to(root).as_posix()]=hashlib.sha256(path.read_bytes()).hexdigest()
for name in ['docs/sample.json','data/config/default.json','platformio.ini','dependencies.lock.json','requirements-dev.txt','lib/FreeType/library.json','lib/FreeType/include/freetype/config/ftmodule.h','lib/FreeType/include/freetype/config/ftoption.h']:
    sources[name]=hashlib.sha256((root/name).read_bytes()).hexdigest()
manifest['source_sha256']=sources
(out/'manifest.json').write_text(json.dumps(manifest,indent=2)+'\n',encoding='utf-8')
print(json.dumps(manifest['files'],indent=2))
