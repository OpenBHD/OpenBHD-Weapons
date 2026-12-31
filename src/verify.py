"""Read back the launcher output in a locally prepared game directory."""
from collections import Counter
from pathlib import Path
import math
import re
import struct
import sys
from pff import files


def word(data, offset):
    return struct.unpack_from('<I', data, offset)[0]


def sight_lines():
    table = Path(__file__).with_name('irons.hpp').read_text()
    rows = re.findall(r'\{"(\w+_1st\.3di)",([^}]+)\}', table)
    assert len(rows) == 10
    return {name: list(map(int, fields.split(',')[:9])) for name, fields in rows}


IRONS = sight_lines()


def optical_lines():
    text = Path(__file__).with_name('optics.hpp').read_text()
    rows = re.findall(r'\{"(\w+_1st\.3di)",([^}]+)\}', text)
    assert len(rows) == 8
    result = {}
    ids = {r[0] for r in IRONS.values()}
    for name, fields in rows:
        part, draw, *values = fields.split(',')
        part = int(part)
        first = int(draw) + (2240 if not part else 0)
        if name in ('cr15_1st.3di', 'cr203_1st.3di'):
            first += 1264
        assert first not in ids, (name, 'ambiguous draw')
        ids.add(first)
        result[name] = part, first, [float(x.strip().rstrip('f')) for x in values]
    return result


OPTICS = optical_lines()


def check_ocular(name, points, parts):
    strip, draw, params = OPTICS[name]
    center, axis, radius = params[:3], params[3:6], params[6]
    assert len(parts[0]) == draw * 3
    assert abs(math.hypot(*axis)-1) < .001
    # Aimed eye relief is in metres. Check the ocular and the upper
    # receiver behind it, leaving another 8 mm for the recoil envelope.
    relief = params[7]
    for point in points:
        delta = [a-b for a, b in zip(point, center)]
        along = sum(a*b for a, b in zip(delta, axis))
        if sum(a*a for a in delta) - along*along < .05**2:
            assert relief + along > .011 + .008, (name, 'near plane', point)
    ids = parts[strip][-80*7*12:]
    assert len(set(ids)) == 80*7*4
    if name in ('cr15_1st.3di', 'cr203_1st.3di'):
        # Check both chamfered faces and the open bore of the backup leaf.
        leaf = parts[0][-32*8*12:]
        assert len(set(leaf)) == 32*8*4
        for j in range(0, len(leaf), 12):
            next_segment = (j + 8*12) % len(leaf)
            assert math.dist(points[leaf[j+1]], points[leaf[next_segment]]) < 1.e-6
        # The CAR adjustment cap occupies the strip before the eyepiece.
        end = len(parts[strip]) - len(ids)
        step = 11 * 12
        cap = parts[strip][end - 96 * step:end]
        assert len(set(cap)) == 96 * 11 * 4
        for j in range(0, len(cap), 12):
            after = (j + step) % len(cap)
            assert math.dist(points[cap[j+1]], points[cap[after]]) < 1e-6
            assert math.dist(points[cap[j+2]], points[cap[after+5]]) < 1e-6
            if j % step:
                assert math.dist(points[cap[j]], points[cap[j-12+5]]) < 1e-6
    # Check every seam duplicate on both faces and every radial band.
    for i in set(ids):
        delta = [a-b for a,b in zip(points[i],center)]
        along = sum(a*b for a,b in zip(delta,axis))
        radial = math.sqrt(sum(x*x for x in delta) - along**2)
        assert .95 < radial/radius < 1.45 and -.57 < along/radius < .25, name
    for i in range(0,len(ids),12):
        next_quad = (i+7*12) % len(ids)
        assert math.dist(points[ids[i+1]],points[ids[next_quad]]) < .000001, name



def check_sight(name, points, parts):
    """Project the mesh perpendicular to the sight line, in millimetres."""
    draw, rear_part, front_part, *coords = IRONS[name]
    assert len(parts[0]) == draw * 3 and rear_part < len(parts)
    rear, front = coords[:3], coords[3:]
    distance = math.dist(front, rear)
    x, y, z = [(b-a)/distance for a,b in zip(rear,front)]
    length = math.hypot(x, y)
    projected = []
    for p in points:
        a,b,c = [1000*v-r for v,r in zip(p,rear)]
        projected.append(((b*x-a*y)/length, (a*x+b*y)*z/length-c*length, a*x+b*y+c*z))
    hits = []
    for part, ids in enumerate(parts):
        for i in range(0,len(ids),3):
            tri = [projected[j] for j in ids[i:i+3]]
            if max(p[2] for p in tri) < -80:
                continue
            for height in (.25, 2, -1):
                areas = [a[0]*(b[1]-height)-b[0]*(a[1]-height)
                         for a,b in zip(tri,tri[1:]+tri[:1])]
                if abs(sum(areas)) < .0001 or min(areas) < 0 < max(areas):
                    continue
                assert height < 0, (name,'blocked',part,tri)
                hits.append((part,tri))
    assert hits and all(part == front_part and all(abs(p[2]-distance)<6 for p in tri)
                        for part,tri in hits), (name,'front blade')


def mesh(data, rebuilt=False, name=None):
    points, parts = [], []
    p = 236 + 48 * word(data, 176)
    p += 4 + 60 * word(data, p)
    p += 136 + word(data, p + 4)
    vertices = word(data, 136)
    for point in struct.iter_unpack('<6fI4f', data[p:p + 44 * vertices]):
        assert all(map(math.isfinite, point))
        if name in IRONS or name in OPTICS:
            points.append(point[:3])
    p += 44 * vertices
    for level in range(word(data, 28)):
        end = p + 136 + word(data, p)
        m = p + 136 + 12 * word(data, p + 24)
        sub = m + 72 * word(data, p + 16)
        strip = sub + 32 * sum(word(data, i+4) for i in range(m, sub, 72))
        count = sum(word(data, i+4)+word(data, i+12) for i in range(sub, strip, 32))
        for _ in range(count):
            n = word(data, strip + 8)
            if rebuilt and level == 0:
                assert n % 3 == 0 and word(data, strip + 12) == 0
            indices = struct.unpack_from(f'<{n}H', data, strip + 40)
            assert max(indices) + word(data, strip + 16) < vertices
            if (name in IRONS or name in OPTICS) and level == 0:
                parts.append([i + word(data, strip+16) for i in indices])
            strip += 40 + n * 2
        assert strip <= end <= len(data)
        p = end
    if name in IRONS:
        check_sight(name, points, parts)
    if name in OPTICS:
        check_ocular(name, points, parts)
    return vertices


def verify(game, work):
    counts = Counter()
    total = 0
    expected = re.findall(r'"([^"]+)", "([^"]+)", "[a-f0-9]+"', Path(__file__).with_name('catalog.inc').read_text())
    expected = set(expected)
    assert len(expected) == 130
    for archive in {a for a, name in expected}:
        original = {n:(o,l) for n,o,l in files(game/archive)}
        output = {n:(o,l) for n,o,l in files(work/archive)}
        assert original.keys() == output.keys()
        with (game/archive).open('rb') as src, (work/archive).open('rb') as dst:
            for name, (offset, length) in output.items():
                start, size = original[name]
                if (archive, name) not in expected:
                    assert (offset, length) == (start, size)
                    continue
                src.seek(start)
                before = src.read(size)
                dst.seek(offset)
                data = dst.read(length)
                assert len(data) == length and data != before, name
                ext = name[-4:]
                if ext == ".3di":
                    delta = mesh(data, True, name) - mesh(before)
                    assert delta >= 1, name
                    total += delta
                if ext == '.bad':
                    assert data[:80] == before[:80] and len(before) == len(data)
                    frames = word(data, 60)
                    if name.endswith('_1f.bad') and frames in (3,4):
                        bones = word(data,20)
                        base = word(data,24) + 100*bones
                        for i in range(frames):
                            pos = base+12*i*bones
                            dist = math.dist(struct.unpack_from('<3f',before,pos),
                                             struct.unpack_from('<3f',data,pos))
                            if i in (0,frames-1):
                                assert dist == 0
                            else:
                                assert .001 < dist < .021
                    for bone in range(word(data, 20)):
                        off = word(data, 88 + 12 * bone)
                        for i in range(frames):
                            pos = off + i * 16
                            q = struct.unpack_from('<4f', data, pos)
                            assert abs(sum(x*x for x in q) - 1) < .002
                            if i in (0, frames-1):
                                assert data[pos:pos+16] == before[pos:pos+16]
                if ext == ".dds":
                    w,h = word(data,16),word(data,12)
                    levels = 12
                    assert max(w,h) == 2**(levels-1) and word(data,28) == levels
                    assert length == 128 + sum(max(4,w >> j)*max(4,h >> j) for j in range(levels))
                counts[ext] += 1
    assert sum(counts.values()) == len(expected)
    print(counts, total, 'added vertices')


if __name__ == '__main__':
    if not __debug__:
        sys.exit("Run verification without Python optimization")
    verify(Path(sys.argv[1]), Path(sys.argv[2]))
