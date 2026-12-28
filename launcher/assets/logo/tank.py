# SPDX-License-Identifier: GPL-3.0-only
"""The tank of the GunRun logo and icon, as SVG."""

INK = "#1c1210"
COLOURS = ("#8f9a8c", "#d5dccb", "#66715f", "#414a3d")


def tank():
    main, light, dark, deep = COLOURS
    P = f'stroke="{INK}" stroke-width="3.2" stroke-linejoin="round" stroke-linecap="round"'
    rivet = lambda x, y: f'<circle cx="{x}" cy="{y}" r="2.2" fill="{light}" stroke="{INK}" stroke-width="1.2"/>'
    s = '<g transform="rotate(4 260 230)">'
    # aerial with a pennant, exhausts
    s += f'<path d="M330 206 C338 188 342 176 341 160" fill="none" {P}/><path d="M341 160 L362 165 L343 172 Z" fill="#ffd52e" {P}/>'
    s += "".join(f'<path d="M{x} 212 L{x + 14} {y} L{x + 24} {y + 5} L{x + 12} 218 Z" fill="#8d847b" {P}/><ellipse cx="{x + 19}" cy="{y + 2}" rx="6" ry="4" fill="{INK}" transform="rotate(25 {x + 19} {y + 2})"/>' for x, y in [(338, 194)])
    # the passenger, then the driver, looking out of the hatch
    s += f'<path d="M292 160 C304 149 322 156 338 148 C332 157 338 162 347 164 C332 170 322 178 306 180 Z" fill="#f6c945" {P}/><circle cx="293" cy="168" r="10.5" fill="#f3c39b" {P}/><path d="M282 165 C282 153 302 152 304 165 C296 160 289 160 282 165 Z" fill="#f6c945" {P}/>'
    s += f'<circle cx="262" cy="166" r="12" fill="#eab088" {P}/><path d="M250 162 C250 150 274 148 275 162 Z" fill="#6b3f22" {P}/><path d="M250 160 L275 159 L276 165 L250 166 Z" fill="#fff" stroke="{INK}" stroke-width="2"/><path d="M275 161 L291 154 L289 162 L276 165 Z" fill="#fff" stroke="{INK}" stroke-width="2"/><circle cx="255" cy="170" r="1.9" fill="{INK}"/><path d="M251 175 q4 3 8 0" fill="none" stroke="{INK}" stroke-width="1.8"/>'
    # tracks: high at the front, fat, with cleats
    track = "M173 230 C168 211 184 199 204 203 L330 209 C354 212 361 232 349 250 C342 264 329 273 314 273 L216 273 C196 273 180 254 173 230 Z"
    s += f'<path d="{track}" fill="none" stroke="{INK}" stroke-width="13" stroke-dasharray="8.5 5"/><path d="{track}" fill="#4b4540" {P}/>'
    s += "".join(f'<circle cx="{x}" cy="{y}" r="{r}" fill="{dark}" {P}/><circle cx="{x}" cy="{y}" r="{r * .55:.1f}" fill="{main}" stroke="{INK}" stroke-width="2"/><circle cx="{x}" cy="{y}" r="2.4" fill="{INK}"/>' for x, y, r in [(192, 226, 12), (220, 254, 13), (250, 256, 13), (280, 256, 13), (310, 254, 13), (336, 232, 12)])
    # the hull: one round egg over the tracks
    s += f'<path d="M184 220 C176 190 212 172 262 172 C318 172 352 192 350 222 C348 236 330 241 306 240 L226 238 C202 238 188 233 184 220 Z" fill="{main}" {P}/>'
    s += f'<path d="M187 222 C194 233 208 238 226 238 L306 240 C330 241 348 236 350 222 C332 230 300 230 266 229 C232 229 206 229 187 222 Z" fill="{dark}"/>'
    s += f'<path d="M196 205 C202 191 222 183 243 180" fill="none" stroke="{light}" stroke-width="5" stroke-linecap="round"/><path d="M254 179 h7" stroke="{light}" stroke-width="5" stroke-linecap="round"/>'
    # hatch ring, side door with the number, plates, dent
    s += f'<path d="M238 181 C240 172 312 172 314 181 C312 189 240 189 238 181 Z" fill="{dark}" {P}/>'
    s += f'<path d="M262 196 H304 Q310 196 310 202 V219 Q310 225 304 225 H262 Q256 225 256 219 V202 Q256 196 262 196 Z" fill="{main}" {P}/><text x="283" y="219" font-family="Arial Black, Arial, sans-serif" font-weight="900" font-style="italic" font-size="22" text-anchor="middle" fill="#fff" stroke="{INK}" stroke-width="1.6" paint-order="stroke">86</text>'
    s += "".join(rivet(x, y) for x, y in [(246, 197), (246, 210), (246, 223), (320, 197), (320, 210), (320, 223), (333, 203), (338, 214)])
    s += f'<path d="M326 232 h16 M324 237 h14" stroke="{deep}" stroke-width="2.6" stroke-linecap="round"/>'
    # the cannon: short and fat, on a ball
    s += f'<path d="M222 187 L176 165 L168 181 L212 205 Z" fill="{main}" {P}/><path d="M214 187 L181 171" stroke="{light}" stroke-width="3.6" stroke-linecap="round"/><path d="M179 158 L163 188 L149 181 L165 151 Z" fill="{dark}" {P}/><ellipse cx="157" cy="166" rx="6.5" ry="16" transform="rotate(27 157 166)" fill="{INK}"/><circle cx="222" cy="199" r="13" fill="{dark}" {P}/><circle cx="219" cy="196" r="4" fill="{light}"/>'
    # the small machine gun under it, the lamp
    s += "".join(f'<path d="M192 {y} H166" stroke="{INK}" stroke-width="6" stroke-linecap="round"/><path d="M192 {y} H167" stroke="#b9b2a8" stroke-width="2.6"/>' for y in (212, 219))
    s += f'<rect x="184" y="207" width="17" height="17" rx="5" fill="#8d847b" {P}/><circle cx="207" cy="222" r="6.5" fill="#ffe27a" {P}/>'
    return s + "</g>"
