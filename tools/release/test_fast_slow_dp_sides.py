from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import unittest


ROOT = Path(__file__).resolve().parents[2]
HARNESS = Path(__file__).with_name("test_fast_slow_dp_sides.c")


class FastSlowDpSidesTest(unittest.TestCase):
    def test_dp_notice_ownership_and_counter_aggregation(self):
        compiler = shutil.which("cc") or shutil.which("gcc") or shutil.which("clang")
        if not compiler:
            self.skipTest("A C compiler is unavailable")

        with tempfile.TemporaryDirectory(prefix="megamix-fast-slow-") as directory:
            executable = Path(directory) / "test-fast-slow-dp-sides"
            command = [
                compiler,
                "-std=gnu11",
                "-O2",
                "-ffunction-sections",
                "-fdata-sections",
            ]
            if sys.platform == "darwin":
                command.append("-Wl,-dead_strip")
            else:
                command.append("-Wl,--gc-sections")
            command.extend([str(HARNESS), "-o", str(executable)])
            subprocess.run(command, cwd=ROOT, check=True, capture_output=True, text=True)
            result = subprocess.run(
                [str(executable)], cwd=ROOT, check=True, capture_output=True, text=True
            )

        self.assertIn("DP Type A/B/C", result.stdout)
        self.assertIn("PASS", result.stdout)


if __name__ == "__main__":
    unittest.main()
