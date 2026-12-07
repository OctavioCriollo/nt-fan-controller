"""Host reference validator, not firmware implementation. No I/O to NVS or network."""
import json
from pathlib import Path
from jsonschema import Draft202012Validator
ROOT = Path(__file__).resolve().parents[1]
SCHEMA = json.loads((ROOT / "docs/dev/ai-config-v1.schema.json").read_text(encoding="utf-8"))
VALIDATOR = Draft202012Validator(SCHEMA)
MAX_BYTES = 12 * 1024
TEXT_LIMITS = {("engine","model"):120, ("profile","name"):64, ("profile","objectives"):1024, ("profile","instructions"):2048, ("knowledge","equipment"):1024, ("knowledge","context"):2048, ("memory","target"):64}
MULTILINE = {("profile","objectives"),("profile","instructions"),("knowledge","equipment"),("knowledge","context")}

def reject_duplicate(pairs):
    result = {}
    for k, v in pairs:
        if k in result:
            raise ValueError("duplicate key")
        result[k] = v
    return result

def reject_number(_):
    raise ValueError("non-integer number")

def validate(raw: bytes):
    if len(raw) > MAX_BYTES:
        raise ValueError("payload limit")
    # Bounded input, strict UTF-8, no duplicate properties, no NaN/float.
    try:
        data = json.loads(raw.decode("utf-8"), object_pairs_hook=reject_duplicate,
                          parse_constant=reject_number, parse_float=reject_number)
    except (UnicodeError, RecursionError) as e:
        raise ValueError("invalid encoding or nesting") from e
    # Never echo potentially private configuration in a validation error.
    if not VALIDATOR.is_valid(data):
        raise ValueError("schema mismatch")
    for (group, field), cap in TEXT_LIMITS.items():
        if field not in data[group]:
            continue
        text = data[group][field]
        try:
            encoded = text.encode("utf-8")
        except UnicodeError as e:
            raise ValueError("invalid string encoding") from e
        if len(encoded) > cap:
            raise ValueError("field byte limit")
        if any((ord(ch) < 32 and not ((group, field) in MULTILINE and ch in "\t\n\r")) or ord(ch) == 127 for ch in text):
            raise ValueError("control character")
    # Enforce type of literal booleans explicitly; Python bool is int subclass.
    if type(data["schemaVersion"]) is not int or type(data["analysis"]["enabled"]) is not bool:
        raise ValueError("type mismatch")
    return data
