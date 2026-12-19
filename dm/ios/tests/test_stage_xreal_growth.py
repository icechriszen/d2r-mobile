"""Exercise the local display-test packager using only synthetic guide data."""
import json
from pathlib import Path
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from stage_xreal_growth import growth_shell, stage


class StageCatalog(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        self.table = self.root / "derived.tsv"
        self.header = self.root / "catalog.h"
        self.catalog = self.root / "catalog.json"
        data = dict.fromkeys(("skills", "items", "routes", "recipes", "sources", "gems", "levelActs"), [])
        data.update(schema=1, game="3.3.94012", routes=["example"] * 500)
        self.catalog.write_text(json.dumps(data))
        growth_shell.stub(self.catalog, self.header)

    def test_create_update_preserve_and_repeat(self):
        stage(self.root, self.table)
        expected = self.table.read_bytes()
        self.assertGreater(expected.count(b"GROWTH\t"), 1)
        self.table.write_bytes(b"GROWTH\t0\told\nOTHER\tkeep")
        stage(self.root, self.table)
        stage(self.root, self.table)
        self.assertEqual(self.table.read_bytes(), b"OTHER\tkeep\n" + expected)

    def test_incompatible_table_aborts_without_replacement(self):
        self.table.write_bytes(b"OTHER\tkeep\n")
        self.catalog.write_text(self.catalog.read_text().replace("example", "different"))
        with self.assertRaises(ValueError):
            stage(self.root, self.table)
        self.assertEqual(self.table.read_bytes(), b"OTHER\tkeep\n")

    def test_embedded_build_needs_no_table(self):
        self.header.write_text("/* embedded catalog */")
        self.catalog.unlink()
        stage(self.root, self.table)
        self.assertFalse(self.table.exists())


if __name__ == "__main__":
    unittest.main()
