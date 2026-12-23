/* The only code Mechanic puts in the game. phoned writes it into a block of its own code space, and phone_native runs it
 * on the game's script thread like a native: cave(ctx), ctx = {args, results, argc}.
 *
 * It bridges to three ordinary functions of the game, which take pointers and so can't be called through phone_native.
 * Their addresses come in as arguments: nothing in here depends on the game's version, and tests/ runs these exact
 * bytes on a PC. Position independent, no data of its own (code space is execute-only), integer registers only.
 *
 *   op 1  create  args: fn, model, x, y, z, heading (floats)        ret: status, function result
 *   op 2  ref     args: fn, entity, its handle                      ret: ref[2], 1 when it worked
 *   op 3  delete  args: entity-of-ref, delete, vehicle-ped-is-in, ped ref[2], vehicle ref[2]
 *                 ret: 0 it was gone already, 1 deleted, 2 the player is in it (left alone)
 *   op 4  look    args: entity-of-ref, data-of-handle, vehicle ref[2]
 *                 ret: entity (0: gone), its customization data, its handle
 * The workshop's ops search the game's own tables here, on the game's side: from the app every small read is a trip
 * through the kernel, and there are tens of thousands of entries. They share a block of the game's heap:
 *   +0 u32 paint[10], wheels[10], want[10] (kinds of parts), +128: tokens in / results out
 * A part comes out as struct part (24 bytes).
 *   op 5  texts   args: text-of-label, label table, block, n (1..32)
 *                 +128 u32 label[32] (of parts), then char text[32][48] (filled in; empty when the game has none)
 *   op 6  scan    args: what, table, base, entry type, start, how many, block, bytes for results, key
 *                 what 0: parts of the first `key` kinds in want; 1: colours (4 x u32: id, rgb, family, kind);
 *                 2: tokens the kits for car model `key` take; 3: tokens in preset `key`; 4: ids of model `key`'s kits
 *                 ret: where to go on, results, entries in the table
 *   op 7  parts   args: table, base, entry type, block, n (1..256): +128 u32 token[256], then struct part[256]
 *   op 8  fit     args: entity-of-ref, fit, block, n (1..64): +128 {u64 vehicle ref[2], u32 token, u32}[64]
 *                 ret: how many were called (vehicles that are gone are left out)
 */
typedef unsigned long long u64;
typedef unsigned int u32;
typedef unsigned char u8;
struct ctx { u64 *args, *ret; int argc, pad; u64 scratch[6]; };
#define ZERO(x) do { void *d_ = (x); u64 n_ = sizeof(x) / 8; \
    __asm__ volatile("rep stosq" : "+D"(d_), "+c"(n_) : "a"(0ull) : "memory"); } while (0)
#define AT32(b, off) (*(u32 *)((u8 *)(b) + (off)))

struct part { u32 token, kind, label, extra; u64 flags; };     /* extra: a paint's colour, or a wheel's bolts + 1 */
#define INLINE static inline __attribute__((always_inline))
#define P(b, off) (*(u8 **)((u8 *)(b) + (off)))
INLINE int in(const u32 *list, u32 n, u32 v) { for (u32 i = 0; i < n; i++) if (list[i] == v) return 1; return 0; }
INLINE void part_of(const u8 *e, const u8 *d, const u32 *kinds, struct part *p) {
    p->token = AT32(e, 0x1c); p->kind = AT32(d, 0x0c); p->label = AT32(d, 0x10); p->flags = *(u64 *)(d + 0x40); p->extra = 0;
    if (in(kinds, 10, p->kind)) {
        u8 **refs = (u8 **)P(e, 0x30), *link = refs ? refs[e[0x70]] : 0, *ref = link ? P(link, 0x10) : 0;
        if (ref && (*(u64 *)ref == 0xa514238 || *(u64 *)ref == 0xa5141b8)) p->extra = AT32(ref, 0x10);
    } else if (in(kinds + 10, 10, p->kind)) {
        u32 n = AT32(e, 0x48), k = e[0x71], *t = (u32 *)P(e, 0x50);
        p->extra = 1;
        if (t && n < 256) for (; k < n; k++) p->extra += t[k] == 16;
    }
}

__attribute__((force_align_arg_pointer, section(".text.cave"))) void cave(struct ctx *c) {
    u64 *a = c->args, *r = c->ret;
    r[0] = r[1] = r[2] = 0;
    if (a[0] == 1) {
        u64 req[32], out[32]; int status = 0;
        ZERO(req); ZERO(out);
        req[0] = a[2];
        AT32(req, 0x1c) = 0xffffffff;
        AT32(req, 0x20) = (u32)a[3]; AT32(req, 0x24) = (u32)a[4]; AT32(req, 0x28) = (u32)a[5];
        AT32(req, 0x30) = (u32)a[6];
        ((u8 *)req)[0x3a] = 1; ((u8 *)req)[0x45] = 1;
        AT32(req, 0x54) = 0x40400000;                /* 3.0f */
        int v = ((int (*)(void *, void *, int *))a[1])(req, out, &status);
        r[0] = (u32)status; r[1] = (u32)v;
    } else if (a[0] == 2) {
        u8 *e = (u8 *)a[2]; u64 ref[4];
        ZERO(ref);
        if (e[0x30] != 2 || AT32(e, 0x9c) != (u32)a[3]) return;     /* not a vehicle, or not that one any more */
        ((void (*)(void *, u64 *, int))a[1])(e, ref, 2);
        r[0] = ref[0]; r[1] = ref[1]; r[2] = 1;
    } else if (a[0] == 3) {
        u64 veh[4], args[4], in[4]; struct ctx n[1];
        ZERO(veh); ZERO(args); ZERO(in); ZERO(n);
        veh[0] = a[6]; veh[1] = a[7];
        u8 *(*entity)(u64 *) = (u8 *(*)(u64 *))a[1];
        u8 *e = entity(veh);
        if (!e || e[0x30] != 2) return;
        args[0] = a[4]; args[1] = a[5];
        n->args = args; n->ret = in; n->argc = 3;
        ((void (*)(struct ctx *))a[3])(n);
        if ((in[0] | in[1]) && entity(in) == e) { r[0] = 2; return; }
        ((void (*)(void *))a[2])(e);
        r[0] = 1;
    } else if (a[0] == 4) {
        u64 veh[4];
        ZERO(veh);
        veh[0] = a[3]; veh[1] = a[4];
        u8 *e = ((u8 *(*)(u64 *))a[1])(veh);
        if (!e || e[0x30] != 2) return;
        u32 h = AT32(e, 0x9c);
        r[1] = ((u64 (*)(u32))a[2])(h);
        r[0] = (u64)e; r[2] = h;
    } else if (a[0] == 5) {
        u8 *t = *(u8 **)a[2], *rows = t ? P(t, 0x110) : 0, *b = (u8 *)a[3] + 128; u32 n = (u32)a[4];
        for (u32 i = 0; i < n && i < 32; i++) {
            u32 want = AT32(b, 4 * i), label = 0, k = 0;
            int lo = 0, hi = want && rows ? *(unsigned short *)(t + 0x118) - 1 : -1;
            while (lo <= hi) {
                int m = (lo + hi) >> 1; u8 *row = rows + (u64)(u32)m * 0x30; u32 v = AT32(row, 0);
                if (v == want) {
                    u8 *x = P(row, 0x10); u32 c = *(unsigned short *)(row + 0x18);
                    if (x) for (u32 q = 0; q < c && q < 16 && !label; q++, x += 0x18)
                        if (AT32(x, 0) == 0x73186832 && *(unsigned short *)(x + 0x10) && P(x, 8)) label = AT32(P(x, 8), 0);
                    break;
                }
                if (v < want) lo = m + 1; else hi = m - 1;
            }
            u64 lang[2];
            ZERO(lang);
            lang[0] = 0xffffffff00000000ull;
            const u8 *s = label ? ((const u8 *(*)(u64 *, u32))a[1])(lang, label) : 0;
            u8 *to = b + 128 + 48 * i;
            if (s) for (; k < 47 && s[k]; k++) to[k] = s[k];
            to[k] = 0;
        }
        r[0] = 1;
    } else if (a[0] == 6) {
        u8 *t = *(u8 **)a[2], *base = *(u8 **)a[3], *b = (u8 *)a[7]; u32 *list = t ? (u32 *)P(t, 0x18) : 0;
        u32 total = t ? AT32(t, 0x14) : 0, at = (u32)a[5], end = at + (u32)a[6], room = (u32)a[8], got = 0; u64 key = a[9];
        const u32 *kinds = (const u32 *)b; u8 *out = b + 128;
        if (!list || !base || total > 200000) return;
        for (; at < total && at < end; at++) {
            u8 *e = base + list[at];
            if (!list[at] || *(u64 *)e != a[4]) continue;
            u8 *d = P(e, 0x10);
            if (!d) continue;
            if (a[1] == 0) {
                if (e[0x19] != 1 || !in(kinds + 20, (u32)key, AT32(d, 0x0c))) continue;
                if ((got + 1) * sizeof(struct part) > room) break;
                part_of(e, d, kinds, (struct part *)out + got++);
            } else if (a[1] == 1) {
                if ((got + 1) * 16 > room) break;
                u32 *o = (u32 *)out + 4 * got++;
                o[0] = AT32(e, 0x1c); o[1] = (u32)d[0x14] << 16 | (u32)d[0x15] << 8 | d[0x16]; o[2] = AT32(d, 0x18); o[3] = AT32(d, 0x1c);
            } else {
                int kit = a[1] != 3;
                if (kit ? e[0x19] != 1 || *(u64 *)(e + 0x28) != key : AT32(e, 0x1c) != (u32)key) continue;
                if (a[1] == 4) {
                    if ((got + 1) * 4 > room) break;
                    ((u32 *)out)[got++] = AT32(e, 0x1c);
                    continue;
                }
                u32 n = AT32(d, kit ? 0x20 : 0x28), *ids = (u32 *)P(d, kit ? 0x28 : 0x30);
                if (!ids || n > 4096) continue;
                if ((got + n) * 4 > room) { if (got) break; n = room / 4; }
                for (u32 i = 0; i < n; i++) ((u32 *)out)[got++] = ids[i];
            }
        }
        r[0] = at; r[1] = got; r[2] = total;
    } else if (a[0] == 7) {
        u8 *t = *(u8 **)a[1], *base = *(u8 **)a[2], *b = (u8 *)a[4]; u32 *list = t ? (u32 *)P(t, 0x18) : 0, n = (u32)a[5];
        u32 total = t ? AT32(t, 0x14) : 0;
        struct part *out = (struct part *)(b + 128 + 1024);
        if (!list || !base || total > 200000) return;
        for (u32 i = 0; i < n && i < 256; i++) {
            u32 want = AT32(b, 128 + 4 * i); int lo = 0, hi = (int)total - 1;
            out[i].token = 0;
            while (lo <= hi) {
                int m = (lo + hi) >> 1; u32 off = list[m], v = off ? AT32(base + off, 0x1c) : 0;
                if (v == want) {
                    u8 *e = base + off, *d = off ? P(e, 0x10) : 0;
                    if (d && *(u64 *)e == a[3] && e[0x19] == 1) part_of(e, d, (const u32 *)b, &out[i]);
                    break;
                }
                if (v < want) lo = m + 1; else hi = m - 1;
            }
        }
        r[0] = 1; r[1] = total;
    } else if (a[0] == 8) {
        u64 veh[4], args[4], out[4]; struct ctx n[1]; u64 *w = (u64 *)(a[3] + 128);
        for (u32 i = 0; i < (u32)a[4] && i < 64; i++, w += 3) {
            ZERO(veh); ZERO(args); ZERO(out); ZERO(n);
            veh[0] = args[0] = w[0]; veh[1] = args[1] = w[1]; args[2] = (u32)w[2];
            u8 *e = ((u8 *(*)(u64 *))a[1])(veh);
            if (!e || e[0x30] != 2) continue;
            n->args = args; n->ret = out; n->argc = 3;
            ((void (*)(struct ctx *))a[2])(n);
            r[0]++;
        }
    }
}
