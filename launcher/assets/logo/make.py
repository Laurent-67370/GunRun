# SPDX-License-Identifier: GPL-3.0-only
"""Makes GunRun.svg, logo_png.h (the launcher's logo in several sizes) and the icon files in ../icon.

    make.py BROWSER        (Edge or Chrome, which turns the drawings into PNG)

The pictures are kept with the source, so a normal build doesn't need this.
"""
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import logo
import tank

ICONS = HERE.parent / 'icon'
HEIGHTS = (56, 84, 112, 168, 224, 336)
ICON_SIZES = (16, 24, 32, 48, 64, 128, 256, 512, 1024)


def icon_svg():
    return f'''<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 256 256" width="1024" height="1024"><defs>
<linearGradient id="s" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#1fb3ee"/><stop offset=".6" stop-color="#c9ecfb"/></linearGradient>
<clipPath id="t"><rect x="4" y="4" width="248" height="248" rx="54"/></clipPath></defs>
<g clip-path="url(#t)"><rect width="256" height="256" fill="url(#s)"/><rect y="150" width="256" height="106" fill="#00c8e8"/>
<path d="M0 196 C80 184 180 190 256 204 V256 H0 Z" fill="#f7b52a"/>
<g transform="translate(-134 -100) scale(1.02)">{tank.tank()}</g></g>
<rect x="4" y="4" width="248" height="248" rx="54" fill="none" stroke="{tank.INK}" stroke-width="8"/></svg>'''


def render(browser, svg, width, height):
    with tempfile.TemporaryDirectory(ignore_cleanup_errors=True) as folder:
        folder = Path(folder)
        page, picture = folder / 'page.html', folder / 'picture.png'
        style = f'body{{margin:0;overflow:hidden}}svg{{display:block;width:{width}px;height:{height}px}}'
        page.write_text(f'<!doctype html><meta charset=utf8><style>{style}</style>{svg}', 'utf8')
        subprocess.run([
            browser, '--headless', '--disable-gpu', '--default-background-color=00000000', '--hide-scrollbars',
            f'--user-data-dir={folder / "browser"}', '--force-device-scale-factor=1',
            f'--window-size={max(width, 600)},{max(height, 400)}', f'--screenshot={picture}', page.as_uri(),
        ], check=True, capture_output=True, timeout=60)
        return picture.read_bytes()


def crop(browser, svg, width, height):
    """A browser window can't be very small, so small pictures are cut out of a larger one"""
    import zlib
    data = render(browser, svg, width, height)
    w, h, depth, kind = struct.unpack('>IIBB', data[16:26])
    assert depth == 8 and kind == 6, (depth, kind)
    raw, at = b'', 8
    while at < len(data):
        size = struct.unpack('>I', data[at:at + 4])[0]
        if data[at + 4:at + 8] == b'IDAT':
            raw += data[at + 8:at + 8 + size]
        at += size + 12
    raw = zlib.decompress(raw)
    stride, above, rows = w * 4, bytearray(w * 4), []
    for y in range(h):
        method, line = raw[y * (stride + 1)], bytearray(raw[y * (stride + 1) + 1:(y + 1) * (stride + 1)])
        for i in range(stride):
            a = line[i - 4] if i >= 4 else 0
            b, c = above[i], above[i - 4] if i >= 4 else 0
            if method == 1:
                line[i] = (line[i] + a) & 255
            elif method == 2:
                line[i] = (line[i] + b) & 255
            elif method == 3:
                line[i] = (line[i] + (a + b) // 2) & 255
            elif method == 4:
                p = a + b - c
                near = min((abs(p - a), 0, a), (abs(p - b), 1, b), (abs(p - c), 2, c))[2]
                line[i] = (line[i] + near) & 255
        above = line
        if y < height:
            rows.append(b'\0' + bytes(line[:width * 4]))

    def chunk(name, body):
        return struct.pack('>I', len(body)) + name + body + struct.pack('>I', zlib.crc32(name + body))
    return (b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', width, height, 8, 6, 0, 0, 0)) +
            chunk(b'IDAT', zlib.compress(b''.join(rows), 9)) + chunk(b'IEND', b''))


def numbers(data):
    return ''.join('    ' + ' '.join(f'0x{b:02x},' for b in data[i:i + 16]) + '\n' for i in range(0, len(data), 16))


def main():
    browser = sys.argv[1]
    svg = logo.logo()
    (HERE / 'GunRun.svg').write_text(svg, 'utf8', newline='\n')
    head = '// SPDX-License-Identifier: GPL-3.0-only\n// {} (made by assets/logo/make.py: do not edit)\n#pragma once\n#include <cstddef>\n\n'
    text, table = head.format('The GunRun logo as PNG, from small to large'), ''
    for height in HEIGHTS:
        width = round(height * 598 / 294)
        data = crop(browser, svg, width, height)
        text += f'inline constexpr unsigned char kLogo{height}[] = {{\n{numbers(data)}}};\n'
        table += f'    {{{width}, {height}, kLogo{height}, sizeof(kLogo{height})}},\n'
    text += ('struct LogoPicture {\n    int width, height;\n    const unsigned char *png;\n    size_t size;\n};\n'
             f'inline constexpr LogoPicture kLogos[] = {{\n{table}}};\n')
    (HERE / 'logo_png.h').write_text(text, 'utf8', newline='\n')

    svg = icon_svg()
    (ICONS / 'icon.svg').write_text(svg, 'utf8', newline='\n')
    pictures = {size: crop(browser, svg, size, size) for size in ICON_SIZES}
    for size, data in pictures.items():
        (ICONS / f'png/icon-{size}.png').write_bytes(data)
    (ICONS / 'icon_png.h').write_text(
        head.format('The icon as a PNG') + f'inline constexpr unsigned char kIconPng[] = {{\n{numbers(pictures[256])}}};\n'
        'inline constexpr size_t kIconPngSize = sizeof(kIconPng);\n', 'utf8', newline='\n')
    small = [size for size in ICON_SIZES if size <= 256]
    at, entries, body = 6 + 16 * len(small), b'', b''
    for size in small:
        entries += struct.pack('<BBBBHHII', size % 256, size % 256, 0, 0, 1, 32, len(pictures[size]), at + len(body))
        body += pictures[size]
    (ICONS / 'icon.ico').write_bytes(struct.pack('<HHH', 0, 1, len(small)) + entries + body)
    parts = b''.join(name + struct.pack('>I', len(pictures[size]) + 8) + pictures[size]
                     for name, size in ((b'ic07', 128), (b'ic08', 256), (b'ic09', 512), (b'ic10', 1024)))
    (ICONS / 'icon.icns').write_bytes(b'icns' + struct.pack('>I', len(parts) + 8) + parts)


main()
