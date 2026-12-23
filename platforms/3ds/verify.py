"""Compare every embedded RomFS file with staging, including paths and bytes."""
from pathlib import Path
import hashlib
import struct
import sys

root = Path(__file__).resolve().parents[2] / "build/ctr"
blob = (root / "SHIN.3dsx").read_bytes()
smdh, size, romfs = struct.unpack_from("<III", blob, 32)
assert blob[:4] == b"3DSX" and blob[smdh:smdh+size] == (root / "SHIN.smdh").read_bytes()
assert blob[smdh:smdh+4] == b"SMDH"
firmware = (root / "OpenDSP/firmware/banked/opendsp.cdc").read_bytes()
assert firmware[256:260] == b"DSP1" and blob.find(firmware, 0, smdh) >= 0
end = 0xffffffff
seen = set()


def walk(offset, parent):
    while offset != end:
        d = dirs + offset
        _, offset, sub, item, _, length = struct.unpack_from("<6I", blob, d)
        name = blob[d+24:d+24+length].decode("utf-16le")
        folder = parent / name
        walk(sub, folder)
        while item != end:
            f = files + item
            _, item, start, n, _, length = struct.unpack_from("<IIQQII", blob, f)
            path = folder / blob[f+32:f+32+length].decode("utf-16le")
            assert path not in seen and path in expected, path
            assert blob[payload+start:payload+start+n] == (root / "romfs" / path).read_bytes(), path
            seen.add(path)


expected = {Path("RESOURCE.RES"), Path("overrides/savebg.rgba"), Path("dedication.ppm"), Path("licenses.txt")}
expected.update(Path(f"bgm/{n:02}.ima") for n in range(1,15))
expected.update(Path("sfx") / (p.stem.lower()+".pcm")
                for p in (root.parents[1] / "assets/RESOURCE").glob("*.flac"))
def verify_romfs(name, start):
    global dirs, files, payload
    hdr = struct.unpack_from("<10I", blob, start)
    assert hdr[0] == 40
    dirs, files, payload = (start + hdr[i] for i in (3,7,9))
    seen.clear()
    walk(0, Path())
    assert seen == expected and len(seen) == 211
    print(name, len(blob), "bytes,", len(seen), "files, SHA256", hashlib.sha256(blob).hexdigest())


def align(n, block=64):
    return (n+block-1) & -block


verify_romfs("SHIN.3dsx", romfs)
if "--cia" in sys.argv:
    blob = (root/"SHIN.cia").read_bytes()
    header, _, _, cert, ticket, tmd_size, _, content_size = struct.unpack_from("<IHHIIIIQ", blob)
    tmd = align(align(align(header)+cert)+ticket)
    assert blob[tmd:tmd+4] == bytes.fromhex("00010004")
    body = tmd + 0x140
    assert struct.unpack_from(">Q", blob, body+0x4c)[0] == 0x000400000F5B3600
    assert struct.unpack_from(">HH", blob, body+0x9c) == (64, 1)
    ncch = align(tmd+tmd_size)
    content = memoryview(blob)[ncch:ncch+content_size]
    assert hashlib.sha256(content).digest() == blob[body+0x9d4:body+0x9f4]
    assert content[256:260] == b"NCCH"
    assert struct.unpack_from("<Q", content, 0x118)[0] == 0x000400000F5B3600
    exefs = struct.unpack_from("<I", content, 0x1a0)[0]*512
    entries = {}
    for index in range(10):
        key, pos, length = struct.unpack_from("<8sII", content, exefs+index*16)
        if length:
            start = exefs+512+pos
            entries[key.rstrip(b"\0")] = content[start:start+length]
    assert entries[b".code"] and entries[b"icon"] == (root/"SHIN.smdh").read_bytes()
    assert entries[b"banner"] == (root/"SHIN.bnr").read_bytes()
    ivfc = ncch + struct.unpack_from("<I", content, 0x1b0)[0]*512
    assert blob[ivfc:ivfc+4] == b"IVFC"
    master = struct.unpack_from("<I", blob, ivfc+8)[0]
    block = 1 << struct.unpack_from("<I", blob, ivfc+0x4c)[0]
    verify_romfs("SHIN.cia", ivfc+align(0x60+master, block))
