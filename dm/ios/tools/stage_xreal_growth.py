"""Stage the local guide in an isolated iOS probe that uses the runtime catalog."""
import hashlib
from pathlib import Path
import sys
from tempfile import TemporaryDirectory

DM = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(DM / "tools"))
import growth_shell


def stage(generated, table):
    header = (generated / "catalog.h").read_text()
    if 'dm_growth_catalog_runtime.h' not in header:
        return
    catalog = generated / "catalog.json"
    _, payload = growth_shell.encoded(catalog)
    digest = hashlib.sha256(payload.encode()).hexdigest()
    if f'#define GG_CATALOG_HASH "{digest}"' not in header.splitlines():
        raise ValueError("Growth catalog and runtime stub differ. Regenerate both before building.")
    previous = table.read_bytes() if table.exists() else b""
    keep = b"".join(row for row in previous.splitlines(True) if not row.startswith(b"GROWTH\t"))
    if keep and not keep.endswith(b"\n"):
        keep += b"\n"
    # Work only on the copied bundle, preserving other tables and the source assets.
    with TemporaryDirectory(dir=table.parent) as temp:
        staged = Path(temp) / table.name
        staged.write_bytes(keep)
        growth_shell.data(catalog, staged)
        if staged.read_bytes() != previous:
            staged.replace(table)


if __name__ == "__main__":
    stage(DM / "growth/generated", Path(sys.argv[1]))
