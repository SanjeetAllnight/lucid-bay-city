#!/usr/bin/env python3
"""Checks on an assembled, unplayed Bay City Linux player folder."""
from pathlib import Path
import mmap
import os
import subprocess
import sys
import tarfile

def require(condition, reason):
    if not condition:
        raise SystemExit(reason)

def verify(root):
    stage = Path(Path("build/ue/release/last-stage").read_text().strip())
    manifest = (stage / "Manifest_UFSFiles_Linux.txt").read_text(encoding="utf-8-sig")
    content = {row.split("\t")[0] for row in manifest.splitlines()}
    for item in ["depths.bin", "shelters.bin", "Residents.bin",
                 *(f"Guide/{i}.jpg" for i in range(7))]:
        require("LUCID/Content/Survey/" + item in content, "Missing city data: " + item)
    require("LUCID/Content/BayCity_04/EastMarket.umap" in content, "Wrong default map")
    for name in content:
        if name.startswith("LUCID/"):
            require(not name.startswith(("LUCID/Saved/", "LUCID/Source/", "LUCID/Tools/",
                                         "LUCID/Content/Developers/")), "Unwanted game data " + name)
    exe = root / "LUCID/Binaries/Linux/LUCID-Linux-Shipping"
    require(os.access(exe, os.X_OK), "Missing executable")
    for item in ("BayCity.sh", "BayCity.svg", "InstallShortcut.sh", "PLAY.txt", "TERMS.txt",
                 "Notices/NOTICES.txt", "Notices/LUCID-LICENSE.txt", "Notices/Credits.md",
                 "LUCID/Content/Splash/Splash.bmp", "LUCID/Content/Splash/Icon.bmp",
                 "Engine/Binaries/ThirdParty/Vulkan/Linux/libvulkan.so",
                 "Engine/Content/Renderer/TessellationTable.bin", "Engine/Config/StagedBuild_LUCID.ini"):
        require((root/item).is_file(), "Missing " + item)
    for script in ("BayCity.sh", "InstallShortcut.sh"):
        subprocess.run(["bash", "-n", root/script], check=True)
    subprocess.run([root/"BayCity.sh", "--help"], check=True, stdout=subprocess.DEVNULL)
    with tarfile.open(root/"Notices/UnrealThirdParty.tar.gz") as notices:
        for item in notices:
            require(not item.name.startswith("/") and ".." not in Path(item.name).parts and
                    (item.isdir() or item.isfile()), "Unsafe license path " + item.name)
    home = str(Path.home())
    locations = {home, str(Path.cwd())}
    signatures = [s.encode(enc) for s in locations if len(s)>4 for enc in ("utf8","utf-16-le")]
    count = 0
    for path in root.rglob("*"):
        require(not path.is_symlink(), "Link in release " + str(path))
        if path.is_dir():
            require(path.name not in {"Saved","Intermediate","Source","DerivedDataCache"},
                    "Development files found " + str(path))
            continue
        require(path.is_file() and path.stat().st_size, "Empty or missing file " + str(path))
        require(not path.name.endswith((".debug",".sym",".log",".core",".dmp",".pdb",".py",".cpp")),
                "Debug data " + str(path))
        with path.open("rb") as stream, mmap.mmap(stream.fileno(), 0, access=mmap.ACCESS_READ) as data:
            for sig in signatures:
                require(data.find(sig) == -1, "Build path present in " + str(path))
        count += 1
    print(f"Verified {count} player files, all seven guide images and the cooked city map.")

if __name__ == "__main__":
    verify(Path(sys.argv[1]).resolve())
