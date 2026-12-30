"""Convert the seeded Godot layout to UE centimetres and pack static mesh tiles."""
import json
from collections import defaultdict
from fleet import MODELS, vehicle
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parents[2]
BUILD = ROOT / "build/ue"
OUT = BUILD / "BayCity"
GAME = ROOT / "game"
# East/up/south in Godot -> north/east/up in Unreal.
BASIS = np.array([[0, 0, -1], [1, 0, 0], [0, 1, 0]], dtype=np.float32)


def position(p):
    return (BASIS @ p * 100).tolist()


def rotation(axes):
    m = BASIS @ np.array(axes).T @ BASIS.T
    # UE Rotator is roll, pitch, yaw (degrees).
    return np.degrees([np.arctan2(-m[2, 1], m[2, 2]), np.arcsin(np.clip(m[2, 0], -1, 1)),
                       np.arctan2(m[1, 0], m[0, 0])]).tolist()


def read_section(source, s):
    source.seek(s['offset'])
    n = s['count']
    def take(width, count=n):
        return np.fromfile(source, '<f4', width * count).reshape(count, width)
    p, normal = take(3), take(3)
    color = take(4, s['3'])
    uv = take(2, s['4'])
    indices = np.fromfile(source, '<u4', s['12']) if s['12'] else np.arange(n)
    if s['model']:
        # These meshes are unwrapped by material. Store the original PBR values
        # in UV1 at import so a single shared material can shade every vehicle and prop.
        color = np.tile([*s['base'], min(1, s['glow']/8)], (n, 1))
        uv = np.tile([s['rough'], s['metal']], (n, 1))
    elif not len(uv):
        # Stable UVs in metres for each principal projection.
        u = np.where(abs(normal[:, 0]) > .7, -p[:, 2], p[:, 0])
        v = np.where(abs(normal[:, 1]) > .7, p[:, 2], p[:, 1])
        uv = np.column_stack([u, v])
    if s['kind']=='shop':
        # The five panes per shop are emitted left to right, bottom to top.
        glass=np.repeat(np.ptp(p[:,1].reshape(-1,6),axis=1)>1,6)
        panes=p[glass].reshape(-1,90,3)
        normals=normal[glass].reshape(-1,90,3)
        x=panes[:,:,0]*normals[:,:,2]-panes[:,:,2]*normals[:,:,0]
        y=panes[:,:,1]
        uv[glass]=np.stack([(x-x.min(1,keepdims=True))/np.ptp(x,axis=1,keepdims=True),
                            (y.max(1,keepdims=True)-y)/np.ptp(y,axis=1,keepdims=True)],-1).reshape(-1,2)
    if s['kind']=='facade':
        # Each tower is one six-sided box. Align the courses with its actual grade.
        xyz=p.reshape(-1,36,3)
        uv[:,1]=(xyz[:,:,1]-xyz[:,:,1].min(1,keepdims=True)).ravel()
        # Align all nine architectural bays, including the mirrored sides.
        u=(p[:,0]*normal[:,2]-p[:,2]*normal[:,0]).reshape(-1,6)
        uv[:,0]=(u-u.min(1,keepdims=True)).ravel()
    if s['kind'] in ('facade', 'shop'):
        # Four cardinal outward normals and roof. Preserve the style and
        # variation channels in R and G for room mapping in the material.
        color[:, 2] = np.select([normal[:, 2] > .7, normal[:, 0] > .7,
                                normal[:, 2] < -.7, normal[:, 0] < -.7],
                               [0., .25, .5, .75], default=1.)
    return np.column_stack([p, normal, uv, color]).astype('<f4'), indices.reshape(-1, 3)


def blades(layout):
    words = sorted(set(b[2] for b in layout['blades']))
    atlas = Image.new('RGB', (1024, 2048), '#151d23')
    draw = ImageDraw.Draw(atlas)
    font = ImageFont.truetype(str(GAME / 'bold.ttf'), 109)
    for i, word in enumerate(words):
        tint = '#ff6136' if word in ('HOTEL', 'GRAND', 'PIANO') else '#4acfff'
        draw.rounded_rectangle((i*160+10, 32, i*160+150, 992), 18, outline=tint, width=4)
        for j, ch in enumerate(word):
            draw.text((i*160+80, 150+j*180), ch, font=font, anchor='mm', fill=tint)
    atlas.paste(Image.open(GAME / 'signs.png').resize((1024, 1024)), (0, 1024))
    atlas.save(OUT / 'Wayfinding.png')
    verts = []
    for p, n, word in layout['blades']:
        u = np.cross([0, 1, 0], n)
        for a, b in [(-1,-1), (1,1), (1,-1), (-1,-1), (-1,1), (1,1)]:
            xyz = p + u*.72*a + np.array([0, 3.9*b, 0])
            verts.append([*xyz, *n, (words.index(word)*160+80+a*78)/1024,
                          .25-.248*b, 1., 1., 1., 1.])
    return np.array(verts, '<f4'), np.arange(len(verts)).reshape(-1, 3)


def streets():
    # Match the raised-avenue storm at 12:00 using the game's bilinear sampling.
    history = np.fromfile(GAME/'city.bin', '<f4').reshape(2, 31, 128, 128)
    rain = history[0, 24]
    for i in range(-4, 4):
        for j in range(-4, 4):
            x, z = np.meshgrid(np.union1d(np.arange(81), np.arange(2.5,80,5)) + i*80, np.union1d(np.arange(81), np.arange(2.5,80,5)) + j*80)
            gx, gz = (np.clip(a/5+63.5, 0, 126.99999) for a in (x, z))
            ix, iz = gx.astype(int), gz.astype(int)
            fx, fz = gx-ix, gz-iz
            depth = sum(rain[iz+b, ix+a] * (fx if a else 1-fx) * (fz if b else 1-fz)
                        for a in (0, 1) for b in (0, 1))
            crown = np.clip((9-abs(x))/6, 0, 1)
            h = .002*x-.00055*z+.32*crown**2*(3-2*crown) + np.maximum(depth-.012, 0)
            dz, dx = np.gradient(h, z[:,0], x[0])
            one = np.ones_like(x)
            a = np.stack([x,h,z,-dx,one,-dz,x,z,np.clip(depth/.12,0,1),one,one,one], -1)
            first = np.arange(x.size).reshape(x.shape)[:-1, :-1]
            keep = (np.abs(x[:-1,:-1] % 80 - 40) >= 29) | (np.abs((z[:-1,:-1]-32.5) % 80 - 40) >= 29)
            idx = first[keep, None] + [0,1,x.shape[1]+1,0,x.shape[1]+1,x.shape[1]]
            yield a.astype('<f4').reshape(-1, 12), idx.reshape(-1, 3)


def write_mesh(name, kind, parts):
    a = np.concatenate(parts)
    # Index identical corners, preserving UV, material and hard-normal seams.
    _, ids, inv = np.unique(a.view('V48').ravel(), return_index=True, return_inverse=True)
    verts = a[ids]
    tris = inv.reshape(-1, 3)[:, [0,2,1]].astype('<i4')
    verts[:, :3] = verts[:, :3] @ BASIS.T * 100
    verts[:, 3:6] = verts[:, 3:6] @ BASIS.T
    verts[:, 3:6] /= np.maximum(np.linalg.norm(verts[:, 3:6], axis=1, keepdims=True), 1e-8)
    # Imported bevels can contain zero-area faces after quantisation.
    a, b, c = verts[tris, :3].transpose(1, 0, 2)
    tris = tris[np.linalg.norm(np.cross(c-a, b-a), axis=1) > 1e-5]
    # Both faces of a blade sign share a housing in the source. Unreal's
    # DynamicMesh rejects duplicate faces and edges with more than two users.
    if kind == 'lamps':
        _, unique = np.unique(np.sort(tris, axis=1), axis=0, return_index=True)
        tris = tris[np.sort(unique)]
    origin = np.zeros(3) if kind in ('prop','vehicle') else np.rint((verts[:, :3].min(0)+verts[:, :3].max(0))*.5)
    verts[:, :3] -= origin
    assert np.isfinite(verts).all()
    with (OUT / (name+'.bin')).open('wb') as f:
        verts.tofile(f)
        tris.tofile(f)
    return dict(name=name, material=kind, origin=origin.tolist(), vertices=len(verts), triangles=len(tris))


def prepare():
    OUT.mkdir(parents=True, exist_ok=True)
    layout = json.loads((BUILD/'layout.json').read_text())
    parts = defaultdict(list)

    def tile(kind, v, idx):
        coords = v[idx, :3]
        center = coords.mean(1)
        x, z = center[:, 0], center[:, 2]
        # Keep the complete skyline. Cull tiny trim on background buildings.
        keep = np.ones(len(idx), bool)
        if kind == 'trim':
            size = np.linalg.norm(np.ptp(coords, axis=1), axis=1)
            keep = (np.hypot(x, z-25) < 160) | (size > 1.35)
        cell = (np.floor(x/80)+8)*32 + np.floor((z-32.5)/80)+8
        for k in np.unique(cell[keep]):
            part = idx[(cell == k) & keep]
            parts[(kind, '%03d'%k)].append(v[part].reshape(-1,12))

    with (BUILD/'geometry.bin').open('rb') as source:
        for s in layout['sections']:
            v, idx = read_section(source, s)
            kind = s['kind']
            if kind == 'prop':
                parts[(kind, s['model'])].append(v[idx].reshape(-1, 12))
                continue
            if kind == 'signs':
                v[:, 7] = .5 + v[:, 7]*.5
            tile(kind, v, idx)
    tile('signs', *blades(layout))
    for v, idx in streets():
        tile('road', v, idx)
    result = dict(spawn=position(layout['spawn']), meshes=[], instances=[], lights=[])
    for (kind, tag), chunks in sorted(parts.items()):
        name = 'SM_'+kind+'_'+tag
        if kind=='prop' and tag in MODELS:
            kind,chunks='vehicle',vehicle(tag)
        result['meshes'].append(write_mesh(name, kind, chunks))
    for model, p, *basis in layout['instances']:
        result['instances'].append(['SM_prop_'+model, position(p), rotation(basis)])
    for p, c, radius, energy in layout['lights']:
        if np.hypot(p[0], p[2]-32.5) < 115:
            result['lights'].append([position(p), c, radius*100, energy])
    result['canopies']=[[position(p),(BASIS@direction).tolist(),length*100,width*100,style]
                        for p,direction,length,width,style in layout['canopies']]
    (OUT/'scene.json').write_text(json.dumps(result, indent=1))
    print(len(result['meshes']), 'meshes,', sum(m['triangles'] for m in result['meshes']),
          'unique triangles,', len(result['instances']), 'instances,', len(result['lights']), 'lights')


if __name__ == '__main__':
    prepare()
