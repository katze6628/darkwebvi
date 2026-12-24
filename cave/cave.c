/* The only code this app puts in the game (next to car/'s): it reads one pot of money, or makes a reference to someone,
 * on the game's script thread. Nothing is written.
 *   three args: make-reference, a person, their id                ret: the reference (2), 1 when it worked
 *   twelve: a native, a person (2), and the request it wants a pointer to (9)     ret: what it says, 1
 *   four:
 *   args: the player's handle, inventory-component resolver, amount getter, pot       ret: 1 when it worked, the amount, the inventory
 * (the functions and their arguments: GTA VI Web Menu, tools/stub/cash.c) */
typedef unsigned long long u64;
typedef unsigned int u32;
struct ctx { u64 *args, *ret; int argc; };
__attribute__((force_align_arg_pointer, section(".text.cave"))) void cave(struct ctx *c) {
    u64 *a = c->args, *r = c->ret;
    r[0] = r[1] = r[2] = 0;
    if (c->argc == 3) {                                             /* a reference to someone */
        unsigned char *e = (unsigned char *)a[1]; u64 ref[4];
        { void *d = ref; u64 n = 4; __asm__ volatile("rep stosq" : "+D"(d), "+c"(n) : "a"(0ull) : "memory"); }
        if (e[0x30] != 3 || *(u32 *)(e + 0x9c) != (u32)a[2]) return;    /* not a person, or not that one any more */
        ((void (*)(void *, u64 *, int))a[0])(e, ref, 2);
        r[0] = ref[0]; r[1] = ref[1]; r[2] = 1;
        return;
    }
    if (c->argc == 12) {                                            /* a native that wants a pointer: ours, on the stack, while it runs */
        u64 q[12] __attribute__((aligned(16))), out[4]; struct ctx n;
        { void *d = q; u64 k = 12; __asm__ volatile("rep stosq" : "+D"(d), "+c"(k) : "a"(0ull) : "memory"); }
        { void *d = q; const void *s = a + 3; u64 k = 9; __asm__ volatile("rep movsq" : "+D"(d), "+S"(s), "+c"(k) : : "memory"); }
        { void *d = out; u64 k = 4; __asm__ volatile("rep stosq" : "+D"(d), "+c"(k) : "a"(0ull) : "memory"); }
        u64 with[4]; with[0] = a[1]; with[1] = a[2]; with[2] = (u64)q; with[3] = 0;
        n.args = with; n.ret = out; n.argc = 3;
        ((void (*)(struct ctx *))a[0])(&n);
        r[0] = out[0]; r[1] = 1;
        return;
    }
    u64 component = ((u64 (*)(u32))a[1])((u32)a[0]);
    if (!component) return;
    u64 inventory = *(u64 *)(component + 0x18);
    if (!inventory) return;
    r[1] = ((u64 (*)(u64, u32, u32))a[2])(inventory, 0x7c407083, (u32)a[3]);
    r[2] = inventory;
    r[0] = 1;
}
