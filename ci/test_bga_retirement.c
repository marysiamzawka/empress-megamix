/* Freestanding i386 fixture for completed-exit BGA ownership and release. */
typedef unsigned int u32;
typedef int s32;
typedef unsigned char u8;
typedef unsigned short u16;

#define ASSET_MEMORY_TEST
#define ASSET_SPLIT_TEXTURE
#define ASSET_WORKSPACE_ABSOLUTE 0x80000000u
#define ASSET_WORKSPACE_MASK 0x7fffffffu
#define ASSET_WORKSPACE_FLOOR 0x708000u
#define LOOP_PAD() ((void)0)

static u32 entries[4][0x228 / 4];
static u32 live, serial, freed[128], freed_count, error;
#define ASSET_ENTRIES ((u8 *)entries)
#define ASSET_ENTRY_COUNT 4

static void *asset_alloc(u32 bytes)
{
    (void)bytes;
    live++;
    return (void *)(0x1000000u + (++serial * 128u));
}

static void asset_free(void *p)
{
    u32 value = (u32)p;
    if (!p || freed_count >= 128) { error = 1; return; }
    for (u32 i = 0; i < freed_count; i++)
        if (freed[i] == value) { error = 1; return; }
    freed[freed_count++] = value;
    if (!live) { error = 1; return; }
    live--;
}

extern s32 asset_song(void), song_catalog_row(s32);
extern void asset_native_workspace(s32), asset_native_trim(u32);
extern u8 *asset_input(void *);
extern void asset_decode(void *, const void *, u32), asset_register(u32 *);
#include "../tools/offdisc/asset_memory.c"

#define CHECK(x) do { if (!(x)) return __LINE__; } while (0)

static s32 row_now;
static u32 restore_count, restore_live, restore_mask, restore_big;

s32 asset_song(void) { return row_now; }
s32 song_catalog_row(s32 song) { return song; }
void asset_native_workspace(s32 big)
{
    restore_count++;
    restore_live = live;
    restore_big = (u32)big;
    restore_mask = 0;
    for (u32 i = 0; i < ASSET_ENTRY_COUNT; i++)
        if (entries[i][0]) restore_mask |= 1u << i;
}

static void reset_fixture(void)
{
    for (u32 i = 0; i < 4; i++)
        for (u32 j = 0; j < 0x228 / 4; j++)
            entries[i][j] = 0;
    asset_parts = 0;
    asset_texture_owner = 0;
    asset_split.owner = 0;
    asset_workspace_trimmed = 0;
    live = serial = freed_count = error = 0;
    restore_count = restore_live = restore_mask = restore_big = 0;
    row_now = 44;
}

static void load_slot(u32 slot, u32 id, asset_parts_t *parts, int duplicate_sheet)
{
    u32 *entry = entries[slot];
    entry[0] = (u32)asset_alloc(128);
    entry[0x84] = id;
    entry[1] = entry[2] = entry[3] = entry[0x85] = entry[0x86] = 1;
    if (parts) {
        parts->base = (void *)entry[0];
        parts->n = 2;
        parts->sheet[0] = asset_alloc(128);
        parts->sheet[1] = duplicate_sheet ? parts->sheet[0] : asset_alloc(128);
        parts->next = asset_parts;
        asset_parts = parts;
    }
}

static int unload_entries(void)
{
    for (u32 i = 0; i < ASSET_ENTRY_COUNT; i++)
        if (entries[i][0]) {
            asset_release((void *)entries[i][0]);
            asset_failed_entry(entries[i]);
        }
    CHECK(!asset_parts && !live && !error);
    return 0;
}

static int run(void)
{
    asset_parts_t parts[3];
    for (u32 combination = 0; combination < 4; combination++) {
        reset_fixture();
        load_slot(0, 429, combination & 1 ? &parts[0] : 0, 1);
        load_slot(1, 110, 0, 0); /* shared UI remains resident */
        load_slot(2, 430, combination & 2 ? &parts[1] : 0, 1);
        load_slot(3, 463, &parts[2], 1); /* unrelated split BGA remains owned */
        asset_workspace_exit(0);
        CHECK(restore_count == 1 && !restore_big && restore_mask == 10 && restore_live == 3);
        CHECK(!entries[0][0] && !entries[2][0]);
        CHECK(!entries[0][1] && !entries[0][2] && !entries[0][3]);
        CHECK(!entries[0][0x85] && !entries[0][0x86]);
        CHECK(asset_parts == &parts[2] && !asset_parts->next && !error);
        asset_workspace_exit(0); /* repeated exit does not release twice */
        CHECK(restore_count == 2 && restore_live == 3 && !error);
        CHECK(!unload_entries());
    }

    reset_fixture();
    entries[0][0x84] = 429; entries[1][0x84] = 430; /* not allocated */
    asset_workspace_exit(0);
    CHECK(restore_count == 1 && !restore_live && !restore_mask && !error);
    load_slot(2, 430, 0, 0); /* one target container */
    asset_workspace_exit(0);
    CHECK(restore_count == 2 && !restore_live && !restore_mask && !error);

    reset_fixture();
    load_slot(0, 429, 0, 0);
    entries[1][0] = entries[0][0]; entries[1][0x84] = 110;
    asset_workspace_exit(0); /* another live slot shares the base */
    CHECK(restore_live == 1 && restore_mask == 3 && !error);
    entries[1][0] = 0;
    CHECK(!unload_entries());

    reset_fixture();
    load_slot(0, 429, 0, 0);
    entries[2][0] = entries[0][0]; entries[2][0x84] = 430;
    asset_workspace_exit(0); /* target containers share one base */
    CHECK(restore_live == 1 && restore_mask == 5 && !error);
    entries[2][0] = 0;
    CHECK(!unload_entries());

    reset_fixture();
    load_slot(0, 429, &parts[0], 1);
    load_slot(2, 430, 0, 0);
    row_now = 56; asset_workspace_exit(0);
    CHECK(restore_live == 3 && restore_mask == 5 && !error);
    row_now = 44; asset_workspace_exit(1); /* big exits preserve native lifetime */
    CHECK(restore_live == 3 && restore_mask == 5 && restore_big && !error);
    CHECK(!unload_entries());

    reset_fixture();
    asset_workspace_trimmed = 1;
    load_slot(0, 463, &parts[0], 1);
    load_slot(1, 464, 0, 0);
    row_now = 97; asset_workspace_exit(0); /* existing split-only path */
    CHECK(restore_live == 1 && restore_mask == 2 && !asset_workspace_trimmed && !error);
    CHECK(!unload_entries());

    reset_fixture();
    asset_workspace_trimmed = 1;
    load_slot(0, 429, &parts[0], 1);
    load_slot(2, 430, 0, 0);
    asset_workspace_exit(0); /* BGA retirement and old split path coexist */
    CHECK(!restore_live && !restore_mask && !asset_workspace_trimmed && !error);
    CHECK(!unload_entries());
    return 0;
}

void _start(void)
{
    int result = run();
    __asm__ volatile("int $0x80" :: "a"(1), "b"(result));
    __builtin_unreachable();
}
