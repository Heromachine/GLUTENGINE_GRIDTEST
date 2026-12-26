#!/usr/bin/env python3
"""Writes simple stand-ins for the missing HM3.obj and Asteroid001.obj."""
import math, random, pathlib
OUT = pathlib.Path(__file__).resolve().parent.parent / "GLUTENGINE/res/meshes/placeholder"

def write(name, tris, uv):
    L = ["# PLACEHOLDER - not the original model. Put the real file in res/meshes/ to replace it."]
    F = []
    for n, t in enumerate(tris):
        a, b, c = t
        u = [b[i]-a[i] for i in range(3)]; v = [c[i]-a[i] for i in range(3)]
        N = [u[1]*v[2]-u[2]*v[1], u[2]*v[0]-u[0]*v[2], u[0]*v[1]-u[1]*v[0]]
        m = math.sqrt(sum(x*x for x in N)) or 1
        for p in t:
            L += ["v %.5f %.5f %.5f" % p, "vt %.5f %.5f" % uv(p), "vn %.5f %.5f %.5f" % tuple(x/m for x in N)]
        F.append("f " + " ".join("%d/%d/%d" % ((3*n+k,)*3) for k in (1, 2, 3)))
    (OUT / name).write_text("\n".join(L + F) + "\n")

def outward(t):
    a, b, c = t
    u = [b[i]-a[i] for i in range(3)]; v = [c[i]-a[i] for i in range(3)]
    N = [u[1]*v[2]-u[2]*v[1], u[2]*v[0]-u[0]*v[2], u[0]*v[1]-u[1]*v[0]]
    return t if sum(N[i]*(a[i]+b[i]+c[i]) for i in range(3)) >= 0 else (a, c, b)

# Ship: nose at +Z, top at +Y.
nose, tail, top, bot = (0, 0, 2.2), (0, 0, -1.0), (0, .55, -.6), (0, -.3, -.6)
ship = []
for s in (-1, 1):
    wing = (s*1.8, 0, -1.5)
    ship += [(nose, wing, top), (nose, wing, bot), (tail, wing, top), (tail, wing, bot)]
write("HM3.obj", [outward(t) for t in ship], lambda p: ((p[0]+1.8)/3.6, (p[2]+1.5)/3.7))

# Asteroid: lumpy ball, about one unit in radius.
random.seed(3); R, S = 8, 12
r = [[random.uniform(.88, 1.12) for _ in range(S)] for _ in range(R+1)]
def pt(i, j):
    j %= S; k = r[i][0 if i in (0, R) else j]; a = math.pi*i/R; b = 2*math.pi*j/S
    return (k*math.sin(a)*math.cos(b), k*math.cos(a), k*math.sin(a)*math.sin(b))
rock = []
for i in range(R):
    for j in range(S):
        if i > 0: rock.append((pt(i, j), pt(i, j+1), pt(i+1, j)))
        if i < R-1: rock.append((pt(i, j+1), pt(i+1, j+1), pt(i+1, j)))
write("Asteroid001.obj", [outward(t) for t in rock], lambda p: (.5+p[0]/2.4, .5+p[1]/2.4))
