# Single source of truth for TAR PIT Geometry shapes.
# Generates Source/Shapes.h (plugin) and shapes.js (preview).
# Each shape: 8 comb-length factors (how the room's resonances are spaced), 6 + 6 early-reflection
# times in ms (left / right), an early-reflection gain, and a line-art icon (SVG path, 24 x 24 box).
import math, json, sys

PHI = (1 + 5 ** 0.5) / 2
MAXF = 1.45          # comb factors stay within 1/1.45 .. 1.45 (buffers sized for 1.5)

def norm8(raw, spread=1.0, order=None):
    """Spread 8 raw lengths around 1.0 on a log scale, compressed into the safe range.
    spread (0..1) keeps sequences with the same curve (e.g. two geometric series) from collapsing
    into the same room; order re-maps which comb gets which factor (reversed, interleaved...)."""
    logs = [math.log(v) for v in raw]
    m = sum(logs) / len(logs)
    c = [l - m for l in logs]
    peak = max(abs(x) for x in c) or 1.0
    s = min(1.0, math.log(MAXF) / peak) * spread
    f = [round(math.exp(x * s), 4) for x in c]
    return [f[i] for i in order] if order else f

def span(vals, lo, hi):
    """Map raw numbers linearly onto lo..hi milliseconds."""
    a, b = min(vals), max(vals)
    return [round(lo + (v - a) / (b - a) * (hi - lo), 2) for v in vals]

# ---------------- icon drawing helpers (all coordinates inside -11..11) ----------------
def P(pts, close=False):
    s = "M %.1f %.1f" % pts[0] + "".join(" L %.1f %.1f" % p for p in pts[1:])
    return s + (" Z" if close else "")

def ellipse(cx, cy, rx, ry, n=28, a0=0.0, a1=2 * math.pi, close=True):
    pts = [(cx + rx * math.cos(a0 + (a1 - a0) * i / n), cy + ry * math.sin(a0 + (a1 - a0) * i / n)) for i in range(n + (0 if close else 1))]
    return P(pts, close)

def poly(n, r, rot=-math.pi / 2, cx=0.0, cy=0.0):
    return [(cx + r * math.cos(rot + 2 * math.pi * k / n), cy + r * math.sin(rot + 2 * math.pi * k / n)) for k in range(n)]

def J(*parts): return " ".join(parts)

def koch(a, b, d):
    if d == 0: return [a]
    (x1, y1), (x2, y2) = a, b
    dx, dy = (x2 - x1) / 3, (y2 - y1) / 3
    p1 = (x1 + dx, y1 + dy); p3 = (x1 + 2 * dx, y1 + 2 * dy)
    ang = math.atan2(dy, dx) - math.pi / 3; L = math.hypot(dx, dy)
    p2 = (p1[0] + L * math.cos(ang), p1[1] + L * math.sin(ang))
    return koch(a, p1, d - 1) + koch(p1, p2, d - 1) + koch(p2, p3, d - 1) + koch(p3, b, d - 1)

def sierpinski(a, b, c, d, out):
    if d == 0: out.append(P([a, b, c], True)); return
    ab = ((a[0] + b[0]) / 2, (a[1] + b[1]) / 2); bc = ((b[0] + c[0]) / 2, (b[1] + c[1]) / 2); ca = ((c[0] + a[0]) / 2, (c[1] + a[1]) / 2)
    sierpinski(a, ab, ca, d - 1, out); sierpinski(ab, b, bc, d - 1, out); sierpinski(ca, bc, c, d - 1, out)

def sq(cx, cy, h): return P([(cx - h, cy - h), (cx + h, cy - h), (cx + h, cy + h), (cx - h, cy + h)], True)

def collatz(n):
    s = [n]
    while n != 1:
        n = n // 2 if n % 2 == 0 else 3 * n + 1
        s.append(n)
    return s

# ---------------- icons ----------------
def icon_box():    return sq(0, 0, 8)
def icon_hall():   return P([(-11, -5), (11, -5), (11, 5), (-11, 5)], True)
def icon_dome():   return J(ellipse(0, 4, 10, 10, 20, math.pi, 2 * math.pi, False), "M -10.0 4.0 L 10.0 4.0")
def icon_tunnel(): return J("M -9.5 -3.0 L 9.5 -3.0 M -9.5 3.0 L 9.5 3.0", ellipse(-9.5, 0, 1.5, 3, 12, math.pi / 2, 1.5 * math.pi, False), ellipse(9.5, 0, 1.5, 3, 12, -math.pi / 2, math.pi / 2, False))
def icon_cylinder(): return J(ellipse(0, -7, 7, 2.5), "M -7.0 -7.0 L -7.0 7.0 M 7.0 -7.0 L 7.0 7.0", ellipse(0, 7, 7, 2.5, 14, 0, math.pi, False))
def icon_pyramid():
    base = [(-10, 6), (4, 9), (10, 4), (-4, 1)]; apex = (0, -10)
    return J(P(base, True), *[P([apex, b]) for b in base])
def icon_tetra():
    a, b, c, d = (0, -10), (-9.5, 7), (9.5, 7), (1.5, 2)
    return J(P([a, b, c], True), P([a, d]), P([b, d]), P([c, d]))
def icon_octa():
    t, bo, l, r, f, k = (0, -11), (0, 11), (-10, 0), (10, 0), (-3, 2.5), (3, -2.5)
    return J(P([t, l, bo, r], True), P([l, f, r]), P([t, f, bo]), P([l, k, r]), P([t, k, bo]))
def icon_dodeca():
    outer = poly(10, 10.5, -math.pi / 2); inner = poly(5, 5.2, -math.pi / 2)
    spokes = [P([inner[k], outer[2 * k]]) for k in range(5)]
    return J(P(outer, True), P(inner, True), *spokes)
def icon_icosa():
    hexa = poly(6, 10.5, -math.pi / 2); tri = poly(3, 5.2, math.pi / 2)
    lines = []
    for t in tri:   # each inner vertex joins its three nearest outer vertices
        near = sorted(hexa, key=lambda h: (h[0] - t[0]) ** 2 + (h[1] - t[1]) ** 2)[:3]
        lines += [P([t, h]) for h in near]
    return J(P(hexa, True), P(tri, True), *lines)
def icon_sphere(): return J(ellipse(0, 0, 10, 10), ellipse(0, 0, 10, 3.2), ellipse(0, 0, 3.6, 10))
def icon_torus():  return J(ellipse(0, 0, 11, 6.5), ellipse(0, -0.8, 4.2, 1.6, 16, 0, math.pi, False), ellipse(0, 0.6, 3.2, 1.2, 14, math.pi, 2 * math.pi, False))
def icon_ellipsoid():
    f1, f2 = (-6.3, 0), (6.3, 0)
    return J(ellipse(0, 0, 11, 7), ellipse(f1[0], 0, .9, .9, 8), ellipse(f2[0], 0, .9, .9, 8), P([f1, (-2, -6.7), f2]), P([f1, (3, 6.6), f2]))
def icon_mobius():
    o = [(10 * math.sin(t), 5.5 * math.sin(t) * math.cos(t) * 1.6) for t in [2 * math.pi * i / 48 for i in range(48)]]
    i = [(6.5 * math.sin(t), 3.2 * math.sin(t) * math.cos(t) * 1.6 + 1.2 * math.cos(t)) for t in [2 * math.pi * i / 48 for i in range(48)]]
    return J(P(o, True), P(i, True))
def icon_klein():
    def bez(p0, p1, p2, p3, n=24):
        return [((1-t)**3*p0[0]+3*(1-t)**2*t*p1[0]+3*(1-t)*t*t*p2[0]+t**3*p3[0],
                 (1-t)**3*p0[1]+3*(1-t)**2*t*p1[1]+3*(1-t)*t*t*p2[1]+t**3*p3[1]) for t in [i/n for i in range(n+1)]]
    body = ellipse(-2.5, 4, 7, 6.5, 28)
    outer = bez((-4.2, -2.0), (-4.5, -12.5), (10.5, -12.5), (10.0, -2.0)) + bez((10.0, -2.0), (9.8, 3.5), (6.5, 5.5), (3.6, 4.6), 14)[1:]
    inner = bez((-0.8, -2.2), (-1.0, -8.8), (7.2, -9.0), (7.2, -2.0)) + bez((7.2, -2.0), (7.0, 1.5), (5.4, 2.6), (3.8, 2.2), 14)[1:]
    return J(body, P(outer), P(inner), ellipse(3.7, 3.4, 0.7, 1.3, 10))
def icon_hyperbolic():
    # Poincare disk: the boundary circle plus hyperbolic "straight lines" (arcs meeting the edge at right angles)
    R = 10.5; parts = [ellipse(0, 0, R, R, 32)]
    for k in range(5):
        a1 = -math.pi / 2 + 2 * math.pi * k / 5; a2 = a1 + 2 * 2 * math.pi / 5
        mid = (a1 + a2) / 2; half = (a2 - a1) / 2
        d = R / math.cos(half); r = R * math.tan(half)
        cx, cy = d * math.cos(mid), d * math.sin(mid)
        p1 = (R * math.cos(a1), R * math.sin(a1)); p2 = (R * math.cos(a2), R * math.sin(a2))
        t1 = math.atan2(p1[1] - cy, p1[0] - cx); t2 = math.atan2(p2[1] - cy, p2[0] - cx)
        if t2 - t1 > math.pi: t2 -= 2 * math.pi
        if t1 - t2 > math.pi: t2 += 2 * math.pi
        parts.append(P([(cx + r * math.cos(t1 + (t2 - t1) * i / 16), cy + r * math.sin(t1 + (t2 - t1) * i / 16)) for i in range(17)]))
    return J(*parts)

def icon_helix():
    pts = [(-7.5 + 15 * t + 3.2 * math.cos(2 * math.pi * 3 * t), 6 * math.sin(2 * math.pi * 3 * t)) for t in [i / 90 for i in range(91)]]
    return P(pts)
def icon_tesseract():
    big, small = 9.5, 4.2
    B = [(-big, -big), (big, -big), (big, big), (-big, big)]; S = [(-small, -small), (small, -small), (small, small), (-small, small)]
    return J(P(B, True), P(S, True), *[P([B[k], S[k]]) for k in range(4)])
def icon_penrose():
    V = poly(3, 11, -math.pi / 2)
    cx = sum(v[0] for v in V) / 3; cy = sum(v[1] for v in V) / 3
    def line(i, d):   # edge i (V[i] -> V[i+1]) moved inwards by d
        a, b = V[i], V[(i + 1) % 3]; ex, ey = b[0] - a[0], b[1] - a[1]; L = math.hypot(ex, ey)
        nx, ny = -ey / L, ex / L
        if (cx - a[0]) * nx + (cy - a[1]) * ny < 0: nx, ny = -nx, -ny
        return (nx, ny, nx * a[0] + ny * a[1] + d)
    def X(l1, l2):
        a1, b1, c1 = l1; a2, b2, c2 = l2; det = a1 * b2 - a2 * b1
        return ((c1 * b2 - c2 * b1) / det, (a1 * c2 - a2 * c1) / det)
    w = 3.0; out = []
    for i in range(3):
        n, p = (i + 1) % 3, (i + 2) % 3
        out.append(P([X(line(i, 0), line(p, 0)), X(line(i, 0), line(n, w))]))       # outer face edge
        out.append(P([X(line(i, w), line(p, 0)), X(line(i, w), line(n, 2 * w))]))   # middle edge
        out.append(P([X(line(i, 2 * w), line(p, w)), X(line(i, 2 * w), line(n, 2 * w))]))   # inner edge
        out.append(P([X(line(i, 0), line(n, w)), X(line(n, 0), line(i, 0))]))       # corner cap
    return J(*out)
def icon_menger():
    parts = [sq(0, 0, 10.5), sq(0, 0, 3.5)]
    for gx in (-7, 0, 7):
        for gy in (-7, 0, 7):
            if gx or gy: parts.append(sq(gx, gy, 1.15))
    return J(*parts)
def icon_sierpinski():
    out = []; sierpinski((0, -10.5), (-11, 9), (11, 9), 2, out); return J(*out)

def icon_koch():
    v = poly(3, 10.5, -math.pi / 2)
    pts = koch(v[0], v[1], 3) + koch(v[1], v[2], 3) + koch(v[2], v[0], 3)
    return P(pts, True)
def icon_golden():
    b = math.log(PHI) / (math.pi / 2)
    pts = [(1.0 * math.exp(b * t) * math.cos(t) + 1.5, 1.0 * math.exp(b * t) * math.sin(t) - 0.5) for t in [i * 0.1 for i in range(0, 90)]]
    pts = [p for p in pts if abs(p[0]) <= 10.5 and abs(p[1]) <= 6.6]
    return J(P(pts), P([(-11, -6.8), (11, -6.8), (11, 6.8), (-11, 6.8)], True))

def icon_kepler():
    r = 3.6; cs = [(0, 0)] + [(2 * r * math.cos(k * math.pi / 3), 2 * r * math.sin(k * math.pi / 3)) for k in range(6)]
    return J(*[ellipse(x, y, r - 0.2, r - 0.2, 16) for x, y in cs])
def icon_poincare():
    return J(ellipse(0, 0, 10, 10), ellipse(1.5, -1, 6.5, 3, 20), ellipse(2.5, -1.4, 3.4, 1.5, 16), ellipse(3.1, -1.6, 1.1, 0.5, 10))
def icon_collatz():
    s = collatz(7); m = math.log(max(s))   # the hailstone path from 7: 7 22 11 34 17 52 26 13 40 20 10 5 16 8 4 2 1
    return P([(-11 + 22 * i / (len(s) - 1), 9.5 - 19 * math.log(v) / m) for i, v in enumerate(s)])

def icon_riemann():
    zs = [14.13, 21.02, 25.01, 30.42, 32.94, 37.59, 40.92, 43.33]
    ys = [-10 + 20 * (z - 12) / 33 for z in zs]
    wave = [(5 * math.sin(2 * math.pi * (y + 10) / 20 * 3 + y * 0.15 * (y + 10) / 10), y) for y in [i * 0.5 - 10 for i in range(41)]]
    return J("M 0.0 -11.0 L 0.0 11.0", P(wave), *[ellipse(0, y, 1, 1, 8) for y in ys])
def icon_goldbach():
    isp = lambda n: n > 1 and all(n % d for d in range(2, int(n ** .5) + 1))
    out = ["M -11.0 10.0 L 11.0 10.0"]
    for n in range(8, 129, 10):   # the "Goldbach comet": ways to write n as a sum of two primes
        g = sum(1 for p in range(2, n // 2 + 1) if isp(p) and isp(n - p))
        x = -10 + 20 * (n - 8) / 120; y = 9 - g * 2.1
        out.append("M %.1f %.1f L %.1f %.1f" % (x, 10, x, y))
        out.append(ellipse(x, y, 1.0, 1.0, 8))
    return J(*out)

def icon_twin():
    twins = [3, 5, 11, 17, 29, 41, 59, 71]
    out = ["M -11.0 7.0 L 11.0 7.0"]
    for k, p in enumerate(twins):
        h = 4 + k * 1.6
        for q in (p, p + 2):
            x = -10.5 + 21 * q / 73
            out.append("M %.1f %.1f L %.1f %.1f" % (x, 7, x, 7 - h))
    return J(*out)
# ---------------- the shapes ----------------
B_ERL = [7.3, 13.1, 19.7, 27.9, 34.3, 43.7]; B_ERR = [9.1, 15.3, 23.1, 30.7, 38.9, 47.3]
zeros = [14.135, 21.022, 25.011, 30.425, 32.935, 37.586, 40.919, 43.327, 48.005, 49.774, 52.970, 56.446, 59.347, 60.832]
cz = collatz(27)

SHAPES = [
 # name, category, comb factors (already normalised for the 4 classics), erL, erR, erGain, icon
 ("Box", "Classic", [1]*8, B_ERL, B_ERR, 1.0, icon_box()),
 ("Hall", "Classic", [round(.7 + .6 * c / 7, 4) for c in range(8)], [round(t * 1.4, 2) for t in B_ERL], [round(t * 1.4, 2) for t in B_ERR], .85, icon_hall()),
 ("Dome", "Classic", [round(.92 + .16 * c / 7, 4) for c in range(8)], [round(t * .6, 2) for t in B_ERL], [round(t * .6, 2) for t in B_ERR], 1.3, icon_dome()),
 ("Tunnel", "Classic", [.65, 1.45] * 4, [8, 16, 24, 32, 40, 48], [9, 18, 27, 36, 45, 54], 1.15, icon_tunnel()),

 ("Cylinder", "Solids", norm8([2.405, 3.832, 5.136, 5.520, 6.380, 7.016, 7.588, 8.417]), [6, 12, 18, 24, 31, 38], [7, 13, 19, 26, 33, 40], 1.1, icon_cylinder()),
 ("Pyramid", "Solids", norm8([1, 1.118, 1.118, 1.25, 1.414, 1.5, 1.732, 2]), [11, 19, 30, 44, 58, 69], [12, 21, 33, 46, 60, 70], .9, icon_pyramid()),
 ("Tetrahedron", "Solids", norm8([1, 1.2, 1.732, 2, 2.449, 3, 3.464, 4.899]), [5, 9, 14, 21, 29, 38], [6, 10, 16, 23, 31, 41], 1.2, icon_tetra()),
 ("Octahedron", "Solids", norm8([.408, .5, .577, .707, .816, .866, 1, 1.155]), [8, 8.6, 16, 17, 25, 26], [8.5, 9.1, 16.5, 17.5, 25.5, 26.5], 1.0, icon_octa()),
 ("Dodecahedron", "Solids", norm8([1, 1.118, 1.258, 1.401, 1.618, 1.902, 2.118, 2.618]), [4, 7, 11, 15, 20, 26], [5, 8, 12, 17, 22, 28], 1.25, icon_dodeca()),
 ("Icosahedron", "Solids", norm8([1, 1.051, 1.176, 1.258, 1.376, 1.539, 1.618, 1.902]), [3, 6, 9, 13, 17, 22], [3.5, 6.5, 10, 14, 18, 23], 1.3, icon_icosa()),
 ("Sphere", "Solids", norm8([1, 1.01, 1.02, 1.03, 1.04, 1.05, 1.06, 1.07]), [24, 24.5, 25, 25.5, 26, 26.5], [24.2, 24.7, 25.2, 25.7, 26.2, 26.7], 1.4, icon_sphere()),
 ("Torus", "Solids", norm8([.66, 1.33, .7, 1.3, .74, 1.26, .78, 1.22]), [5, 10, 15, 40, 45, 50], [6, 11, 16, 41, 46, 51], 1.1, icon_torus()),

 ("Whispering Gallery", "Curved & Impossible", norm8([.75, .76, .77, .78, 1.3, 1.31, 1.32, 1.33]), [3, 3.5, 4, 45, 45.5, 46], [45, 45.5, 46, 3, 3.5, 4], 1.35, icon_ellipsoid()),
 ("Mobius Strip", "Curved & Impossible", norm8([1, 1.28, 1.4, 1.28, 1, .72, .6, .72]), [7, 14, 21, 28, 35, 42], [42, 35, 28, 21, 14, 7], 1.15, icon_mobius()),
 ("Klein Bottle", "Curved & Impossible", norm8([.65, .8, .95, 1.1, 1.1, .95, .8, .65]), [6, 11, 17, 24, 32, 41], [6.2, 11.3, 17.4, 24.5, 32.6, 41.7], 1.15, icon_klein()),
 ("Hyperbolic Space", "Curved & Impossible", norm8([1.3 ** k for k in range(8)]), [2, 3.5, 6, 10.5, 18, 31], [2.4, 4.2, 7.2, 12.6, 21.6, 37.8], 1.0, icon_hyperbolic()),
 ("Spiral Staircase", "Curved & Impossible", norm8(list(range(1, 9))), [9, 18, 27, 36, 45, 54], [13.5, 22.5, 31.5, 40.5, 49.5, 58.5], 1.1, icon_helix()),
 ("Tesseract", "Curved & Impossible", norm8([1, 2 ** .5, 3 ** .5, 2, 1.05, 2 ** .5 * 1.05, 3 ** .5 * 1.05, 2.1]), [5, 7.1, 8.7, 10, 14.1, 17.3], [10, 14.1, 17.3, 20, 28.3, 34.6], 1.2, icon_tesseract()),
 ("Penrose Triangle", "Curved & Impossible", norm8([1, 1.2, 1.44, 1.02, 1.22, 1.46, 1.04, 1.24]), [12, 24, 36, 13, 25, 37], [24, 36, 12, 25, 37, 13], 1.0, icon_penrose()),

 ("Menger Sponge", "Fractals", norm8([27, 26, 9, 8.7, 3, 2.9, 1, .97]), [1.5, 2.5, 4.5, 7.5, 13.5, 22.5], [1.7, 2.8, 5, 8.4, 15, 25], 1.3, icon_menger()),
 ("Sierpinski Triangle", "Fractals", norm8([1, 2, 4, 8, 1.03, 2.06, 4.12, 8.24]), [2, 4, 8, 16, 32, 64], [3, 6, 12, 24, 48, 66], 1.1, icon_sierpinski()),
 ("Koch Snowflake", "Fractals", norm8([(4 / 3) ** k for k in range(8)], 0.6, [7, 6, 5, 4, 3, 2, 1, 0]), [3, 4, 5.3, 7.1, 9.5, 12.6], [3.5, 4.7, 6.2, 8.3, 11, 14.7], 1.25, icon_koch()),
 ("Golden Spiral", "Fractals", norm8([PHI ** (k / 2) for k in range(8)], 0.85, [0, 4, 1, 5, 2, 6, 3, 7]), [2, 3, 5, 8, 13, 21], [3, 5, 8, 13, 21, 34], 1.1, icon_golden()),

 ("Kepler Conjecture", "Conjectures", norm8([k ** .5 for k in range(1, 9)], 0.5, [0, 7, 1, 6, 2, 5, 3, 4]), [9, 9.3, 12.7, 13, 15.6, 16], [9.3, 9.6, 13, 13.3, 16, 16.4], 1.2, icon_kepler()),
 ("Poincare Conjecture", "Conjectures", norm8([1.4, 1.3, 1.2, 1.1, 1.0, .9, .8, .7]), [40, 30, 22, 16, 12, 9], [41, 31, 23, 17, 12.5, 9.3], 1.2, icon_poincare()),
 ("Collatz Conjecture", "Conjectures", norm8(cz[:8]), span(cz[8:14], 5, 60), span(cz[14:20], 5, 60), 1.1, icon_collatz()),
 ("Riemann Hypothesis", "Conjectures", norm8(zeros[:8]), span(zeros[8:14], 8, 60), [round(t * 1.05, 2) for t in span(zeros[8:14], 8, 60)], 1.1, icon_riemann()),
 ("Goldbach Conjecture", "Conjectures", norm8([3, 5, 7, 11, 13, 17, 19, 23]), [5, 7, 13, 17, 19, 23], [31, 29, 23, 19, 17, 13], 1.15, icon_goldbach()),
 ("Twin Primes", "Conjectures", norm8([3, 5, 11, 13, 17, 19, 29, 31]), [5, 11, 17, 29, 41, 59], [7, 13, 19, 31, 43, 61], 1.1, icon_twin()),
]

CATEGORIES = ["Classic", "Solids", "Curved & Impossible", "Fractals", "Conjectures"]

def check():
    errs = []
    names = [s[0] for s in SHAPES]
    if len(set(names)) != len(names): errs.append("duplicate shape names")
    if names[:4] != ["Box", "Hall", "Dome", "Tunnel"]: errs.append("the first four must stay Box, Hall, Dome, Tunnel (presets use them)")
    for n, cat, cf, el, er, g, ic in SHAPES:
        if cat not in CATEGORIES: errs.append(f"{n}: unknown category")
        if len(cf) != 8 or len(el) != 6 or len(er) != 6: errs.append(f"{n}: wrong table size")
        if not all(0.6 <= f <= 1.5 for f in cf): errs.append(f"{n}: comb factor outside 0.6..1.5 {cf}")
        if not all(1 <= t <= 70 for t in el + er): errs.append(f"{n}: early reflection outside 1..70 ms")
        if not (0.5 <= g <= 1.5): errs.append(f"{n}: erGain {g}")
        import re
        nums = [float(x) for x in re.findall(r"-?\d+\.?\d*", ic)]
        if not nums or max(abs(x) for x in nums) > 12.01: errs.append(f"{n}: icon outside the 24 x 24 box")
        if len(ic) > 6000: errs.append(f"{n}: icon path too long ({len(ic)})")
    # shapes in category order, so the list groups cleanly
    order = [CATEGORIES.index(s[1]) for s in SHAPES]
    if order != sorted(order): errs.append("shapes are not grouped by category")
    return errs

def f(x): return repr(float(x)) + "f"

def gen_cpp():
    L = ["#pragma once",
         "// TAR PIT Geometry: room shapes that Size scales. Generated from shapes.py - edit there and regenerate.",
         "// Each shape: comb-length factors (how its resonances are spaced), early reflections (ms) per side,",
         "// early-reflection gain, and a line-art icon as an SVG path in a 24 x 24 box centred on 0.",
         "",
         "namespace TarShapes",
         "{",
         "    struct Shape { const char* name; int category; float combFac[8]; float erL[6]; float erR[6]; float erGain; const char* icon; };",
         "",
         "    inline const char* const categoryNames[%d] = { %s };" % (len(CATEGORIES), ", ".join('"%s"' % c.upper() for c in CATEGORIES)),
         "",
         "    inline const Shape shapes[] =",
         "    {"]
    for i, (n, cat, cf, el, er, g, ic) in enumerate(SHAPES):
        L.append('        { "%s", %d,' % (n, CATEGORIES.index(cat)))
        L.append("          { %s }," % ", ".join(f(x) for x in cf))
        L.append("          { %s }, { %s }, %s," % (", ".join(f(x) for x in el), ", ".join(f(x) for x in er), f(g)))
        L.append('          "%s" }%s' % (ic, "," if i < len(SHAPES) - 1 else ""))
    L += ["    };",
          "",
          "    constexpr int numShapes = (int) (sizeof (shapes) / sizeof (shapes[0]));   // %d" % len(SHAPES),
          "    constexpr float maxCombFactor = 1.5f;   // delay buffers are sized for this",
          "}", ""]
    return "\n".join(L)

def gen_js():
    data = [{"n": n, "c": CATEGORIES.index(cat), "cf": cf, "eL": el, "eR": er, "eg": g, "i": ic} for n, cat, cf, el, er, g, ic in SHAPES]
    return "const SHAPE_CATS=" + json.dumps(CATEGORIES) + ";\nconst SHAPEDEF=" + json.dumps(data, separators=(",", ":")) + ";"

if __name__ == "__main__":
    errs = check()
    if errs:
        print("\n".join(errs)); sys.exit(1)
    open(sys.argv[1], "w").write(gen_cpp())
    open(sys.argv[2], "w").write(gen_js())
    print("ok: %d shapes in %d groups" % (len(SHAPES), len(CATEGORIES)))
