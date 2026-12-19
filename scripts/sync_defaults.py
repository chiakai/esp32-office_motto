"""Generate the factory image input from the checked-in sample before PlatformIO builds."""
import json
from pathlib import Path

def sync(root):
    source = (root / "docs/sample.json").read_bytes()
    if len(source) > 65536:
        raise ValueError("Factory JSON exceeds 64 KiB")
    def check(pairs):
        obj = dict(pairs)
        if len(obj) != len(pairs) or any(k.lower() == "password" for k in obj):
            raise ValueError("Duplicate key or password in factory JSON")
        return obj
    json.loads(source.decode("utf-8"), object_pairs_hook=check)
    target = root / "data/config/default.json"
    target.parent.mkdir(parents=True, exist_ok=True)
    if not target.exists() or target.read_bytes() != source:
        target.write_bytes(source)

if "Import" in globals():
    Import("env")
    sync(Path(env.subst("$PROJECT_DIR")))
elif __name__ == "__main__":
    sync(Path(__file__).resolve().parents[1])
