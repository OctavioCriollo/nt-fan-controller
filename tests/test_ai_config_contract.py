import copy
import json
import unittest
from pathlib import Path
from ai_config_reference import validate, MAX_BYTES, SCHEMA
from jsonschema import Draft202012Validator
ROOT = Path(__file__).resolve().parents[1]
BASE = json.loads((ROOT / "docs/dev/ai-config-v1.default.json").read_text())

def raw(d):
    return json.dumps(d, ensure_ascii=False, separators=(",",":")).encode()

class Contract(unittest.TestCase):
    def test_schema_and_defaults(self):
        Draft202012Validator.check_schema(SCHEMA)
        self.assertEqual(validate(raw(BASE)), BASE)
        self.assertEqual(BASE["engine"]["route"], "direct")
    def test_remote_and_fallback(self):
        for mode in ("cloud","lan"):
            for fallback in (True,False):
                d = copy.deepcopy(BASE)
                d["memory"] = dict(primary=mode, transport="mqtt", target="memory-test", contextKiB=4, fallback=fallback)
                if fallback: d["memory"].update(maxInteractions=5,textKiB=4)
                self.assertEqual(validate(raw(d)), d)
    def test_reject(self):
        for group, field, val in [
            ("engine","apiKey","placeholder"), ("engine","route","unknown"),
            ("profile","name","é"*33), ("profile","language","xx"),
            ("memory","maxInteractions",6), ("memory","textKiB",16),
            ("memory","endpoint","https://example.invalid"), ("analysis","enabled",True),
            ("knowledge","context","x"*2049), ("profile","name","bad\x00"),
            ("memory","maxInteractions",True), ("memory","maxInteractions",5.0)
        ]:
            with self.subTest(group=group,field=field):
                d=copy.deepcopy(BASE);d[group][field]=val
                with self.assertRaises(ValueError): validate(raw(d))
    def test_invalid_envelopes(self):
        for value in [b'{"schemaVersion":1,"schemaVersion":1}', b'\xff', b'NaN', b'{}', b' '* (MAX_BYTES+1)]:
            with self.assertRaises(ValueError): validate(value)
    def test_memory_exclusivity(self):
        d=copy.deepcopy(BASE);d["memory"]={"primary":"cloud","transport":"mqtt","target":"a","contextKiB":4,"fallback":False,"textKiB":4}
        with self.assertRaises(ValueError):validate(raw(d))
    def test_multiline(self):
        d=copy.deepcopy(BASE);d["profile"]["instructions"]="line1\nline2\ttext"
        self.assertEqual(validate(raw(d)),d)

if __name__ == "__main__": unittest.main()
