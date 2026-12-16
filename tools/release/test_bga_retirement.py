"""Exercise completed-exit BGA retirement with synthetic 32-bit pointers."""
from pathlib import Path
import platform
import subprocess
import sys
import tempfile
import unittest


class BgaRetirementTest(unittest.TestCase):
    @unittest.skipUnless(
        sys.platform == "linux" and platform.machine() == "x86_64",
        "the freestanding fixture uses the Linux i386 syscall ABI",
    )
    def test_completed_exit_ownership(self):
        source = Path(__file__).resolve().parents[2] / "ci" / "test_bga_retirement.c"
        with tempfile.TemporaryDirectory() as temp:
            program = Path(temp) / "test-bga-retirement"
            subprocess.run(
                [
                    "gcc", "-m32", "-Os", "-ffreestanding", "-fno-builtin",
                    "-fno-pie", "-no-pie", "-nostdlib", "-static",
                    "-ffunction-sections", "-Wl,--gc-sections", str(source),
                    "-o", str(program),
                ],
                check=True,
            )
            subprocess.run([str(program)], check=True)
