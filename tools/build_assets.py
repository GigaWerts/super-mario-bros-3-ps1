#!/usr/bin/env python3
"""
Asset compiler for the PS1 port.

Reads the upstream clone's text resources (scene definitions, tilemaps) and
source PNG images from assets_src/Resources and produces a single PSX-friendly
archive (build/assets.bin) containing:

  * normalized text resource files (scene/object/tilemap descriptions)
  * per-scene texture packs: 4bpp texture pages (256x256, 16-colour CLUT)
    plus a compact rectangle->piece lookup table.

Notes:
  * Source sheets use at most 10 colours in total, so 4bpp pages fit easily.
  * Texture coordinates are 8-bit, so a piece may never end at texel 255
    (u1 = px + w must stay <= 255, same for v); each page therefore has a
    255x255 usable area.
  * Tileset textures are de-duplicated by pixel content: the tilemap indexes
    thousands of cells, but only a few hundred 16x16 tiles are unique. The
    pack stores a u16 map from source tile number to packed rect index.
"""
import os, struct
from PIL import Image
import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
SRC = os.path.join(ROOT, 'assets_src')
BUILD = os.path.join(ROOT, 'build')
USABLE = 255  # texture coordinates are 8-bit: px + w <= 255

def norm(p):
    return p.replace('\\', '/')

def parse_scene(relpath):
    tex = {}
    sprites = []
    tilemaps = []
    sec = None
    with open(os.path.join(SRC, relpath), encoding='utf-8-sig', errors='ignore') as f:
        for raw in f:
            line = raw.strip()
            if not line or line.startswith('#'):
                continue
            if line.startswith('['):
                sec = line
                continue
            t = line.split('\t')
            if sec == '[TEXTURES]' and len(t) >= 5:
                try:
                    tex[int(t[0])] = (norm(t[1]), (int(t[2]), int(t[3]), int(t[4])))
                except ValueError:
                    pass
            elif sec == '[SPRITES]' and len(t) >= 6:
                try:
                    sprites.append((int(t[0]), int(t[1]), int(t[2]), int(t[3]), int(t[4]), int(t[5])))
                except ValueError:
                    pass
            elif sec == '[TILEMAP DATA]' and len(t) >= 1 and t[0]:
                tilemaps.append(norm(t[0]))
    return tex, sprites, tilemaps

def parse_tilemap(relpath):
    vals = open(os.path.join(SRC, relpath), encoding='utf-8-sig').read().split()
    ID, rows, cols, rt, ct, total = map(int, vals[:6])
    return dict(texid=ID, rows=rows, cols=cols, tile_rows=rt, tile_cols=ct, total=total)

PACKS = [
    ('packs/intro.pak',  ['Resources/Scene/introscene.txt']),
    ('packs/world.pak',  ['Resources/Scene/worldscene.txt']),
    ('packs/level1.pak', ['Resources/Scene/World1-1/scene1.txt', 'Resources/Scene/World1-1/scene1_Extra.txt']),
    ('packs/level3.pak', ['Resources/Scene/World1-3/scene3.txt', 'Resources/Scene/World1-3/scene3_Extra.txt']),
]

TEXT_FILES = [
    'Resources/Scene/mario-sample.txt',
    'Resources/Scene/introscene.txt',
    'Resources/Scene/worldscene.txt',
    'Resources/Scene/World1-1/scene1.txt',
    'Resources/Scene/World1-1/scene1_Extra.txt',
    'Resources/Scene/World1-1/world1-1.txt',
    'Resources/Scene/World1-1/world1-1-1.txt',
    'Resources/Scene/World1-3/scene3.txt',
    'Resources/Scene/World1-3/scene3_Extra.txt',
    'Resources/Scene/World1-3/world1-3.txt',
    'Resources/Scene/World1-3/world1-3-1.txt',
    'Resources/Tilemap/world1.txt',
    'Resources/Tilemap/world1-1.txt',
    'Resources/Tilemap/world1-1-1.txt',
    'Resources/Tilemap/world1-3.txt',
    'Resources/Tilemap/world1-3-1.txt',
]

_img_cache = {}

def load_img(path):
    if path not in _img_cache:
        a = np.array(Image.open(os.path.join(SRC, path)).convert('RGBA'))
        _img_cache[path] = a
    return _img_cache[path]

def visible_mask(src, key):
    return (src[:, :, 3] >= 128) & ~((src[:, :, 0] == key[0]) & (src[:, :, 1] == key[1]) & (src[:, :, 2] == key[2]))

def rect_colors(path, l, t, r, b, key):
    a = load_img(path)
    H, W = a.shape[:2]
    l = max(0, l); t = max(0, t); r = min(W, r); b = min(H, b)
    if r <= l or b <= t:
        return set()
    c = a[t:b, l:r].reshape(-1, 4)
    vis = c[visible_mask(c.reshape(1, -1, 4), key).reshape(-1)][:, :3]
    if len(vis) == 0:
        return set()
    return set(map(tuple, np.unique(vis, axis=0).tolist()))

class Page:
    def __init__(self):
        self.colors = set()
        self.x = 0; self.y = 0; self.rowh = 0
        self.items = []  # (item, px, py, w, h)

    def room(self, w, h, colors):
        if len(self.colors | colors) > 15:
            return None
        x, y, rh = self.x, self.y, self.rowh
        if x + w > USABLE:
            x = 0; y += rh
        if x + w > USABLE or y + h > USABLE:
            return None
        return (x, y)

    def place(self, w, h, colors, pos):
        x, y = pos
        if x != self.x:
            self.x = 0; self.y = y; self.rowh = 0
        self.x = x + w
        self.rowh = max(self.rowh, h)
        self.colors |= colors
        return (x, y)

def build_pack(pack_name, scene_files):
    tex_key = {}
    tex_order = []
    sprites = []
    tile_defs = {}   # path -> (cols, total)

    for sc in scene_files:
        tex, spr, tms = parse_scene(sc)
        for tid, (path, key) in tex.items():
            if path in tex_key and tex_key[path] != key:
                print('WARN: colour key mismatch for %s' % path)
            tex_key.setdefault(path, key)
            if path not in tex_order:
                tex_order.append(path)
        for (sid, l, t, r, b, tid) in spr:
            if tid in tex:
                path = tex[tid][0]
                sprites.append((path, l, t, r, b))
        for tm in tms:
            info = parse_tilemap(tm)
            if info['texid'] not in tex:
                continue
            path = tex[info['texid']][0]
            if path in tile_defs and tile_defs[path] != (info['tile_cols'], info['total']):
                raise RuntimeError('tileset conflict for ' + path)
            tile_defs[path] = (info['tile_cols'], info['total'])

    # ---- build work items ----
    # Each item: dict(id, colors, area, w, h, kind, path, src=(x0,y0,x1,y1), pieces)
    items = []
    tile_maps = {}      # path -> list of u16 unique ids
    tileset_rect_count = {}  # path -> number of unique tile rect entries

    for path in tex_order:
        if path not in tile_defs:
            continue
        cols, total = tile_defs[path]
        key = tex_key[path]
        a = load_img(path)
        uniq = {}
        tmap = []
        for n in range(total):
            l = (n % cols) * 16; t = (n // cols) * 16
            src = a[t:t + 16, l:l + 16]
            vis = visible_mask(src, key)
            canon = np.zeros((16, 16, 4), dtype=np.uint8)
            canon[vis, :3] = src[vis, :3]
            canon[vis, 3] = 1
            k = canon.tobytes()
            u = uniq.get(k)
            if u is None:
                u = len(uniq)
                uniq[k] = u
                cols_ = set(map(tuple, np.unique(src[vis][:, :3], axis=0).tolist())) if vis.any() else set()
                if len(cols_) > 15:
                    raise RuntimeError('tile uses >15 colours: %s tile %d' % (path, n))
                items.append(dict(path=path, w=16, h=16, colors=cols_, area=256,
                                  kind='tile', src=(l, t, l + 16, t + 16), pieces=None,
                                  ref=(path, u)))
            tmap.append(u)
        tile_maps[path] = tmap
        tileset_rect_count[path] = len(uniq)

    # regular sprite rects (dedupe by path + original rect)
    seen = set()
    sprite_rect_keys = {}  # path -> list of (rect, item)
    for (path, l, t, r, b) in sprites:
        key = (path, l, t, r, b)
        if key in seen:
            continue
        seen.add(key)
        a = load_img(path)
        H, W = a.shape[:2]
        cl = max(0, l); ct = max(0, t); cr = min(W, r); cb = min(H, b)
        kkey = tex_key[path]
        pieces = []
        if cr > cl and cb > ct:
            for y0 in range(ct, cb, USABLE):
                for x0 in range(cl, cr, USABLE):
                    x1 = min(x0 + USABLE, cr); y1 = min(y0 + USABLE, cb)
                    pieces.append(dict(src=(x0, y0, x1, y1), w=x1 - x0, h=y1 - y0,
                                       sdx=x0 - cl, sdy=y0 - ct, page=-1, px=0, py=0))
        cols_ = rect_colors(path, l, t, r, b, kkey)
        if len(cols_) > 15:
            raise RuntimeError('rect uses >15 colours: %s %s' % (path, (l, t, r, b)))
        if len(pieces) > 4:
            raise RuntimeError('rect needs >4 pieces: %s %s' % (path, (l, t, r, b)))
        if not pieces:
            sprite_rect_keys.setdefault(path, []).append(((l, t, r, b), []))
            continue
        # Each piece is packed independently; the original rect maps to its pieces.
        for pi, pc in enumerate(pieces):
            items.append(dict(path=path, w=pc['w'], h=pc['h'], colors=cols_,
                              area=pc['w'] * pc['h'], kind='sprite', src=pc['src'],
                              pieces=None, ref=(key, id(pc)), _pc=pc))
        sprite_rect_keys.setdefault(path, []).append(((l, t, r, b), pieces))

    # ---- pack all pieces, biggest first ----
    pages = []
    ordered = sorted(items, key=lambda it: (-it['area'], -max(it['w'], it['h'])))
    for it in ordered:
        w, h, colors = it['w'], it['h'], it['colors']
        cands = []
        for pi, pg in enumerate(pages):
            pos = pg.room(w, h, colors)
            if pos is not None:
                cands.append((len(pg.colors | colors) - len(pg.colors), pi, pos))
        if cands:
            cands.sort(key=lambda z: (z[0], z[1]))
            _, pi, pos = cands[0]
            px, py = pages[pi].place(w, h, colors, pos)
        else:
            pg = Page(); pages.append(pg); pi = len(pages) - 1
            pos = pg.room(w, h, colors); px, py = pg.place(w, h, colors, pos)
        pages[pi].items.append((it, px, py, w, h))
        if it['kind'] == 'sprite':
            pc = it['_pc']; pc['page'] = pi; pc['px'] = px; pc['py'] = py
        else:
            it['packed'] = (pi, px, py)

    if len(pages) > 24:
        raise RuntimeError('pack %s needs %d pages (max 24)' % (pack_name, len(pages)))

    # ---- rasterize pages ----
    npages = len(pages)
    palettes = []
    pixmaps = []
    for pi, pg in enumerate(pages):
        cols_sorted = sorted(pg.colors)
        pal = [(0, 0, 0)] + cols_sorted
        while len(pal) < 16:
            pal.append((0, 0, 0))
        rgb_to_idx = {c: i + 1 for i, c in enumerate(cols_sorted)}
        pm = np.zeros((256, 256), dtype=np.uint8)
        for (it, px, py, w, h) in pg.items:
            x0, y0, x1, y1 = it['src']
            src = load_img(it['path'])[y0:y1, x0:x1]
            key = tex_key[it['path']]
            vis = visible_mask(src, key)
            sub = np.zeros((h, w), dtype=np.uint8)
            if vis.any():
                vc = src[vis][:, :3]
                packed = (vc[:, 0].astype(np.uint32) << 16) | (vc[:, 1].astype(np.uint32) << 8) | vc[:, 2].astype(np.uint32)
                uniq, inv = np.unique(packed, return_inverse=True)
                idxs = np.array([rgb_to_idx.get((int(u) >> 16, (int(u) >> 8) & 255, int(u) & 255), 0) for u in uniq], dtype=np.uint8)[inv]
                sub[vis] = idxs
            pm[py:py + h, px:px + w] = sub
        palettes.append(pal)
        pixmaps.append(pm)

    # ---- serialise pack ----
    out = bytearray()
    out += b'PAK1'
    out += struct.pack('<IIIII', 0, 0, 0, 0, 0)
    pages_off = len(out)
    for pi in range(npages):
        pal = palettes[pi]
        # PS1 colour: 0bbbbbgggggrrrrr, STP bit 15 set for opaque entries
        out += struct.pack('<16H', *[0 if i == 0 else (0x8000 | ((b >> 3) << 10) | ((g >> 3) << 5) | (r >> 3)) for i, (r, g, b) in enumerate(pal)])
        pm = pixmaps[pi]
        packed = (pm[:, 0::2] & 0x0F) | ((pm[:, 1::2] & 0x0F) << 4)
        out += packed.tobytes()
    tex_off = len(out)

    tex_entries = []
    for path in tex_order:
        is_ts = path in tile_defs
        t_unique = 0
        rlist = []  # (l,t,r,b,pieces)
        if is_ts:
            cols, total = tile_defs[path]
            t_unique = tileset_rect_count[path]
            # unique tile rect entries first
            for u in range(t_unique):
                # find item
                pass
            # collect unique tile items by u index
            tile_items = {it['ref'][1]: it for it in items if it['kind'] == 'tile' and it['path'] == path}
            for u in range(t_unique):
                pgx, pxx, pyy = tile_items[u]['packed']
                rlist.append((0, 0, 16, 16, [dict(page=pgx, px=pxx, py=pyy, w=16, h=16, sdx=0, sdy=0)]))
        for (rc, pieces) in sprite_rect_keys.get(path, []):
            rlist.append((rc[0], rc[1], rc[2], rc[3], pieces))
        tex_entries.append((path, 1 if is_ts else 0, tile_defs.get(path, (0, 0))[0],
                            tile_defs.get(path, (0, 0))[1], t_unique, rlist, tile_maps.get(path)))

    for (path, kind, cols, total, t_unique, rlist, tmap) in tex_entries:
        nb = path.encode('ascii')
        assert len(nb) < 40, nb
        out += nb.ljust(40, b'\x00')
        out += struct.pack('<BBHHHH', kind, 0, cols, total, t_unique, len(rlist))
        out += struct.pack('<HI', 0, 0)  # pad to 56 bytes, 4-byte aligned entries
        for (l, t, r, b, pieces) in rlist:
            pcs = pieces if pieces else []
            out += struct.pack('<hhhhBBH', l, t, r, b, len(pcs), 0, 0)
            for k in range(4):
                if k < len(pcs):
                    pc = pcs[k]
                    out += struct.pack('<BBBBHHHH', pc['page'], 0, pc['px'], pc['py'], pc['w'], pc['h'], pc['sdx'], pc['sdy'])
                else:
                    out += struct.pack('<BBBBHHHH', 0, 0, 0, 0, 0, 0, 0, 0)
        if tmap is not None:
            out += struct.pack('<%dH' % len(tmap), *tmap)
            out += b'\x00' * ((-len(tmap) * 2) % 4)  # keep entries 4-byte aligned
    struct.pack_into('<IIIII', out, 4, npages, len(tex_entries), pages_off, tex_off, len(out))
    return bytes(out), npages, len(tex_entries)

def main():
    os.makedirs(BUILD, exist_ok=True)
    assets = []
    for rel in TEXT_FILES:
        with open(os.path.join(SRC, rel), 'rb') as f:
            data = f.read()
        if data.startswith(b'\xef\xbb\xbf'):
            data = data[3:]
        data = data.replace(b'\r\n', b'\n').replace(b'\r', b'\n')
        assets.append((rel, data))
    for name, scenes in PACKS:
        data, npages, ntex = build_pack(name, scenes)
        print('%-18s pages=%2d textures=%2d size=%d' % (name, npages, ntex, len(data)))
        assets.append((name, data))

    HDR_SECTORS = 4
    entries = []
    blob = bytearray()
    cur_sector = HDR_SECTORS
    for name, data in assets:
        nb = name.encode('ascii')
        assert len(nb) < 48
        nsect = (len(data) + 2047) // 2048
        entries.append((nb, cur_sector, len(data)))
        blob += data
        blob += b'\x00' * (nsect * 2048 - len(data))
        cur_sector += nsect
    hdr = bytearray(2048 * HDR_SECTORS)
    hdr[0:4] = b'PSX3'
    struct.pack_into('<II', hdr, 4, 1, len(entries))
    off = 12
    for nb, sec, size in entries:
        hdr[off:off + 48] = nb.ljust(48, b'\x00')
        struct.pack_into('<II', hdr, off + 48, sec, size)
        off += 56
    with open(os.path.join(BUILD, 'assets.bin'), 'wb') as f:
        f.write(hdr)
        f.write(blob)
    total = HDR_SECTORS * 2048 + len(blob)
    print('assets.bin: %d entries, %d bytes (%.2f MB)' % (len(entries), total, total / 1048576.0))
    with open(os.path.join(BUILD, 'assets_index.txt'), 'w') as f:
        for (nb, sec, size) in entries:
            f.write('%-50s sector %5d size %8d\n' % (nb.decode(), sec, size))

if __name__ == '__main__':
    main()
