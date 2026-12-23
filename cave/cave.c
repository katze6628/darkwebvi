/* The only code this app puts in the game: it reads one pot of money, on the game's script thread. Nothing is written.
 *   args: the player's handle, inventory-component resolver, amount getter, pot       ret: 1 when it worked, the amount, the inventory
 * (the functions and their arguments: GTA VI Web Menu, tools/stub/cash.c) */
typedef unsigned long long u64;
typedef unsigned int u32;
struct ctx { u64 *args, *ret; int argc; };
__attribute__((force_align_arg_pointer, section(".text.cave"))) void cave(struct ctx *c) {
    u64 *a = c->args, *r = c->ret;
    r[0] = r[1] = r[2] = 0;
    u64 component = ((u64 (*)(u32))a[1])((u32)a[0]);
    if (!component) return;
    u64 inventory = *(u64 *)(component + 0x18);
    if (!inventory) return;
    r[1] = ((u64 (*)(u64, u32, u32))a[2])(inventory, 0x7c407083, (u32)a[3]);
    r[2] = inventory;
    r[0] = 1;
}
