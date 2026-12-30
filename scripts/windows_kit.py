#!/usr/bin/env python3
"""Transfer the current editor assets and C++ project to a Windows build host."""
from hashlib import sha256
from pathlib import Path
import re
import tempfile
from zipfile import ZIP_DEFLATED, ZipFile

ROOT = Path(__file__).resolve().parents[1]
DIST = ROOT / "dist"
FILES = (
    "BuildWindows.cmd", "WINDOWS.md", "LICENSE",
    "scripts/BuildWindows.ps1", "scripts/PackageWindows.ps1",
    "release/Windows/Compatibility.cmd", "release/Windows/PLAY.txt",
    "release/TERMS.txt", "release/Credits.md", "unreal/LUCID.uproject",
    "unreal/Build/Windows/Application.ico",
)
CONTENT = ("BayCity_04", "DistrictFleet", "EastMarket", "Pedestrians",
           "Skies", "Southbank", "Splash", "Survey")

def inputs():
    for file in FILES:
        yield ROOT / file
    for folder, suffixes in [
        ("Source", {".cpp", ".cs", ".inl", ".h"}),
        ("Config", {".ini"}),
        *((f"Content/{item}", {".umap", ".uasset", ".ubulk", ".uexp", ".bin", ".bmp", ".jpg"})
          for item in CONTENT)
    ]:
        base = ROOT / "unreal" / folder
        if not base.is_dir():
            raise ValueError(f"Missing directory {base}")
        for path in sorted(base.rglob("*")):
            if path.is_file() and path.suffix.lower() in suffixes:
                yield path

def build():
    version = re.search(r"^ProjectVersion=(\d+\.\d+\.\d+)$",
                        (ROOT / "unreal/Config/DefaultGame.ini").read_text(), re.M)[1]
    name = f"LUCID-Bay-City-{version}-Windows-BuildKit"
    DIST.mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory(dir=DIST) as work:
        path = Path(work) / (name + ".zip")
        keys = set()
        with ZipFile(path, "w", ZIP_DEFLATED, compresslevel=5) as archive:
            for part in inputs():
                rel = part.relative_to(ROOT).as_posix()
                if not part.is_file() or part.resolve() != part or not part.stat().st_size:
                    raise ValueError(f"Missing or invalid input {rel}")
                if (rel.casefold() in keys or re.search(r'[<>:"\\|?*]', rel)
                    or any(p.endswith((".", " ")) or re.fullmatch(
                        r"CON|PRN|AUX|NUL|COM\d|LPT\d", p.split(".")[0], re.I) for p in rel.split("/"))):
                    raise ValueError(f"Invalid Windows path {rel}")
                keys.add(rel.casefold())
                archive.write(part, "BayCity/" + rel)
        with ZipFile(path) as archive:
            bad = archive.testzip()
            if bad:
                raise ValueError(f"ZIP check failed for {bad}")
            for item in ("unreal/Content/BayCity_04/EastMarket.umap", "unreal/Source/LUCID/Survey.cpp",
                         "unreal/Source/LUCID.Target.cs", "unreal/Source/LUCIDEditor.Target.cs",
                         "unreal/Content/Survey/Residents.bin", "unreal/Content/Splash/Splash.bmp",
                         *(f"unreal/Content/Survey/Guide/{i}.jpg" for i in range(7))):
                archive.getinfo("BayCity/" + item)
        digest = sha256()
        with path.open("rb") as f:
            for chunk in iter(lambda: f.read(1024*1024), b""):
                digest.update(chunk)
        check = path.with_suffix(".zip.sha256")
        check.write_text(f"{digest.hexdigest()}  {path.name}\n")
        path.replace(DIST / path.name)
        check.replace(DIST / check.name)
        print(f"{name} verified, {len(keys)} project files, {len(CONTENT)} active content folders.")

if __name__ == "__main__":
    build()
