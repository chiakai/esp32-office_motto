from pathlib import Path
import hashlib, json, unittest
from fontTools.ttLib import TTFont
ROOT=Path(__file__).resolve().parents[1]

class Assets(unittest.TestCase):
    def test_TC_P00_partitions(self):
        end=0x9000
        for raw in (ROOT/'partitions/partitions.csv').read_text().splitlines():
            if not raw or raw.startswith('#'): continue
            name,kind,sub,offset,size,*_=raw.split(',')
            offset,size=int(offset,16),int(size,16)
            self.assertTrue(offset+size <= 0xe000 or offset >= 0x10000, name)
            self.assertGreaterEqual(offset,end)
            self.assertEqual(offset%(0x10000 if kind=='app' else 0x1000),0)
            end=offset+size
            self.assertLessEqual(end,16*1024*1024)
    def test_TC_P00_hashes(self):
        for name,entry in json.loads((ROOT/'dependencies.lock.json').read_text()).items():
            path=ROOT/name
            if name.startswith('.cache/') and not path.exists(): continue
            self.assertEqual(hashlib.sha256(path.read_bytes()).hexdigest(),entry['sha256'],name)
    def test_TC_P01_font_coverage(self):
        f=TTFont(ROOT/'data/fonts/OfficeMottoCJK-Bold.ttf')
        self.assertIn('glyf',f)
        self.assertNotIn('fvar',f)
        sample="DON'T ADVISE ME意見接受態度照舊繁體简体中文，。操作說明單點下一頁雙擊輪播亮度旋轉長按後按鍵互換上頁／離開123"
        cmap=f.getBestCmap()
        missing=[hex(ord(c)) for c in sample if ord(c) not in cmap]
        self.assertEqual(missing,[])
        total=sum(p.stat().st_size for p in (ROOT/'data').rglob('*') if p.is_file())
        self.assertLess(total,12*1024*1024-512*1024)
    def test_TC_P00_default(self):
        cfg=json.loads((ROOT/'data/config/default.json').read_text(encoding='utf-8'))
        self.assertEqual(cfg['pages'][0]['lines'][1]['text'],'意見接受')
        self.assertEqual((ROOT/'data/config/default.json').read_bytes(),(ROOT/'docs/sample.json').read_bytes())
        self.assertEqual(cfg['display'],{'rotation':0,'brightness':90})
        self.assertEqual(cfg['slideshow'],{'enabled':True,'intervalSeconds':5})
        self.assertEqual(len(cfg['pages']),25)
        self.assertEqual(len(cfg['pages'][0]['lines']),3)

if __name__=='__main__': unittest.main(verbosity=2)
