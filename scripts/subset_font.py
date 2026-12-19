"""Approved coverage policy; retain all mapped codepoints in these ranges."""
from pathlib import Path
import hashlib, json, urllib.request
from fontTools.ttLib import TTFont
from fontTools import subset
ROOT=Path(__file__).resolve().parents[1]
RANGES=[(0x20,0x7e),(0xa0,0x24f),(0x2000,0x206f),(0x3000,0x303f),(0x3100,0x312f),(0x31a0,0x31bf),(0x3400,0x4dbf),(0x4e00,0x9fff),(0xff00,0xffef)]
def main():
    source=ROOT/'.cache/NotoSansCJKtc-Bold.ttf'
    font=TTFont(source,recalcTimestamp=False)
    original=set(font.getBestCmap())
    requested={cp for lo,hi in RANGES for cp in range(lo,hi+1)}
    options=subset.Options()
    # No locale substitution/shaping in the product's codepoint renderer.
    options.layout_features=[]
    options.name_IDs=['*']; options.name_legacy=True; options.name_languages=['*']
    sub=subset.Subsetter(options=options); sub.populate(unicodes=requested); sub.subset(font)
    # Explicit derivative family name, retaining original license/copyright records.
    for id,value in [(1,'Office Motto CJK'),(2,'Bold'),(3,'OfficeMottoCJK-Bold-2.004'),(4,'Office Motto CJK Bold'),(6,'OfficeMottoCJK-Bold')]:
        font['name'].setName(value,id,3,1,0x409)
    target=ROOT/'data/fonts/OfficeMottoCJK-Bold.ttf'; font.save(target)
    actual=set(font.getBestCmap())
    assert actual==original & requested
    report={'source':'Noto Sans CJK TC 2.004, static wght=700','source_commit':'f8d157532fbfaeda587e826d4cd5b21a49186f7c','ranges':[f'U+{lo:04X}..U+{hi:04X}' for lo,hi in RANGES], 'mapped_codepoints':len(actual),'requested_but_absent':[f'U+{cp:04X}' for cp in sorted(requested-original)],'bytes':target.stat().st_size,'sha256':hashlib.sha256(target.read_bytes()).hexdigest(),'policy':'No layout feature substitution; keep all source cmap entries in approved ranges. Missing glyphs rejected.'}
    (ROOT/'docs/FONT_COVERAGE.json').write_text(json.dumps(report,indent=2)+'\n',encoding='utf-8')
    print('subset bytes',target.stat().st_size,'codepoints',len(actual))
if __name__=='__main__': main()
