"""Generate original pixel-art application icons using only the Python standard library."""
import pathlib, struct, zlib
root = pathlib.Path(__file__).resolve().parents[1] / 'companion/src-tauri/icons'
root.mkdir(parents=True, exist_ok=True)
def chunk(tag, data):
    return struct.pack('!I', len(data)) + tag + data + struct.pack('!I', zlib.crc32(tag + data) & 0xffffffff)
def png(size):
    rows = []
    for y in range(size):
        row = bytearray([0])
        for x in range(size):
            a, b = x * 32 // size, y * 32 // size
            color = (20, 22, 34, 255)
            if 5 <= a <= 26 and 5 <= b <= 25 and (b < 20 or abs(a-15) <= 26-b):
                color = (207, 158, 79, 255)
            if 8 <= a <= 23 and 8 <= b <= 22 and (b < 18 or abs(a-15) <= 23-b):
                color = (49, 57, 83, 255)
            if 14 <= a <= 17 and 10 <= b <= 20 or 11 <= a <= 20 and 15 <= b <= 17:
                color = (230, 209, 160, 255)
            row.extend(color)
        rows.append(row)
    return b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('!2I5B', size, size, 8, 6, 0, 0, 0)) + chunk(b'IDAT', zlib.compress(b''.join(rows))) + chunk(b'IEND', b'')
(root / 'icon.png').write_bytes(png(32))
image = png(256)
(root / 'icon.ico').write_bytes(struct.pack('<HHHBBBBHHII', 0, 1, 1, 0, 0, 0, 0, 1, 32, len(image), 22) + image)
