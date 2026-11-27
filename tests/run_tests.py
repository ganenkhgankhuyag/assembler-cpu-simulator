"""Run selected original assembler and multiprocess simulator fixtures."""
from pathlib import Path
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]

def run(args, data=None):
    return subprocess.run(args, cwd=ROOT, input=data, capture_output=True,
                          timeout=5).stdout

def normalize(data):
    return data.replace(b"\r\n", b"\n")

def main():
    failures = 0
    total = 0
    generated = []
    try:
        for case in sorted((ROOT / "tests/assembler").glob("testcase*.txt")):
            expected = case.with_name(case.name.replace("testcase", "testans"))
            actual = run(["./assembler", str(case.relative_to(ROOT))])
            ok = normalize(actual) == normalize(expected.read_bytes())
            print(f"{'PASS' if ok else 'FAIL'} assembler/{case.stem}")
            failures += not ok
            total += 1
        sim = ROOT / "tests/sim"
        for source in sorted(sim.glob("*.lc")):
            result = subprocess.run(["./assembler", str(source.relative_to(ROOT))],
                                    cwd=ROOT, capture_output=True, check=True, timeout=5)
            dest = source.with_suffix(".bin")
            if dest.exists():
                raise FileExistsError(f"Remove or move existing generated file: {dest}")
            dest.write_bytes(bytes.fromhex(result.stdout.decode()))
            generated.append(dest)
        for case in sorted(sim.glob("*.in")):
            config = ["12", "1", "1"] if case.stem in ("t6", "t8") else ["16", "4", "2"]
            actual = normalize(run(["./simulator", *config], case.read_bytes()))
            expected = normalize(case.with_suffix(".out").read_bytes())
            # t8's original expected output ends with a newline; the prompt does not.
            if case.stem == "t8":
                actual = actual.removesuffix(b"\n")
                expected = expected.removesuffix(b"\n")
            ok = actual == expected
            print(f"{'PASS' if ok else 'FAIL'} simulator/{case.stem}")
            failures += not ok
            total += 1
    finally:
        for path in generated:
            path.unlink(missing_ok=True)
    print(f"Passed: {total - failures}/{total}")
    return int(failures != 0)

if __name__ == "__main__":
    sys.exit(main())
