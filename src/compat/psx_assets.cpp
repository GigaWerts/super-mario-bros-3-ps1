#include "psx_assets.h"
#include "psx_compat.h"
#include <psxcd.h>
#include <psxgpu.h>

/* ---------------- CD archive ---------------- */
struct AssetEntry {
    char name[48];
    uint32_t sector;
    uint32_t size;
};

static CdlFILE g_arch_file;
static bool g_arch_ok = false;
static uint32_t g_arch_sector = 0;
static AssetEntry g_entries[48];
static int g_nentries = 0;

/* Static buffers (kept out of the small PS1 heap) */
static uint8_t g_hdr_buf[4096] __attribute__((aligned(4)));
static uint8_t g_small_buf[16384] __attribute__((aligned(4)));
static uint8_t g_page_buf[36864] __attribute__((aligned(4)));
static uint8_t g_tex_buf[65536] __attribute__((aligned(4)));
static uint32_t g_tex_size = 0;

uint16_t psxPageTpage[PSX_MAX_PAGES];
uint16_t psxPageClut[PSX_MAX_PAGES];
int psxPackNPages = 0;
int psxPackLoaded = 0;

static bool cd_read_sectors(uint32_t abs_sector, uint32_t nsect, void* buf) {
    CdlLOC loc;
    CdIntToPos((int)abs_sector, &loc);
    CdControl(CdlSetloc, &loc, 0);
    if (!CdRead((int)nsect, (uint32_t*)buf, CdlModeSpeed)) return false;
    if (CdReadSync(0, 0) < 0) return false;
    return true;
}

void psx_normpath(const char* in, char* out, int outsz) {
    int i = 0;
    if (outsz <= 0) return;
    for (; in[i] && i < outsz - 1; i++) out[i] = (in[i] == '\\') ? '/' : in[i];
    out[i] = 0;
}

static const AssetEntry* arch_find(const char* name) {
    for (int i = 0; i < g_nentries; i++)
        if (strcmp(g_entries[i].name, name) == 0) return &g_entries[i];
    return 0;
}

/* Reads len bytes at byte offset off of an archive entry into dst. */
static bool arch_read(const AssetEntry* e, uint32_t off, void* dst, uint32_t len) {
    if (!e || off + len > e->size) return false;
    uint8_t* out = (uint8_t*)dst;
    while (len) {
        uint32_t abs_byte = (g_arch_sector + e->sector) * 2048 + off;
        uint32_t sec = abs_byte / 2048;
        uint32_t skip = abs_byte % 2048;
        uint32_t want = len;
        uint32_t maxchunk = sizeof(g_small_buf) - skip;
        if (want > maxchunk) want = maxchunk;
        uint32_t ns = (skip + want + 2047) / 2048;
        if (!cd_read_sectors(sec, ns, g_small_buf)) return false;
        memcpy(out, g_small_buf + skip, want);
        out += want; off += want; len -= want;
    }
    return true;
}

void assets_init() {
    g_arch_ok = false;
    g_nentries = 0;
    CdInit();
    if (!CdSearchFile(&g_arch_file, "\\ASSETS.BIN;1")) return;
    g_arch_sector = (uint32_t)CdPosToInt(&g_arch_file.pos);
    uint32_t ns = (g_arch_file.size + 2047) / 2048;
    if (ns > 2) ns = 2;
    if (!cd_read_sectors(g_arch_sector, ns, g_hdr_buf)) return;
    if (memcmp(g_hdr_buf, "PSX3", 4) != 0) return;
    uint32_t count = *(uint32_t*)(g_hdr_buf + 8);
    if (count > 48) count = 48;
    for (uint32_t i = 0; i < count; i++) {
        const uint8_t* p = g_hdr_buf + 12 + i * 56;
        memcpy(g_entries[i].name, p, 48);
        g_entries[i].name[47] = 0;
        g_entries[i].sector = *(const uint32_t*)(p + 48);
        g_entries[i].size = *(const uint32_t*)(p + 52);
    }
    g_nentries = (int)count;
    g_arch_ok = true;
}

void* psx_asset_load(const char* normalized_name, unsigned* out_size) {
    if (out_size) *out_size = 0;
    if (!g_arch_ok) return 0;
    const AssetEntry* e = arch_find(normalized_name);
    if (!e) return 0;
    unsigned sz = e->size;
    uint8_t* buf = (uint8_t*)malloc(sz + 4);
    if (!buf) return 0;
    /* read via a temporary static buffer to keep heap small for big files */
    uint32_t done = 0;
    while (done < sz) {
        uint32_t chunk = sz - done;
        if (chunk > sizeof(g_small_buf)) chunk = sizeof(g_small_buf);
        /* arch_read can handle arbitrary chunks but re-copies; small files fit */
        if (!arch_read(e, done, buf + done, chunk)) { free(buf); return 0; }
        done += chunk;
    }
    buf[sz] = 0; buf[sz + 1] = 0; buf[sz + 2] = 0; buf[sz + 3] = 0;
    if (out_size) *out_size = sz;
    return buf;
}

/* ---------------- Texture pack loader ---------------- */

bool psx_pack_load(const char* name) {
    psxPackLoaded = 0;
    if (!g_arch_ok) return false;
    const AssetEntry* e = arch_find(name);
    if (!e) return false;
    uint8_t hdr[32];
    if (!arch_read(e, 0, hdr, 24)) return false;
    if (memcmp(hdr, "PAK1", 4) != 0) return false;
    uint32_t npages = *(uint32_t*)(hdr + 4);
    uint32_t ntex   = *(uint32_t*)(hdr + 8);
    uint32_t pages_off = *(uint32_t*)(hdr + 12);
    uint32_t tex_off   = *(uint32_t*)(hdr + 16);
    uint32_t total     = *(uint32_t*)(hdr + 20);
    (void)ntex;
    if (npages > PSX_MAX_PAGES) return false;
    if (total - tex_off > sizeof(g_tex_buf)) return false;

    DrawSync(0);

    for (uint32_t i = 0; i < npages; i++) {
        uint32_t off = pages_off + i * 32800;
        uint32_t abs_byte = (g_arch_sector + e->sector) * 2048 + off;
        uint32_t sec = abs_byte / 2048;
        uint32_t skip = abs_byte % 2048;
        uint32_t ns = (skip + 32800 + 2047) / 2048;
        if (skip + 32800 > sizeof(g_page_buf)) return false;
        if (!cd_read_sectors(sec, ns, g_page_buf)) return false;
        memmove(g_page_buf, g_page_buf + skip, 32800);
        int hx = 256 + (int)(i % 12) * 64;
        int vy = (int)(i / 12) * 256;
        int cx = (int)(i % 16) * 16;
        int cy = 480 + (int)(i / 16);
        RECT prect = { (short)hx, (short)vy, 64, 256 };
        RECT crect = { (short)cx, (short)cy, 16, 1 };
        LoadImage(&crect, (uint32_t*)g_page_buf);
        LoadImage(&prect, (uint32_t*)(g_page_buf + 32));
        psxPageTpage[i] = (uint16_t)getTPage(0, 0, hx, vy);
        psxPageClut[i] = (uint16_t)getClut(cx, cy);
    }
    if (!arch_read(e, tex_off, g_tex_buf, total - tex_off)) return false;
    g_tex_size = total - tex_off;
    psxPackNPages = (int)npages;
    psxPackLoaded = 1;
    return true;
}

const PsxTexEntry* psx_pack_find_texture(const char* normalized_path) {
    if (!psxPackLoaded) return 0;
    const uint8_t* p = g_tex_buf;
    const uint8_t* end = g_tex_buf + g_tex_size;
    while (p + sizeof(PsxTexEntry) <= end) {
        const PsxTexEntry* e = (const PsxTexEntry*)p;
        if (strncmp(e->name, normalized_path, 39) == 0 && (e->name[39] == 0 || normalized_path[39] == 0))
            return e;
        uint32_t esz = (uint32_t)sizeof(PsxTexEntry) + (uint32_t)e->nrects * (uint32_t)sizeof(PsxRectEntry);
        if (e->kind == 1) esz += ((uint32_t)e->tile_total * 2 + 3) & ~3u;
        const uint8_t* next = p + esz;
        if (next > end) break;
        p = next;
    }
    return 0;
}

const PsxRectEntry* psx_tex_find_rect(const PsxTexEntry* e, int l, int t, int r, int b) {
    if (!e) return 0;
    const PsxRectEntry* rects = (const PsxRectEntry*)((const uint8_t*)e + sizeof(PsxTexEntry));
    for (unsigned i = e->tile_unique; i < e->nrects; i++) {
        const PsxRectEntry* re = &rects[i];
        if (re->l == l && re->t == t && re->r == r && re->b == b) return re;
    }
    return 0;
}

/* ---------------- std::ifstream over the archive ---------------- */

namespace std {

ifstream::ifstream() : buf_(0), size_(0), pos_(0), ok_(false), opened_(false) {}
ifstream::~ifstream() { close(); }
void ifstream::close() {
    if (buf_) { free(buf_); buf_ = 0; }
    size_ = 0; pos_ = 0; ok_ = false; opened_ = false;
}
void ifstream::open(const char* path) {
    close();
    char norm[160];
    psx_normpath(path, norm, sizeof(norm));
    unsigned sz = 0;
    buf_ = (char*)psx_asset_load(norm, &sz);
    if (!buf_) { ok_ = false; opened_ = false; return; }
    size_ = sz; pos_ = 0; ok_ = true; opened_ = true;
}
bool ifstream::getline(char* out, int maxn) {
    if (!buf_ || maxn <= 1) return false;
    if (pos_ >= size_) return false;
    int n = 0;
    while (pos_ < size_ && n < maxn - 1) {
        char c = buf_[pos_++];
        if (c == '\n') break;
        if (c == '\r') continue;
        out[n++] = c;
    }
    out[n] = 0;
    return true;
}
ifstream& ifstream::operator>>(int& v) {
    if (!buf_) return *this;
    while (pos_ < size_ && (buf_[pos_] == ' ' || buf_[pos_] == '\t' || buf_[pos_] == '\n' || buf_[pos_] == '\r')) pos_++;
    int sign = 1;
    if (pos_ < size_ && (buf_[pos_] == '-' || buf_[pos_] == '+')) { if (buf_[pos_] == '-') sign = -1; pos_++; }
    int val = 0; bool any = false;
    while (pos_ < size_ && buf_[pos_] >= '0' && buf_[pos_] <= '9') { val = val * 10 + (buf_[pos_] - '0'); pos_++; any = true; }
    if (!any) { ok_ = false; v = 0; return *this; }
    v = val * sign;
    return *this;
}
ifstream& ifstream::operator>>(float& v) {
    if (!buf_) return *this;
    while (pos_ < size_ && (buf_[pos_] == ' ' || buf_[pos_] == '\t' || buf_[pos_] == '\n' || buf_[pos_] == '\r')) pos_++;
    char tmp[32]; int n = 0;
    while (pos_ < size_ && n < 30) {
        char c = buf_[pos_];
        if ((c >= '0' && c <= '9') || c == '.' || c == '-' || c == '+') { tmp[n++] = c; pos_++; }
        else break;
    }
    tmp[n] = 0;
    v = (float)atof(tmp);
    return *this;
}

} // namespace std
