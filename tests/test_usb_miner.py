import runpy
import unittest
from pathlib import Path

miner = runpy.run_path(str(Path(__file__).resolve().parents[1] / "scripts" / "usb-miner.py"))


class MiningTests(unittest.TestCase):
    def test_genesis_hash(self):
        header = bytes.fromhex(
            "01000000" + "00" * 32
            + "3ba3edfd7a7b12b27ac72c3e67768f617fc81bc3888a51323a9fb8aa4b1e5e4a"
            + "29ab5f49ffff001d1dac2b7c"
        )
        digest = miner["sha256d"](header)
        self.assertEqual(digest[::-1].hex(),
                         "000000000019d6689c085ae165831e934ff763ae46a2a6c172b3f1b60a8ce26f")
        self.assertLessEqual(int.from_bytes(digest, "little"),
                             int.from_bytes(miner["share_target"](1), "big"))

    def test_header_encoding(self):
        prev = bytes(range(32))
        job = ["id", prev.hex(), "01", "02", [], "20000000", "1d00ffff", "12345678", True]
        header = miner["make_header"](job, "03", "04")
        self.assertEqual(len(header), 80)
        self.assertEqual(header[:4].hex(), "00000020")
        self.assertEqual(header[4:8], bytes([3, 2, 1, 0]))
        self.assertEqual(header[36:68], miner["sha256d"](bytes.fromhex("01030402")))
        self.assertEqual(header[68:80].hex(), "78563412ffff001d00000000")

    def test_difficulty(self):
        self.assertEqual(int.from_bytes(miner["share_target"](2), "big"), miner["DIFF1"] // 2)
        with self.assertRaises(ValueError):
            miner["share_target"](0)


if __name__ == "__main__":
    unittest.main()
