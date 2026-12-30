"""Stable DP1 records from binary readers. Caller owns the input."""
import hashlib
import re


def stamp(source, dataset: str, step: str, parent: str = "-") -> str:
    if any(not re.fullmatch(r"[a-zA-Z0-9_.-]{1,64}", x) for x in (dataset, step)):
        raise ValueError("invalid label")
    if parent != "-" and not re.fullmatch("[0-9a-f]{64}", parent):
        raise ValueError("invalid parent")
    digest = hashlib.sha256()
    size = rows = 0
    terminated = True
    while True:
        data = source.read(32768)
        if not isinstance(data, bytes) or len(data) > 32768:
            raise TypeError("expected a blocking binary reader")
        if not data:
            break
        size += len(data)
        if size >= 2**61:
            raise ValueError("input too large")
        rows += data.count(b"\n")
        terminated = data.endswith(b"\n")
        digest.update(data)
    rows += not terminated
    return f"DP1\t{dataset}\t{step}\t{parent}\t{size}\t{rows}\t{digest.hexdigest()}\n"
