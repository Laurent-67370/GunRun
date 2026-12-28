# SPDX-License-Identifier: GPL-3.0-only
"""Draws the GunRun logo as SVG: a parody of the OutRun logo, with a scene and a tank of our own. make.py uses it."""
import math
import random

from tank import INK, tank

G = ("M181 67 C188 45 176 32 156 33 C120 35 92 85 89 112 C87 132 97 142 111 142 C136 141 160 122 170 95 "
     "C172 89 170 86 165 86 L141 87 C135 88 132 97 138 98 L149 98 C144 113 133 126 122 126 C108 126 104 113 108 95 "
     "C113 75 132 46 150 46 C162 46 166 54 162 64 C161 70 164 72 169 72 C175 72 179 71 181 67 Z")
U = ("M418 75 C421 72 429 72 431 75 C431 78 424 90 419 103 C416 110 417 114 421 114 C429 114 436 104 439 97 L447 77 "
     "C450 72 460 71 463 75 C463 79 452 99 447 118 C446 124 439 126 436 125 C433 123 433 119 433 116 C428 123 417 126 411 124 "
     "C401 122 401 113 405 103 C409 92 413 82 418 75 Z")
N = ("M479 75 C483 71 491 71 492 74 C491 77 489 81 488 84 C497 76 505 72 513 73 C521 75 524 82 520 92 L511 119 "
     "C509 124 500 126 496 124 C494 122 495 119 496 116 C500 104 506 92 509 86 C510 82 506 82 503 83 C490 88 482 100 479 112 "
     "L476 119 C474 124 464 126 461 124 C459 122 461 117 462 114 C467 100 473 86 479 75 Z")
R = ("M342 50 L334 50 C329 49 330 45 334 42 C346 35 370 32 391 33 C409 34 417 44 415 57 C412 75 390 84 362 89 L390 126 "
     "C393 133 380 138 373 136 C369 135 367 133 364 129 L342 99 L338 99 L328 126 C326 130 315 135 309 135 C306 134 307 130 308 127 "
     "C313 112 322 90 342 50 Z M363 48 L347 81 C366 81 390 74 394 56 C395 47 385 45 378 45 C371 45 367 46 363 48 Z")
WORD = [(G, -18), (U, -229), (N, -229), (R, 4), (U, 4), (N, 4)]
FACE = "".join(f'<path fill-rule="evenodd" d="{d}" transform="translate({x} 0)"/>' for d, x in WORD)


def lettering():
    s = "".join(f'<g transform="translate({i * .75} {i * .75})" fill="{INK}" stroke="{INK}" stroke-width="6" stroke-linejoin="round">{FACE}</g>' for i in range(10))
    rnd = random.Random(5)                      # the ragged horizon between sky and sand
    top = [(x, 93.5 + rnd.uniform(-1.6, 1.8)) for x in range(56, 552, 5)]
    line = "M50 98 L" + " ".join(f"{x} {y:.1f}" for x, y in top) + " L556 98 Z"
    s += f'<clipPath id="face">{FACE.replace("fill-rule", "clip-rule")}</clipPath>'
    s += f'<g clip-path="url(#face)"><rect x="50" y="20" width="510" height="80" fill="url(#air)"/><rect x="50" y="97.5" width="510" height="60" fill="url(#gold)"/><path d="{line}" fill="{INK}"/></g>'
    for x, y, r in [(82, 112, 4.2), (213, 113, 3.6), (408, 58, 3.4), (356, 116, 4), (424, 84, 2.8)]:
        pts = " ".join(f"{x + (r * (1.9 if i % 2 == 0 else 1.05)) * math.cos(i * math.pi / 7 + x):.1f},{y + (r * (1.9 if i % 2 == 0 else 1.05)) * math.sin(i * math.pi / 7 + x):.1f}" for i in range(14))
        s += f'<polygon points="{pts}" fill="#fff"/><circle cx="{x}" cy="{y}" r="{r}" fill="{INK}"/>'
    return s


def palm():
    s = '<path d="M30 240 C34 184 44 138 72 98 L86 104 C64 142 56 180 58 242 Z" fill="#a3948a" stroke="#6f6159" stroke-width="2"/>'
    s += "".join(f'<path d="M{36 + i * i * .62 + i * .6:.0f} {208 - i * 14} q11 7 {21 - i * .7:.0f} 1" fill="none" stroke="#6f6159" stroke-width="2.4"/>' for i in range(8))
    for d, c in [("M80 98 C60 72 34 70 14 92 C36 86 56 90 76 104 Z", "#0a8f84"), ("M80 98 C70 58 46 44 24 52 C46 62 58 78 74 102 Z", "#0bb76c"),
                 ("M80 98 C84 58 106 42 130 46 C112 58 100 74 88 102 Z", "#0bb76c"), ("M80 98 C104 74 134 76 146 100 C126 92 108 94 86 106 Z", "#0a8f84"),
                 ("M80 98 C108 100 122 124 116 148 C108 128 98 116 80 106 Z", "#0bb76c"), ("M78 98 C54 102 40 120 42 142 C52 124 64 114 82 106 Z", "#0bb76c")]:
        s += f'<path d="{d}" fill="{c}"/>'
    for x, y in [(50, 158), (47, 186), (62, 140)]:
        s += f'<circle cx="{x}" cy="{y}" r="4" fill="#e9dccf"/><circle cx="{x}" cy="{y}" r="2.6" fill="{INK}"/>'
    return s


def smoke():
    puffs = [(374, 252, 24), (398, 232, 22), (380, 208, 22), (402, 196, 16), (360, 226, 24), (386, 178, 13), (352, 260, 18), (416, 254, 13)]
    return "".join(f'<circle cx="{x}" cy="{y}" r="{r + 2.4}" fill="#c9b6ea"/>' for x, y, r in puffs) + "".join(f'<circle cx="{x}" cy="{y}" r="{r}" fill="#fff"/>' for x, y, r in puffs)


def logo():
    waves = "".join(f'<circle cx="{x}" cy="{y}" r="2" fill="#fff"/>' for x, y in [(170, 142), (178, 142), (190, 146), (440, 158), (448, 158), (462, 158), (430, 186), (438, 186), (500, 176), (508, 176), (522, 176), (470, 214), (478, 214), (512, 222), (118, 176), (126, 176), (140, 176)])
    return f'''<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 598 294" width="1196" height="588"><defs>
<linearGradient id="air" gradientUnits="userSpaceOnUse" x1="0" y1="32" x2="0" y2="94"><stop offset="0" stop-color="#1fb3ee"/><stop offset=".55" stop-color="#a6def8"/><stop offset="1" stop-color="#f3fbff"/></linearGradient>
<linearGradient id="gold" gradientUnits="userSpaceOnUse" x1="0" y1="98" x2="0" y2="140"><stop offset="0" stop-color="#f7a511"/><stop offset="1" stop-color="#ffe100"/></linearGradient>
<linearGradient id="sea" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#00b4e6"/><stop offset=".45" stop-color="#00dbe8"/><stop offset="1" stop-color="#00b9ea"/></linearGradient>
<clipPath id="oval"><ellipse cx="299" cy="147" rx="294" ry="142"/></clipPath></defs>
<g clip-path="url(#oval)"><rect width="598" height="294" fill="#e4d3f6"/>
<path d="M0 60 C160 0 420 -10 598 60 V20 H0 Z" fill="#d5c2f5"/><path d="M0 118 C180 60 420 64 598 104 V130 H0 Z" fill="#f1ebfb"/>
<path d="M0 146 C190 104 420 108 598 132 V294 H0 Z" fill="url(#sea)"/><path d="M0 188 C200 150 420 160 598 176 V186 C420 172 200 164 0 206 Z" fill="#5ff0ee" opacity=".55"/>{waves}
<path d="M0 212 C90 206 190 232 270 252 C330 266 400 272 440 294 H0 Z" fill="#f0cf9c"/><path d="M60 258 C130 246 210 262 262 278 C200 274 120 276 60 258 Z" fill="#fbe9cc"/>
{palm()}{smoke()}{tank()}</g>{lettering()}</svg>'''
