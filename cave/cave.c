/* The only code this app puts in the game (next to car/'s): it reads one pot of money, or makes a reference to someone,
 * on the game's script thread. Nothing is written.
 *   three args: make-reference, a person, their id                ret: the reference (2), 1 when it worked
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
    u64 component = ((u64 (*)(u32))a[1])((u32)a[0]);
    if (!component) return;
    u64 inventory = *(u64 *)(component + 0x18);
    if (!inventory) return;
    r[1] = ((u64 (*)(u64, u32, u32))a[2])(inventory, 0x7c407083, (u32)a[3]);
    r[2] = inventory;
    r[0] = 1;
}
