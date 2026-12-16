import argparse
import hashlib
import tempfile
import zipfile
from pathlib import Path


RUNTIME_SUFFIXES = {".dll", ".exe"}


def extract_runtime(archive_path: Path, destination: Path) -> list[Path]:
    destination.mkdir(parents=True, exist_ok=True)
    extracted = []

    with zipfile.ZipFile(archive_path, "r") as archive:
        for member in archive.infolist():
            if member.is_dir():
                continue

            member_path = Path(member.filename)
            if member_path.suffix.lower() not in RUNTIME_SUFFIXES:
                continue
            target = destination / member_path.name
            data = archive.read(member)
            if target.exists() and len(data) == target.stat().st_size:
                with target.open("rb") as stream:
                    if hashlib.sha256(stream.read()).digest() == hashlib.sha256(data).digest():
                        extracted.append(target)
                        continue

            temporary_path = None
            try:
                with tempfile.NamedTemporaryFile(
                    dir=destination,
                    prefix=target.name + ".",
                    suffix=".tmp",
                    delete=False,
                ) as temporary:
                    temporary_path = Path(temporary.name)
                    temporary.write(data)
                temporary_path.replace(target)
            finally:
                if temporary_path is not None and temporary_path.exists():
                    temporary_path.unlink()
            extracted.append(target)

    runtime_names = {path.name.lower() for path in extracted}
    for existing in destination.iterdir():
        if existing.is_file() and existing.suffix.lower() in RUNTIME_SUFFIXES:
            if existing.name.lower() not in runtime_names:
                existing.unlink()

    required = {"ffmpeg.exe", "ffprobe.exe"}
    names = {path.name.lower() for path in extracted}
    missing = sorted(name for name in required if name not in names)
    if missing:
        raise RuntimeError(f"Archive is missing required runtime files: {', '.join(missing)}")
    return extracted


def main() -> int:
    parser = argparse.ArgumentParser(
        description="Extract FFmpeg executables and DLLs into the VideoLow runtime folder."
    )
    parser.add_argument("archive", nargs="?", type=Path, default=Path("ffmpeg.zip"))
    parser.add_argument("destination", nargs="?", type=Path, default=Path("ffmpeg"))
    arguments = parser.parse_args()

    root = Path(__file__).resolve().parent
    archive_path = arguments.archive
    if not archive_path.is_absolute():
        archive_path = root / archive_path
    destination = arguments.destination
    if not destination.is_absolute():
        destination = root / destination

    try:
        extracted = extract_runtime(archive_path, destination)
    except (OSError, RuntimeError, zipfile.BadZipFile) as error:
        parser.error(str(error))

    for path in extracted:
        print(f"Extracted {path}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
