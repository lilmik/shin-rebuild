"""Stage only 3DS runtime data. Original assets remain unchanged."""
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor
import shutil
import struct
import subprocess
import sys
import tempfile
import wave
import os

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "build/ctr-tools"))
from PIL import Image
from imageio_ffmpeg import get_ffmpeg_exe

SRC = ROOT / "assets"
BUILD = ROOT / "build/ctr"
FFMPEG = get_ffmpeg_exe()


def music_data(wav):
    assert wav[:4] == b"RIFF" and wav[8:12] == b"WAVE"
    pos = 12
    chunks = {}
    while pos + 8 <= len(wav):
        name, n = struct.unpack_from("<4sI", wav, pos)
        chunks[name] = wav[pos+8:pos+8+n]
        pos += 8 + n + (n & 1)
    fmt = chunks[b"fmt "]
    if (struct.unpack_from("<HHI", fmt) != (17, 2, 32000)
            or struct.unpack_from("<HHHH", fmt, 12) != (1024, 4, 2, 1017)):
        raise ValueError("Expected stereo IMA WAV with 1024-byte blocks")
    raw = chunks[b"data"]
    if not raw or len(raw) % 1024:
        raise ValueError("Invalid ADPCM payload")
    return raw


def convert(pair):
    source, dest = pair
    bgm = dest.suffix == ".ima"
    args = ["-ar", "32000", "-ac", "2", "-c:a", "adpcm_ima_wav",
            "-block_size", "1024", "-f", "wav"] if bgm else [
            "-ar", "22050", "-ac", "1", "-f", "s16le"]
    # A seekable temporary WAV lets ffmpeg finalize RIFF lengths.
    temp = dest.with_suffix(".tmp")
    subprocess.run([FFMPEG, "-nostdin", "-v", "error", "-y", "-i", str(source),
                    *args, str(temp)], check=True)
    data = temp.read_bytes()
    if bgm:
        data = music_data(data)
    if not data or len(data) % 2:
        raise ValueError(source)
    dest.write_bytes(data)
    temp.unlink()
    return len(data)


def prepare():
    BUILD.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=BUILD) as tmp:
        out = Path(tmp)
        (out / "bgm").mkdir()
        (out / "sfx").mkdir()
        (out / "overrides").mkdir()
        jobs = [(SRC / f"bgm/{i:02}.flac", out / f"bgm/{i:02}.ima") for i in range(1,15)]
        effects = sorted((SRC / "RESOURCE").glob("*.flac"))
        jobs += [(f, out / "sfx" / (f.stem.lower()+".pcm")) for f in effects]
        if len(effects) != 193 or len({p for _, p in jobs}) != len(jobs):
            raise ValueError("Unexpected sound inventory")
        with ThreadPoolExecutor(4) as pool:
            sizes = list(pool.map(convert, jobs))
        print("14 IMA BGM", sum(sizes[:14]), "193 PCM16 SFX", sum(sizes[14:]), "max", max(sizes[14:]))
        for name in ("RESOURCE.RES", "overrides/savebg.rgba"):
            shutil.copyfile(SRC / name, out / name)
        raw = (SRC / "overrides/dedication.rgba").read_bytes()
        if raw[:16] != struct.pack("<8sII", b"SHRGBA1", 1000, 1000):
            raise ValueError("Unexpected dedication artwork")
        art = Image.frombytes("RGBA", (1000,1000), raw[16:])
        white = Image.new("RGBA", art.size, "white")
        white.alpha_composite(art)
        white.convert("RGB").resize((216,216), Image.Resampling.LANCZOS).save(out/"dedication.ppm")
        Image.open(ROOT / "platforms/desktop/AppIcon.png").convert("RGB").resize(
            (48,48), Image.Resampling.LANCZOS).save(BUILD / "icon.png")
        # The HOME Menu clips the outer edges of the 256x128 banner.
        banner = Image.new("RGB", (256,128), "white")
        banner.paste(white.convert("RGB").resize((120,120), Image.Resampling.LANCZOS), (68,4))
        banner.save(BUILD / "banner.png")
        with wave.open(str(BUILD / "banner.wav"), "wb") as wav:
            wav.setparams((1,2,22050,0,"NONE","not compressed"))
            wav.writeframes((out/"sfx/menu.pcm").read_bytes() + bytes(22050))
        dsp = BUILD / "OpenDSP"
        notices = [dsp / "LICENSE"]
        notices.extend(dsp/"third_party"/name/"COPYING" for name in
                       ("libogg", "opus", "opusfile", "tremor", "tremor_dsp"))
        (out/"licenses.txt").write_bytes(
            b"OpenDSP includes modified libctru 2.7.0 NDSP code (zlib license).\n"
            b"https://github.com/devkitPro/libctru\n\n" + b"\n\n".join(
            p.relative_to(dsp).as_posix().encode() + b"\n" + p.read_bytes() for p in notices))
        rom = BUILD / "romfs"
        rom.mkdir(exist_ok=True)
        files = [p.relative_to(out) for p in out.rglob("*") if p.is_file()]
        extra = {p.relative_to(rom) for p in rom.rglob("*") if p.is_file()} - set(files)
        if extra:
            raise ValueError(f"Unexpected RomFS files: {extra}")
        for rel in files:
            (rom / rel).parent.mkdir(exist_ok=True)
            os.replace(out / rel, rom / rel)


if __name__ == "__main__":
    prepare()
