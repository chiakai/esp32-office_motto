"""Fetch pinned upstream sources. Never downloads at firmware runtime."""
from pathlib import Path
import hashlib, io, json, shutil, urllib.request, zipfile

ROOT = Path(__file__).resolve().parents[1]
LOCK = ROOT / 'dependencies.lock.json'
records = {}
locked = json.loads(LOCK.read_text(encoding='utf-8')) if LOCK.exists() else {}

def fetch(url, target):
    data = urllib.request.urlopen(url, timeout=120).read()
    key = str(target.relative_to(ROOT)).replace('\\', '/')
    digest = hashlib.sha256(data).hexdigest()
    if key in locked and locked[key]['sha256'] != digest:
        raise RuntimeError('Upstream checksum changed: ' + key)
    target.parent.mkdir(parents=True, exist_ok=True)
    target.write_bytes(data)
    records[key] = dict(url=url, bytes=len(data), sha256=digest)
    return data

def main():
    ft = 'https://codeload.github.com/freetype/freetype/zip/refs/tags/VER-2-13-3'
    archive = fetch(ft, ROOT / '.cache/freetype-2.13.3.zip')
    with zipfile.ZipFile(io.BytesIO(archive)) as z:
        prefix = z.namelist()[0]
        for name in z.namelist():
            rel = name[len(prefix):]
            if rel.startswith(('src/', 'include/', 'docs/')) and not name.endswith('/'):
                target = ROOT / 'lib/FreeType' / rel
                target.parent.mkdir(parents=True, exist_ok=True)
                target.write_bytes(z.read(name))
    fontbase = 'https://raw.githubusercontent.com/notofonts/noto-cjk/f8d157532fbfaeda587e826d4cd5b21a49186f7c/Sans/'
    fetch(fontbase + 'Variable/TTF/NotoSansCJKtc-VF.ttf', ROOT / '.cache/NotoSansCJKtc-VF.ttf')
    fetch(fontbase + 'LICENSE', ROOT / 'data/fonts/OFL.txt')
    from fontTools.ttLib import TTFont
    from fontTools.varLib.instancer import instantiateVariableFont
    font = TTFont(ROOT / '.cache/NotoSansCJKtc-VF.ttf', recalcTimestamp=False)
    font = instantiateVariableFont(font, {'wght': 700}, inplace=True)
    output = ROOT / '.cache/NotoSansCJKtc-Bold.ttf'
    font.save(output)
    from subset_font import main as subset_font
    subset_font()
    output = ROOT / 'data/fonts/OfficeMottoCJK-Bold.ttf'
    records['data/fonts/OfficeMottoCJK-Bold.ttf'] = dict(bytes=output.stat().st_size, sha256=hashlib.sha256(output.read_bytes()).hexdigest(), transform='fonttools 4.61.1 wght=700; approved ranges in scripts/subset_font.py')
    key = 'data/fonts/OfficeMottoCJK-Bold.ttf'
    if key in locked and records[key]['sha256'] != locked[key]['sha256']:
        raise RuntimeError('Generated font checksum differs; retain lock and review tool/version changes')
    base = 'https://raw.githubusercontent.com/Xinyuan-LilyGO/T-Display-S3/1cc41eb1c76b2f3215130a3dd64e7138ce00b482/'
    for rel in ['boards/lilygo-t-display-s3.json', 'examples/tft/pin_config.h', 'examples/tft/tft.ino', 'lib/TFT_eSPI/User_Setups/Setup206_LilyGo_T_Display_S3.h', 'LICENSE']:
        fetch(base + rel, ROOT / 'docs/upstream' / rel)
    shutil.copyfile(ROOT / 'docs/upstream/boards/lilygo-t-display-s3.json', ROOT / 'boards/lilygo-t-display-s3.json')
    LOCK.write_text(json.dumps(records, indent=2) + '\n', encoding='utf-8')
    from configure_freetype import configure
    configure()
    print(json.dumps(records, indent=2))

if __name__ == '__main__':
    (ROOT / 'boards').mkdir(exist_ok=True)
    main()
