"""Pack only the three files a player needs for the PSP release."""
from hashlib import sha256
from pathlib import Path
from zipfile import ZIP_DEFLATED, ZipFile, ZipInfo

root = Path(__file__).resolve().parent
game = (root / "EBOOT.PBP").read_bytes()
if not game.startswith(b"\x00PBP"):
    raise SystemExit("Build EBOOT.PBP with make first.")

notices = ["WORD ORBIT 4.0  /  THIRD-PARTY NOTICES",
           "Word lists include entries from ENABLE by Alan Beale and M. Cooper.\n"
           "https://github.com/dolph/dictionary/blob/master/enable1.txt"]
for name, path in [("Inter", "assets/OFL.txt"), ("PSPSDK", "licenses/PSPSDK.txt"),
                   ("Newlib", "licenses/Newlib.txt")]:
    notices.append(name + "\n" + "-" * len(name) + "\n" +
                   (root / path).read_text(encoding="utf-8").strip())

def windows_text(s):
    return (s.strip() + "\n").replace("\n", "\r\n").encode("utf-8")

files = {
    "INSTALL.txt": windows_text((root / "INSTALL.txt").read_text(encoding="utf-8")),
    "PSP/GAME/WORDORBIT/EBOOT.PBP": game,
    "NOTICES.txt": windows_text("\n\n".join(notices)),
}
target = root / "dist" / "Word-Orbit-4.0-PSP.zip"
target.parent.mkdir(exist_ok=True)
with ZipFile(target, "w") as archive:
    for name, data in files.items():
        entry = ZipInfo(name, date_time=(2026, 12, 29, 0, 0, 0))
        entry.create_system = 0
        entry.external_attr = 0x20
        archive.writestr(entry, data, compress_type=ZIP_DEFLATED, compresslevel=9)
with ZipFile(target) as archive:
    if archive.namelist() != list(files) or any(archive.read(k) != v for k, v in files.items()):
        raise SystemExit("Failed to verify the player ZIP.")
print(sha256(target.read_bytes()).hexdigest(), target.name)
