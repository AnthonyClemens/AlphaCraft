"""Pre-commit check: only the free asset set (romfs/free-assets.sha256) may be committed under romfs."""
import hashlib
import subprocess
import sys

CHECKED = ("romfs/textures/", "romfs/sounds/", "romfs/licenses/")
MANIFEST = "romfs/free-assets.sha256"


def git(*args) -> bytes:
    return subprocess.run(["git", *args], check=True, capture_output=True).stdout


def main() -> int:
    staged = git("diff", "--cached", "--name-only", "--diff-filter=ACMR", "-z").decode().split("\0")
    staged = [p for p in staged if p]

    problems = [f"{p}: archives aren't committed (texture packs and game assets belong outside the repo)"
                for p in staged if p.lower().endswith(".zip")]

    to_check = [p for p in staged if p.startswith(CHECKED)]
    if to_check:
        try:
            manifest = git("show", f":{MANIFEST}").decode()
        except subprocess.CalledProcessError:
            manifest = open(MANIFEST, encoding="utf-8").read()
        allowed = {}
        for line in manifest.splitlines():
            digest, _, path = line.partition("  ")
            allowed[path] = digest
        for p in to_check:
            digest = hashlib.sha256(git("show", f":{p}")).hexdigest()
            if allowed.get(p) != digest:
                problems.append(f"{p}: not the free VoxeLibre version")

    if problems:
        print("Commit blocked: non-free assets staged.\n")
        for line in problems:
            print("  " + line)
        print("\nRun  python tools/texport/voxelibre.py <VoxeLibre checkout>  then stage romfs again.")
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
