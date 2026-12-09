"""Compare firmware C++ validator to Stage 2.2 host reference, within storage cap."""
import copy,json,subprocess
from pathlib import Path
from ai_config_reference import validate
root=Path(__file__).resolve().parents[1]
base=json.loads((root/"docs/dev/ai-config-v1.default.json").read_text())
def raw(x,ascii=False):return json.dumps(x,ensure_ascii=ascii,separators=(",",":")).encode()
cases=[raw(base),raw(base)+b"\n",b"{}",b"null",b"\xff",raw(base)+b" x"]
for mode in ("cloud","lan"):
    for fallback in (False,True):
        d=copy.deepcopy(base);d["memory"]=dict(primary=mode,transport="mqtt",target="test_1",contextKiB=4,fallback=fallback)
        if fallback:d["memory"].update(maxInteractions=5,textKiB=4)
        cases.append(raw(d))
        d["memory"]["target"]="invalid/target";cases.append(raw(d))
for group,key,value in [
 ("engine","apiKey","dummy"),("engine","route","undecided"),("engine","model","é"*61),
 ("profile","name","é"*32),("profile","name","é"*33),("profile","name","\x00"),
 ("profile","instructions","línea\n\t😀"),("profile","instructions","\b"),
 ("knowledge","context","x"*2049),("memory","maxInteractions",True),
 ("memory","maxInteractions",5.0),("memory","textKiB",16),
 ("analysis","enabled",True),("analysis","enabled",0)]:
    d=copy.deepcopy(base);d[group][key]=value;cases += [raw(d),raw(d,True)]
cases += [raw(base).replace(b'"schemaVersion":1',b'"schemaVersion":1,"schemaVersion":1'),
          raw(base).replace(b'"provider":',b'"pro\\u0076ider":'),
          raw(base).replace(b'"model":""',b'"model":"\\ud800"'),
          raw(base).replace(b'"model":""',b'"model":"\\uD83D\\uDE00"'),
          raw(base).replace(b'"model":""',b'"model":"\xc0\x80"'),
          raw(base).replace(b'"model":""',b'"model":"\xed\xa0\x80"'),
          raw(base).replace(b'"model":""',b'"model":"\\u0000"'),
          raw(base).replace(b'"schemaVersion":1',b'"schemaVersion":01'),
          raw(base).replace(b'"schemaVersion":1',b'"schemaVersion":1e0')]
d=copy.deepcopy(base);d["profile"]["instructions"]="x"*2048;d["knowledge"]["context"]="y"*2048;cases.append(raw(d))
for i,b in enumerate(cases):
    try:validate(b);expected=len(b)<=4096
    except (ValueError,UnicodeError):expected=False
    actual=subprocess.run(["/tmp/ai_config_validator"],input=b,check=False).returncode==0
    assert actual==expected,f"case {i}: expected {expected}, actual {actual}"
print(f"PASS: {len(cases)} firmware/host validation parity cases including storage cap")
