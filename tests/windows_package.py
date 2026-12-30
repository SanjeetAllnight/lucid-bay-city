"""Exercise the Windows packaging code using a temporary, non-executable UAT fixture."""
from pathlib import Path
import hashlib
import subprocess
import sys
import tempfile
import zipfile

ROOT = Path(__file__).resolve().parents[1]
pwsh = sys.argv[1] if len(sys.argv) > 1 else "pwsh"

with tempfile.TemporaryDirectory(prefix="Bay City staging ") as tmp:
    base = Path(tmp)
    stage = base / "Windows"
    engine = base / "Engine"
    def put(path, content="fixture"):
        path.parent.mkdir(exist_ok=True, parents=True)
        path.write_text(content, encoding="utf8")
    put(engine / "Source/ThirdParty/Licenses/NOTICES.txt")
    put(stage / "LUCID.exe")
    put(stage / "LUCID/Binaries/Win64/LUCID-Win64-Shipping.exe")
    put(stage / "Engine/Extras/Redist/en-us/vc_redist.x64.exe")
    for name in ["global.utoc","global.ucas","LUCID-Windows.pak","LUCID-Windows.ucas","LUCID-Windows.utoc"]:
        put(stage / "LUCID/Content/Paks" / name)
    manifest = stage / "Manifest_UFSFiles_Win64.txt"
    items = ["BayCity_04/EastMarket.umap","Survey/Residents.bin","Survey/depths.bin","Survey/shelters.bin",
             *(f"Survey/Guide/{i}.jpg" for i in range(7))]
    def build(expect=""):
        result = subprocess.run([pwsh, "-NoProfile", "-File", str(ROOT/"scripts/PackageWindows.ps1"),
                                 "-Stage", str(stage), "-Engine", str(engine), "-Output", str(base/"output")],
                                text=True, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
        if expect:
            assert result.returncode and expect in result.stdout, result.stdout
        else:
            assert result.returncode == 0, result.stdout
    def cook(entries):
        put(manifest, "".join("LUCID\\Content\\" + p.replace("/","\\") + "\tstamp\r\n" for p in entries))
    cook(items[:-1])
    build("Cook missed")
    cook(items + ["Developers/profile"])
    build("Unwanted cook data")
    cook(items)
    build()
    archive, = (base / "output").glob("*.zip")
    assert hashlib.sha256(archive.read_bytes()).hexdigest() == Path(str(archive)+".sha256").read_text().split()[0]
    with zipfile.ZipFile(archive) as z:
        assert z.testzip() is None
        names = [entry.split("/",1)[-1] for entry in z.namelist()]
        for expected in ["LUCID.exe","Compatibility.cmd","PLAY.txt","Notices/UnrealThirdParty.zip",
                         "Notices/LUCID-LICENSE.txt","LUCID/Content/Splash/Splash.bmp"]:
            assert expected in names, expected
        assert not any("Manifest_" in entry for entry in names)
        assert b"Linux" not in z.read(archive.stem+"/Notices/Credits.md")
    build("Use a new output folder")
    print("Windows archive fixture passed. Missing assets, privacy filter, contents, digest and overwrite guard checked.")
