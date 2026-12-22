/*
 * got.h — take over GOT slots of a loaded library, found by symbol name: PLT calls (DT_JMPREL)
 * and function addresses loaded from the GOT (GLOB_DAT in DT_RELA or Android's packed
 * DT_ANDROID_RELA). A slot that does not hold the expected function (another mod's wrapper,
 * other firmware) is left alone.
 *
 * Adapted from tinkerglass device/core/display/doubletap.h (Copyright (c) 2026 Zuim,
 * AGPL-3.0-or-later, https://github.com/tinkerglass-org/tinkerglass).
 * Modified by Illia Ovchynnikov, 2026: GLOB_DAT and packed relocations, slot checks, got_poke,
 * restore.
 */
#ifndef LOCALE_GOT_H
#define LOCALE_GOT_H

#include <elf.h>
#include <link.h>
#include <stdint.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

typedef struct {
    const char *sym;
    void *hook;
    void **real;   /* receives expect before any write, so a hook can call it at once */
    void *expect;  /* the function every slot of sym must hold */
    int done;      /* relocations of sym that passed (check) or were written (patch, restore) */
    int found;     /* relocations of sym */
} got_slot;

enum { GOT_CHECK, GOT_PATCH, GOT_RESTORE };

typedef struct {
    const char *lib; /* the start of the object's file name, e.g. "libew_gls.so" */
    got_slot *slots; /* ends with a NULL sym */
    int mode;
} got_patch_q;

typedef struct {
    uintptr_t addr;
    int in;
} got_relro_q;

static inline int got_relro_cb(struct dl_phdr_info *info, size_t size, void *data) {
    (void)size;
    got_relro_q *q = data;
    for (unsigned i = 0; i < info->dlpi_phnum; i++) {
        const ElfW(Phdr) *ph = &info->dlpi_phdr[i];
        uintptr_t lo = (uintptr_t)info->dlpi_addr + ph->p_vaddr;
        if (ph->p_type == PT_GNU_RELRO && q->addr >= lo && q->addr < lo + ph->p_memsz) q->in = 1;
    }
    return q->in;
}

/* 1 if addr lies in a loaded object's RELRO range: read-only after load, so got_poke may leave
 * it read-only again. */
static inline int got_in_relro(const void *addr) {
    got_relro_q q = { (uintptr_t)addr, 0 };
    dl_iterate_phdr(got_relro_cb, &q);
    return q.in;
}

/* Stores value in a pointer slot in RELRO if it holds expect. 1 = stored. */
static inline int got_poke(void **slot, void *expect, void *value) {
    if (*slot != expect || !got_in_relro(slot)) return 0;
    uintptr_t pg = (uintptr_t)sysconf(_SC_PAGESIZE);
    void *page = (void *)((uintptr_t)slot & ~(pg - 1));
    if (mprotect(page, pg, PROT_READ | PROT_WRITE)) return 0;
    __atomic_store_n(slot, value, __ATOMIC_SEQ_CST);
    mprotect(page, pg, PROT_READ); /* read-only again, as RELRO was */
    return 1;
}

/* One relocation: if it is a JUMP_SLOT / GLOB_DAT of a symbol in the list, check, patch or restore it. */
static inline void got_visit(uintptr_t base, const ElfW(Sym) *symtab, const char *strtab, got_slot *slots, int mode,
                             uint64_t r_offset, uint64_t r_info) {
    unsigned type = ELF64_R_TYPE(r_info);
    if (type != R_AARCH64_JUMP_SLOT && type != R_AARCH64_GLOB_DAT) return;
    const char *s = strtab + symtab[ELF64_R_SYM(r_info)].st_name;
    for (got_slot *sl = slots; sl->sym; sl++) {
        if (strcmp(s, sl->sym)) continue; /* every slot of the symbol */
        void **slot = (void **)(base + r_offset);
        sl->found++;
        /* a slot already holding the target counts: a relocation table may list it twice */
        if (mode == GOT_CHECK) sl->done += *slot == sl->expect && got_in_relro(slot); /* what got_poke needs */
        else if (mode == GOT_PATCH) sl->done += *slot == sl->hook || got_poke(slot, sl->expect, sl->hook);
        else sl->done += *slot == sl->expect || got_poke(slot, sl->hook, sl->expect);
        return;
    }
}

static inline int64_t got_sleb(const uint8_t **p, const uint8_t *end) {
    int64_t v = 0;
    unsigned shift = 0;
    uint8_t b;
    do {
        if (*p >= end) return 0;
        b = *(*p)++;
        v |= (int64_t)(b & 0x7f) << shift;
        shift += 7;
    } while ((b & 0x80) && shift < 64);
    if (shift < 64 && (b & 0x40)) v |= -((int64_t)1 << shift);
    return v;
}

/* Android's packed relocations (DT_ANDROID_RELA, "APS2"; bionic linker/linker_reloc_iterators.h):
 * SLEB128 groups of relocations sharing an offset delta, info or addend. */
static inline void got_visit_aps2(uintptr_t base, const ElfW(Sym) *symtab, const char *strtab, got_slot *slots,
                                  int mode, const uint8_t *p, size_t size) {
    enum { BY_INFO = 1, BY_OFFSET_DELTA = 2, BY_ADDEND = 4, HAS_ADDEND = 8 };
    const uint8_t *end = p + size;
    if (size < 4 || memcmp(p, "APS2", 4)) return;
    p += 4;
    int64_t count = got_sleb(&p, end);
    uint64_t offset = (uint64_t)got_sleb(&p, end), info = 0;
    while (count > 0 && p < end) {
        int64_t group = got_sleb(&p, end), flags = got_sleb(&p, end), delta = 0;
        if (group <= 0) return;
        if (flags & BY_OFFSET_DELTA) delta = got_sleb(&p, end);
        if (flags & BY_INFO) info = (uint64_t)got_sleb(&p, end);
        if ((flags & HAS_ADDEND) && (flags & BY_ADDEND)) got_sleb(&p, end);
        for (int64_t i = 0; i < group && count > 0; i++, count--) {
            offset += (flags & BY_OFFSET_DELTA) ? (uint64_t)delta : (uint64_t)got_sleb(&p, end);
            if (!(flags & BY_INFO)) info = (uint64_t)got_sleb(&p, end);
            if ((flags & HAS_ADDEND) && !(flags & BY_ADDEND)) got_sleb(&p, end);
            got_visit(base, symtab, strtab, slots, mode, offset, info);
        }
    }
}

static inline int got_patch_cb(struct dl_phdr_info *info, size_t size, void *data) {
    (void)size;
    got_patch_q *q = data;
    const char *path = info->dlpi_name, *base = path ? strrchr(path, '/') : NULL;
    base = base ? base + 1 : path;
    if (!base || strncmp(base, q->lib, strlen(q->lib))) return 0;
    const ElfW(Dyn) *dyn = NULL;
    for (unsigned i = 0; i < info->dlpi_phnum; i++)
        if (info->dlpi_phdr[i].p_type == PT_DYNAMIC) dyn = (const ElfW(Dyn) *)(info->dlpi_addr + info->dlpi_phdr[i].p_vaddr);
    if (!dyn) return 1;
    const ElfW(Sym) *symtab = NULL;
    const char *strtab = NULL;
    const ElfW(Rela) *jmprel = NULL, *rela = NULL;
    const uint8_t *packed = NULL;
    size_t pltrelsz = 0, relasz = 0, packedsz = 0;
    for (const ElfW(Dyn) *d = dyn; d->d_tag != DT_NULL; d++) {
        uintptr_t v = (uintptr_t)d->d_un.d_ptr;
        if (v && v < info->dlpi_addr) v += (uintptr_t)info->dlpi_addr; /* bionic: base-relative */
        if (d->d_tag == DT_SYMTAB) symtab = (const ElfW(Sym) *)v;
        else if (d->d_tag == DT_STRTAB) strtab = (const char *)v;
        else if (d->d_tag == DT_JMPREL) jmprel = (const ElfW(Rela) *)v;
        else if (d->d_tag == DT_PLTRELSZ) pltrelsz = d->d_un.d_val;
        else if (d->d_tag == DT_RELA) rela = (const ElfW(Rela) *)v;
        else if (d->d_tag == DT_RELASZ) relasz = d->d_un.d_val;
        else if (d->d_tag == 0x60000011) packed = (const uint8_t *)v;  /* DT_ANDROID_RELA */
        else if (d->d_tag == 0x60000012) packedsz = d->d_un.d_val;     /* DT_ANDROID_RELASZ */
    }
    if (!symtab || !strtab) return 1;
    /* PLT calls (JUMP_SLOT) and function addresses taken through the GOT (GLOB_DAT) */
    uintptr_t b = (uintptr_t)info->dlpi_addr;
    for (size_t r = 0; jmprel && r < pltrelsz / sizeof *jmprel; r++) got_visit(b, symtab, strtab, q->slots, q->mode, jmprel[r].r_offset, jmprel[r].r_info);
    for (size_t r = 0; rela && r < relasz / sizeof *rela; r++) got_visit(b, symtab, strtab, q->slots, q->mode, rela[r].r_offset, rela[r].r_info);
    if (packed) got_visit_aps2(b, symtab, strtab, q->slots, q->mode, packed, packedsz);
    return 1;
}

/* The number of symbols with at least one relocation, all of which passed. */
static inline int got_run(const char *lib, got_slot *slots, int mode) {
    got_patch_q q = { lib, slots, mode };
    int n = 0;
    for (got_slot *sl = slots; sl->sym; sl++) {
        sl->done = sl->found = 0;
        if (mode == GOT_PATCH) *sl->real = sl->expect;
    }
    dl_iterate_phdr(got_patch_cb, &q);
    for (got_slot *sl = slots; sl->sym; sl++) n += sl->found && sl->done == sl->found;
    return n;
}

/* Symbols whose every slot holds expect, in RELRO; nothing is written. */
static inline int got_check(const char *lib, got_slot *slots) { return got_run(lib, slots, GOT_CHECK); }

/* Symbols whose every slot was patched. */
static inline int got_patch(const char *lib, got_slot *slots) { return got_run(lib, slots, GOT_PATCH); }

/* Puts expect back in every slot that holds the hook. Symbols whose every slot holds expect again. */
static inline int got_restore(const char *lib, got_slot *slots) { return got_run(lib, slots, GOT_RESTORE); }

/* Symbols with at least one slot, after a check, patch or restore. */
static inline int got_found(const got_slot *slots) {
    int n = 0;
    for (; slots->sym; slots++) n += slots->found > 0;
    return n;
}

#endif
