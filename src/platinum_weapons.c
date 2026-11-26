/* Platinum Weapons: a native OpenRAC mod for Ratchet & Clank: Going Commando
 * (NTSC-U v1.01, NTSC-U v2.00 Greatest Hits, PAL).
 *
 *   - Platinum flag: one bit per weapon item, kept per save by its clock in the mod's data folder
 *     (NG++'s way; the book of saves below). A weapon is Platinum while it is owned, at its second
 *     version or later, and its bit is set. The Platinum Weapons Vendor on Todano sets the bits
 *     (vendor()).
 *   - Platinum look: weapon_look (interface 1.29) for the weapon's shots, blasts and effects, and
 *     moby_material (1.23) on its gun, bots and turrets, re-sent every tick so it is the last one set
 *     on each moby: Platinum wins over NG++'s colours. Platinum Weapons goes below NG++ in the Mods
 *     tab (loaded after it).
 *   - Platinum names: the name fields of a Platinum weapon's row (+0x08, +0x48) get "Platinum " in
 *     front of whatever the text chain gives (NG++'s tier name included), as guest_text (1.22); in
 *     the quick select the mod draws the name on two lines with the game's own scaled font call.
 *   - Each Platinum weapon's effect (the effects section), and per weapon two settings: its effects
 *     off, its visuals off.
 *   - Slim Cognito's weapon mods in raritanium (shop()), and the Platinum Bolt Slim Refund setting.
 *   - Raritanium x3 on Tabora (8) and Grelbin (19), and a slower, tougher Mining Vehicle.
 *
 * Sources: rac2-decomp, NG++'s discs.h for the per-disc globals, the level data read from each disc.
 */
#include <stddef.h>
#include <stdint.h>

#ifndef OPENRAC_MOD_TARGET_MINOR /* the build sets it from the manifest's "api" */
#define OPENRAC_MOD_TARGET_MINOR 16
#endif
#include "openrac/openrac_mod.h"
#include "openrac/games/rac2.h"

OPENRAC_MOD_DEFINE("rac2-platinum-weapons", "0.8.2")
#define VERSION_LINE "Platinum Weapons 0.8.2 loaded"

/* --- interface 1.22-1.29 entries, read past SDK 1.20's table (their offsets in 1.29's) -------- */

typedef openrac_gaddr (*guest_text_fn)(openrac_mod*, const char*);
typedef int (*moby_material_fn)(openrac_mod*, openrac_gaddr, uint32_t, uint32_t);
typedef int (*material_class_fn)(openrac_mod*, int, uint32_t, uint32_t, uint32_t);
typedef int (*weapon_look_fn)(openrac_mod*, int32_t, uint32_t, uint32_t);
#define OFF_GUEST_TEXT 1392u    /* 1.22 */
#define OFF_MOBY_MATERIAL 1416u /* 1.23 */
#define OFF_MOBY_MATERIAL_CLASS 1656u /* 1.34 */
#define MODEL_MENU 2u /* OPENRAC_MODEL_MENU */
#define OFF_WEAPON_LOOK 1496u   /* 1.29 */
#define MATERIAL_NONE 0u
#define MATERIAL_PLATINUM 2u
#define MATERIAL_ENERGY_PURPLE (4u | 10u << 8) /* energy (1.25) at level 10: the Tesla Barrier's shield */
#define PURPLE 0x5010A0u
#define LOOK_OF(item) ((item) == 45 ? MATERIAL_ENERGY_PURPLE : MATERIAL_PLATINUM)
#define RGB_OF(item) ((item) == 45 ? PURPLE : NO_TINT)
#define NO_TINT 0xFFFFFFu

static void* entry(const openrac_api* api, uint32_t offset, uint32_t minor) {
    if (api->api_minor < minor || api->size < offset + sizeof(void*)) return 0;
    return *(void* const*)((const uint8_t*)api + offset);
}

/* --- each disc's addresses ------------------------------------------------------------------ */

typedef struct {
    const char* version;
    const char* name;
    uint32_t map;      /* s32 current level */
    uint32_t hero;     /* the hero; his vehicle's moby at +0x1830 */
    uint32_t table;    /* item rows, 0xE0 each */
    uint32_t slot;     /* u8 per item: its row */
    uint32_t owned;    /* u8 per item */
    uint32_t progress; /* the save block: raritanium at +4 */
    uint32_t mobys;    /* the moby table: first at +0, past the last at +8 */
    uint32_t vehicle[2]; /* the Mining Vehicle's max health floats, Tabora / Grelbin (level data) */
    uint32_t hud;        /* the HUD's elements (g_hud_elements), 0x90 each */
    const uint32_t* wheel_draw; /* weapon_wheel_draw: its copy in each level's code, by level */
    uint32_t font[3];    /* GetEffectTextureDescriptor, text_measure_width_small, FontPrintScaled */
    uint32_t glyphs;     /* g_font_glyphs_small */
    uint32_t screen;     /* s32 width, height (g_screen_width) */
    uint32_t game_mode;  /* s32: 5 a vendor or shop open */
    uint32_t vendor;     /* the vendor's state (g_vendorUi): mode +0x50, 1 Slim's weapon mods */
    uint32_t mods;       /* u8 per item: its weapon mods' bits (g_movie_seen_flags) */
    int32_t texts[3];    /* the mods' price line: its label, the unit, "you have" */
    int32_t mega_text;   /* the vendor's label under an upgrade entry ("Mega") */
    uint32_t pb_flags;   /* the Platinum Bolts collected: non-zero bytes of 28 x 4 */
    uint32_t pb_spent;   /* u8: the Platinum Bolts spent (g_game_flag_table +0x90) */
    uint32_t pad_press;  /* the buttons pressed this tick (g_pad_state +0x1C4) */
    uint32_t ammo;       /* s32 per item (g_item_ammo_counts) */
    uint32_t request;    /* request_begin_slot's copy in Todano's code (Armor Overhaul's level_addrs.h) */
    uint32_t notice;     /* TryClaimNotice's copy in Todano's code (functions.tsv, func_002B0C28) */
    int32_t prompt_text; /* the vendor's notice text (its Triangle prompt) */
    uint32_t exp;        /* s32 per item: its experience (g_weaponXp) */
    uint32_t clock;      /* u8[8]: the save's clock, stamped when it saves (NG++'s discs.h) */
} disc;

/* weapon_wheel_draw (func_0028C6D0 v1.01, 0028D110 v2.00, 0028D0C0 PAL) runs from a copy in each
 * level's code; the quick select's HUD element holds that copy (rac2-decomp config/{levels,us2/levels,
 * pal/levels}/functions.tsv). Levels 0-30, 0 where there is no level. */
static const uint32_t WHEEL_NTSC[31] = {0x2F7FC0u, 0x2ED550u, 0x2FC0F0u, 0x2F90F0u, 0x318D08u, 0x310500u, 0x337498u, 0x2EE1E0u, 0x303F58u, 0x2F4340u, 0x312A18u, 0x30A698u, 0x2FB818u, 0x302610u, 0x2FFB48u, 0x310B00u, 0x2F13B8u, 0x2F8E30u, 0x3127C8u, 0x2F5880u, 0x30C138u, 0x0u, 0x2FD950u, 0x302070u, 0x2F6700u, 0x30AAD0u, 0x2F8220u, 0x0u, 0x0u, 0x0u, 0x2FED20u};
static const uint32_t WHEEL_NTSC2[31] = {0x2F8DB8u, 0x2EE2E8u, 0x2FCF68u, 0x2F9FE0u, 0x319AA8u, 0x3112F8u, 0x338390u, 0x2EEE78u, 0x304C50u, 0x2F5058u, 0x313810u, 0x30B428u, 0x2FC4A0u, 0x303480u, 0x3009C0u, 0x3118F8u, 0x2F21A8u, 0x2F9CA0u, 0x3135A8u, 0x2F6450u, 0x30CF28u, 0x0u, 0x2FE748u, 0x302E68u, 0x2F74F8u, 0x30B8C8u, 0x2F9098u, 0x0u, 0x0u, 0x0u, 0x2FF958u};
static const uint32_t WHEEL_PAL[31] = {0x2F96E0u, 0x2EEA10u, 0x2FD8F0u, 0x2FA860u, 0x31A410u, 0x311B70u, 0x338C08u, 0x2EF728u, 0x305528u, 0x2F59A0u, 0x314088u, 0x30BD10u, 0x2FCD80u, 0x303D00u, 0x301268u, 0x3121F0u, 0x2F29B8u, 0x2FA578u, 0x313E50u, 0x2F6CF0u, 0x30D8C8u, 0x0u, 0x2FEFA8u, 0x3036C8u, 0x2F7D70u, 0x30C140u, 0x2F9990u, 0x0u, 0x0u, 0x0u, 0x3003A8u};

static const disc DISCS[3] = {
    {"ntsc", "NTSC-U disc (v1.01)", 0x1A79F0u, 0x189E20u, 0x239BA0u, 0x139568u, 0x1A7AF8u, 0x1A79F8u,
     0x1B1B5Cu, {0x1B19D0u, 0x1B19F0u}, 0x255330u, WHEEL_NTSC, {0x27C878u, 0x27F178u, 0x27F640u}, 0x263B50u, 0x1A7340u, 0x1A8F00u, 0x21F240u, 0x1A7A80u, {0x114E, 0x3262, 0x2F2D}, 0x325F, 0x19B278u, 0x139648u, 0x138344u, 0x139688u, 0x32F210u, 0x32A110u, 0x2799, 0x139868u, 0x1A7360u},
    {"ntsc2", "NTSC-U Greatest Hits disc (v2.00)", 0x1A79F8u, 0x189E20u, 0x239B20u, 0x139568u,
     0x1A7B00u, 0x1A7A00u, 0x1B1ADCu, {0x1B1980u, 0x1B1990u}, 0x2552B0u, WHEEL_NTSC2, {0x27CED8u, 0x27F7F8u, 0x27FCB0u}, 0x263B10u, 0x1A7340u, 0x1A8F00u, 0x21F1C0u, 0x1A7A88u, {0x31DA, 0x30F8, 0x2DC3}, 0x30F5, 0x19B278u, 0x139648u, 0x138344u, 0x139688u, 0x3303C8u, 0x32B218u, 0x12EB, 0x139868u, 0x1A7360u},
    {"pal", "PAL disc (SCES_516.07)", 0x1A7A78u, 0x189EA0u, 0x239BA0u, 0x1395E8u, 0x1A7B80u,
     0x1A7A80u, 0x1B1B5Cu, {0x1B19F0u, 0x1B1A00u}, 0x255330u, WHEEL_PAL, {0x27CD60u, 0x27F660u, 0x27FB48u}, 0x2638D0u, 0x1A73C0u, 0x1A8F80u, 0x21F240u, 0x1A7B08u, {0x114E, 0x1B30, 0xE52}, 0x1B2D, 0x19B2F8u, 0x1396C8u, 0x1383C4u, 0x139708u, 0x3311B8u, 0x32C080u, 0x12EB, 0x1398E8u, 0x1A73E0u},
};

/* --- the weapons ---------------------------------------------------------------------------- */

/* The 16 Platinum weapons by item: Lancer, Gravity Bomb, Chopper, Seeker Gun, Pulse Rifle,
 * Miniturret Glove, Blitz Gun, Synthenoid, Lava Gun, Bouncer, Minirocket Tube, Plasma Coil,
 * Hoverbomb Gun, Spiderbot Glove, Sheepinator, Shield Charger. */
static const uint8_t ITEMS[16] = {30, 42, 22, 24, 23, 41, 26, 31, 29, 37, 27, 28, 25, 32, 16, 45};

/* Each weapon's mobys (class, item): guns, shots, blasts, bots, turrets, the shield. */
static const uint16_t CLASSES[][2] = {
    {1490, 30}, {3077, 30},                                                     /* Lancer */
    {3300, 42}, {3299, 42}, {2650, 42}, {3079, 42}, {3070, 42}, {3301, 42},     /* Gravity Bomb */
    {2169, 22}, {2806, 22},                                                     /* Chopper */
    {1486, 24}, {3310, 24}, {1497, 24}, {3329, 24},                                         /* Seeker Gun */
    {1483, 23}, {3076, 23},                                                     /* Pulse Rifle */
    {3162, 41}, {2661, 41}, {4966, 41}, {4967, 41},                             /* Miniturret */
    {1489, 26}, {2801, 26},                                                     /* Blitz Gun */
    {3250, 31}, {2818, 31},                                                     /* Synthenoid */
    {1481, 29}, {3161, 29}, {4406, 29},                                         /* Lava Gun */
    {3604, 37}, {3742, 37}, {3684, 37}, {3790, 37},                             /* Bouncer */
    {1487, 27}, {4100, 27}, {1498, 27},                                         /* Minirocket */
    {3146, 28}, {1482, 28},                                                     /* Plasma Coil */
    {2651, 25}, {3631, 25}, {1496, 25},                                         /* Hoverbomb */
    {2311, 32}, {3706, 32}, {2904, 32}, {3705, 32}, {3755, 32},                 /* Spiderbot */
    {2653, 16}, {3757, 16},                                                     /* Sheepinator */
    {2652, 45}, {4498, 45},                                                     /* Shield Charger */
};
#define CLASS_COUNT (sizeof CLASSES / sizeof CLASSES[0])

#define ROW_BYTES 0xE0u
#define ROW_VERSION 0x04u /* u8, from 0 */
#define ROW_LABEL 0x08u   /* s32 text id: menus, vendor, weapons screen */
#define ROW_NAME 0x48u    /* s16 text id: the weapon wheel */
#define ITEM_COUNT 56

/* --- state ---------------------------------------------------------------------------------- */

static const openrac_api* g_api;
static openrac_mod* g_mod;
static const disc* D;
static openrac_rac2_Text_ById g_text_original;
static openrac_rac2_Level_Load g_load_original;
static openrac_rac2_Moby_GetHitMessage g_get_hit_original;
static openrac_rac2_Item_Colors g_colors_original;
static guest_text_fn g_guest_text;
static moby_material_fn g_material;
static material_class_fn g_material_class; /* 1.34: the vendor's previews */
static weapon_look_fn g_weapon_look;

static struct { int rar, vehicle, refund; } S;
static int g_ice_dirty = 1; /* look again at item 29's name (NG++'s Ice Gun) */
static uint64_t g_fx_off, g_look_off; /* items whose Platinum effects / visuals the player turned off */

static uint64_t g_platinum;   /* the save's bits, by item */
static uint64_t g_effective;  /* Platinum now (owned, second version on, bit set) */
static uint64_t g_looked;     /* items weapon_look has platinum on */
static int g_level = -2;
static int32_t g_rar_last = -1;
static uint32_t g_vehicle_at; /* this level's vehicle health floats, 0 not found */

#define DRAWN_MAX 256
static uint32_t g_drawn[DRAWN_MAX][2]; /* moby, class: platinum sent last tick */
static int g_drawn_n;
#define CLEAR_MAX 64
static uint32_t g_clear[CLEAR_MAX][2]; /* moby, ticks left to send NONE */

/* --- memory --------------------------------------------------------------------------------- */

static int in_ram(uint32_t a) { return a >= 0x100000u && a < 0x2000000u; }
static uint8_t rd8(uint32_t a) { return *(volatile uint8_t*)(g_api->memory + a); }
static void wr8(uint32_t a, uint8_t v) { *(volatile uint8_t*)(g_api->memory + a) = v; }
static uint16_t rd16(uint32_t a) { return *(volatile uint16_t*)(g_api->memory + a); }
static uint32_t rd32(uint32_t a) { return *(volatile uint32_t*)(g_api->memory + a); }
static void wr32(uint32_t a, uint32_t v) { *(volatile uint32_t*)(g_api->memory + a) = v; }
static float rdf(uint32_t a) { return *(volatile float*)(g_api->memory + a); }
static void wrf(uint32_t a, float v) { *(volatile float*)(g_api->memory + a) = v; }
static uint32_t R(uint32_t a) { return g_api->relocate_data(a); }

static void log_(const char* a, const char* b) {
    char buf[160];
    int n = 0;
    while (*a && n < 100) buf[n++] = *a++;
    while (b && *b && n < 158) buf[n++] = *b++;
    buf[n] = 0;
    g_api->log(g_mod, OPENRAC_LOG_INFO, buf);
}

static void put_int(char* buf, int* n, int v);
/* --- the weapons' state --------------------------------------------------------------------- */

static uint32_t g_table, g_slot, g_owned; /* this level's item rows, slots, owned bytes */

static uint32_t row_of(int item) {
    return g_table + (uint32_t)rd8(g_slot + (uint32_t)item) * ROW_BYTES;
}

static int owns(int item) { return rd8(g_owned + (uint32_t)item) != 0; }

static int eligible(int item) { return owns(item) && rd8(row_of(item) + ROW_VERSION) >= 1; }

static uint64_t bit(int item) { return (uint64_t)1 << item; }

/* --- the book of saves ------------------------------------------------------------------------ *
 * NG++'s way (save_book.h): the Platinum bits kept per save in the mod's data folder
 * (platinum.bin), by the save's clock, the 8 bytes the game stamps when it saves, at an autosave and
 * as a loaded save's level starts. Nothing is written to the memory card or the save. A clock the
 * book has brings its bits back (a save loaded); a clock it has not keeps the bits only when the
 * save's data didn't change that tick (the same game saved), else none (a save never seen); zeros
 * (the title, a new game) clear them, kept aside for challenge mode's next game. The book is
 * written only when the clock moves, so a purchase is kept only once the game saves after it. */
#ifdef OPENRAC_FREESTANDING /* the local build without the C runtime's headers: ucrtbase's */
typedef struct FILE FILE;
FILE* fopen(const char*, const char*);
size_t fread(void*, size_t, size_t, FILE*);
size_t fwrite(const void*, size_t, size_t, FILE*);
int fclose(FILE*);
#else
#include <stdio.h>
#endif
#define BOOK_MAX 64
static uint8_t g_book[BOOK_MAX][16]; /* clock, bits (little-endian) */
static int g_book_n;
static char g_book_path[512];
static uint8_t g_clock[8];
static int g_clock_seen, g_from_nothing = 1, g_carried;
static uint64_t g_carry_bits;
typedef struct {
    int32_t bolts, exp[ITEM_COUNT];
    uint8_t row[ITEM_COUNT];
} save_print;
static save_print g_print, g_carry_print;
static int g_print_seen;

static void book_file(int write) {
    FILE* f;
    if (!g_book_path[0]) {
        const char *dir = g_api->data_dir ? g_api->data_dir(g_mod) : 0, *c = "/platinum.bin";
        int n = 0;
        if (!dir) return;
        while (*dir && n < 480) g_book_path[n++] = *dir++;
        while (*c) g_book_path[n++] = *c++;
        g_book_path[n] = 0;
    }
    f = fopen(g_book_path, write ? "wb" : "rb");
    if (!f) {
        if (write) log_("cannot write the book of saves", 0);
        return;
    }
    if (write) fwrite(g_book, 16, (size_t)g_book_n, f);
    else g_book_n = (int)fread(g_book, 16, BOOK_MAX, f);
    fclose(f);
}

static void copy_bytes(void* to, const void* from, uint32_t n) {
    volatile uint8_t* t = (volatile uint8_t*)to;
    const uint8_t* f = (const uint8_t*)from;
    while (n--) *t++ = *f++;
}

static int book_find(const uint8_t* clock) {
    int i, k;
    for (i = g_book_n - 1; i >= 0; i--) {
        for (k = 0; k < 8 && g_book[i][k] == clock[k]; k++) {}
        if (k == 8) return i;
    }
    return -1;
}

static uint64_t book_bits(int i) {
    uint64_t b = 0;
    int k;
    for (k = 0; k < 8; k++) b |= (uint64_t)g_book[i][8 + k] << (8 * k);
    return b;
}

/* The bits in play kept under `clock`: none for a clock without a record and no bits; no write when
 * the record holds them already. */
static void book_keep(const uint8_t* clock) {
    int i = book_find(clock), k;
    if (i < 0 ? !g_platinum : book_bits(i) == g_platinum) return;
    if (i < 0) {
        if (g_book_n == BOOK_MAX) {
            for (k = 1; k < BOOK_MAX; k++) copy_bytes(g_book[k - 1], g_book[k], 16);
            g_book_n--;
        }
        i = g_book_n++;
    }
    for (k = 0; k < 8; k++) {
        g_book[i][k] = clock[k];
        g_book[i][8 + k] = (uint8_t)(g_platinum >> (8 * k));
    }
    book_file(1);
}

static void read_print(save_print* p) {
    uint32_t prog = R(D->progress), exp = R(D->exp), slot = R(D->slot);
    int i;
    p->bolts = (int32_t)rd32(prog);
    for (i = 0; i < ITEM_COUNT; i++) {
        p->exp[i] = (int32_t)rd32(exp + 4u * (uint32_t)i);
        p->row[i] = rd8(slot + (uint32_t)i);
    }
}

static int print_changes(const save_print* a, const save_print* b) {
    int i, n = a->bolts != b->bolts;
    for (i = 0; i < ITEM_COUNT; i++) n += a->exp[i] != b->exp[i] || a->row[i] != b->row[i];
    return n;
}

/* Platinum Bolt Slim Refund (setting): as a save is loaded (or the game saves), the Platinum Bolts
 * it spent are brought down to what its Platinum weapons cost, so those spent on Slim Cognito's
 * weapon mods come back (the mods stay; the mod sells them for raritanium). The game counts spent
 * Platinum Bolts in one byte (g_save_baseline_count), which the Platinum purchases add to as well. */
static int pb_cost(int item);
static void slim_refund(void) {
    int i, platinum = 0;
    if (!S.refund) return;
    for (i = 0; i < 16; i++) if (g_platinum & bit(ITEMS[i])) platinum += pb_cost(ITEMS[i]);
    if (rd8(D->pb_spent) > platinum) wr8(D->pb_spent, (uint8_t)platinum);
}

/* Each tick, at the title too (NG++'s SaveTiers::watch and clock_case_of). */
static void watch_clock(void) {
    uint8_t clock[8];
    uint32_t at = R(D->clock);
    save_print now;
    int k, zero = 1, i, changes;
    for (k = 0; k < 8; k++) zero &= (clock[k] = rd8(at + (uint32_t)k)) == 0;
    read_print(&now);
    for (k = 0; k < 8 && g_clock_seen && clock[k] == g_clock[k]; k++) {}
    if (k < 8 || !g_clock_seen) {
        changes = g_print_seen ? print_changes(&g_print, &now) : ITEM_COUNT + 1;
        g_clock_seen = 1;
        for (k = 0; k < 8; k++) g_clock[k] = clock[k];
        if (zero) {
            /* the title or a new game: a save's bits kept aside for challenge mode's next game */
            if (!g_from_nothing) {
                g_carried = 1;
                g_carry_bits = g_platinum;
                copy_bytes(&g_carry_print, &now, sizeof now);
            }
            g_platinum = 0;
            g_from_nothing = 1;
        } else if ((i = book_find(clock)) >= 0) {
            g_platinum = book_bits(i);
        } else if (!g_from_nothing) {
            if (changes >= 2) g_platinum = 0;
        } else if (g_carried && (int16_t)rd16(R(D->progress) + 0x12u) > 0 &&
                   print_changes(&g_carry_print, &now) < 2) {
            g_platinum = g_carry_bits;
        } else {
            g_platinum = 0;
        }
        if (!zero) {
            g_from_nothing = 0;
            g_carried = 0;
            book_keep(clock);
            slim_refund();
            g_rar_last = -1; /* a save loaded or written: its raritanium as it is */
            g_ice_dirty = 1;
        }
    }
    copy_bytes(&g_print, &now, sizeof now);
    g_print_seen = 1;
}

static void update_effective(void) {
    uint64_t e = 0;
    int i;
    for (i = 0; i < 16; i++) {
        int item = ITEMS[i];
        if ((g_platinum & bit(item)) && eligible(item)) e |= bit(item);
    }
    g_effective = e;
}

/* --- the look ------------------------------------------------------------------------------- */

static int item_of_class(int oclass) {
    unsigned i;
    for (i = 0; i < CLASS_COUNT; i++)
        if (CLASSES[i][0] == oclass) return CLASSES[i][1];
    return -1;
}

static int g_pv; /* the vendor is the Platinum one: 1 asked, 2 open (below) */
static int for_platinum(int item);

/* A class the Platinum vendor's list previews (its entries' +0x08). */
static int preview_class(int oclass) {
    uint32_t v = R(D->vendor);
    int i, count = (int32_t)rd32(v + 0x740);
    for (i = 0; i < count && i < 64; i++)
        if ((int32_t)rd32(v + 0x140u + 0x18u * (uint32_t)i + 8) == oclass) return 1;
    return 0;
}

/* The vendor's preview models are its own objects (g_vendor_menu_state +0x2C, their count +0x34,
 * 0x100 bytes each, class +0xAA), outside the level's list, so moby_material can't reach them. With
 * interface 1.34, moby_material_class in the menus' scope (OPENRAC_MODEL_MENU) draws a class's
 * menu pictures with a material: while the Platinum vendor is open, each class it previews is drawn
 * platinum (the Tesla Barrier purple) in the menus only, and taken off once it has closed. In a
 * normal weapon vendor (mode 0) only a weapon already owned as Platinum (its Mega and tier
 * upgrades, its ammo). Called from the text hook (the Platinum vendor) and vendor() (the others). */
static int vendor_item(void);
#define PREVIEW_MAX 16
static int32_t g_preview[PREVIEW_MAX]; /* classes given the look */
static int g_preview_n;
static void preview_looks(void) {
    uint32_t v = R(D->vendor), objects = rd32(v + 0x2C), m;
    int count = (int32_t)rd32(v + 0x34), i, j, item = vendor_item();
    if (!g_material_class || !in_ram(objects) || count <= 0 || count > 8) return;
    if (item < 0 || item >= ITEM_COUNT || (g_look_off & bit(item))) return;
    if (g_pv != 2 && !(g_effective & bit(item))) return; /* a normal vendor: only a weapon owned as Platinum */
    for (i = 0; i < count; i++) {
        int32_t c;
        m = objects + 0x100u * (uint32_t)i;
        c = rd16(m + 0xAA);
        if (!preview_class(c)) continue;
        for (j = 0; j < g_preview_n && g_preview[j] != c; j++) {}
        if (j < g_preview_n || g_preview_n == PREVIEW_MAX) continue;
        if (g_material_class(g_mod, c, MODEL_MENU, LOOK_OF(item), RGB_OF(item)) == OPENRAC_HOOK_OK)
            g_preview[g_preview_n++] = c;
    }
}

static void looks(void) {
    uint64_t on = g_effective & ~g_look_off;
    uint32_t drawn[DRAWN_MAX][2];
    int n = 0, i, held = (int32_t)rd32(D->hero + 0x1248u); /* the item in hand */
    /* The shots' look (weapon_look) only while a Platinum weapon is in hand: the port also gives it to
     * the hand's moby, which the wrench takes over when Ratchet swaps to it. */
    uint64_t shots = (held > 0 && held < ITEM_COUNT && (on & bit(held))) ? on : 0;
    if (g_weapon_look) {
        for (i = 0; i < 16; i++) {
            int item = ITEMS[i];
            if (shots & bit(item))
                g_weapon_look(g_mod, item, LOOK_OF(item), RGB_OF(item));
            else if (g_looked & bit(item))
                g_weapon_look(g_mod, item, MATERIAL_NONE, NO_TINT);
        }
        g_looked = shots;
    }
    if ((int32_t)rd32(D->game_mode) != 5 && g_material_class) /* the vendor closed: its previews' classes as they were */
        for (; g_preview_n > 0; g_preview_n--) g_material_class(g_mod, g_preview[g_preview_n - 1], MODEL_MENU, MATERIAL_NONE, NO_TINT);
    if (!g_material) return;

    if (on || g_pv == 2) {
        uint32_t table = R(D->mobys);
        uint32_t first = rd32(table), end = rd32(table + 8), m;
        if (in_ram(first) && end > first && (end - first) / 0x100u <= 8192u && in_ram(end)) {
            for (m = first; m + 0x100u <= end && n < DRAWN_MAX; m += 0x100u) {
                int oclass, item;
                oclass = rd16(m + 0xAA);
                if (rd8(m + 0x20) >= 0x80 && !(g_pv == 2 && preview_class(oclass))) continue;
                item = item_of_class(oclass);
                if (g_pv == 2 && preview_class(oclass)) item = -2; /* the vendor's preview */
                else if (item < 0 || !(on & bit(item))) continue;
                if (g_material(g_mod, m, item >= 0 ? LOOK_OF(item) : MATERIAL_PLATINUM, item >= 0 ? RGB_OF(item) : NO_TINT) == OPENRAC_HOOK_OK) {
                    drawn[n][0] = m;
                    drawn[n][1] = (uint32_t)oclass;
                    n++;
                }
            }
        }
    }
    /* Mobys drawn last tick and not now: the weapon is no longer Platinum, or the slot now holds
     * another class (the hand's moby becomes the wrench or a gadget, whatever its state byte says).
     * The look is taken off at once and again for half a second after. */
    for (i = 0; i < g_drawn_n; i++) {
        int j, kept = 0;
        uint32_t m = g_drawn[i][0];
        for (j = 0; j < n && !kept; j++) kept = drawn[j][0] == m;
        if (!kept) {
            for (j = 0; j < CLEAR_MAX && g_clear[j][1]; j++) {}
            if (j < CLEAR_MAX) {
                g_clear[j][0] = m;
                g_clear[j][1] = 30;
            }
        }
    }
    for (i = 0; i < CLEAR_MAX; i++) {
        int j, kept = 0;
        if (!g_clear[i][1]) continue;
        for (j = 0; j < n && !kept; j++) kept = drawn[j][0] == g_clear[i][0];
        if (kept) g_clear[i][1] = 0;
        else {
            g_material(g_mod, g_clear[i][0], MATERIAL_NONE, NO_TINT);
            g_clear[i][1]--;
        }
    }
    for (i = 0; i < n; i++) {
        g_drawn[i][0] = drawn[i][0];
        g_drawn[i][1] = drawn[i][1];
    }
    g_drawn_n = n;
}

/* --- names ---------------------------------------------------------------------------------- */

/* The item whose current row names text `id` (its label +0x08, or its quick-select name +0x48 when
 * `wheel`), if that weapon is Platinum and no other owned weapon's row has the same text; else -1. */
static int platinum_name(int32_t id, int* wheel) {
    int item, found = -1;
    for (item = 1; item < ITEM_COUNT; item++) {
        uint32_t row;
        int label, name;
        if (!owns(item)) continue;
        row = row_of(item);
        label = (int32_t)rd32(row + ROW_LABEL) == id;
        name = (int16_t)rd16(row + ROW_NAME) == id;
        if (!label && !name) continue;
        if (!(g_effective & bit(item))) return -1;
        found = item;
        *wheel = name;
    }
    return found;
}

/* The quick select (weapon_wheel_draw, func_0028C6D0): its HUD element is slot 3 of the HUD's table
 * (0x90 each; hud_set_slot_contents(0x23, ...) puts the draw at +0x38); x, y +0x50, +0x54, w, h,
 * flags +0x58-+0x60, fades +0x70, +0x71 (8 is full). It prints the name in two lines split at the
 * first space, centred at x + 105: lines at y + 75 / + 91 with an ammo count, y + 85 / + 101
 * without; one line at y + 75, or y + 100. For a Platinum weapon the mod gives it an empty name and
 * draws its own with OpenRAC's HUD text: a new line after the second word, 20% smaller, centred
 * where the game's lines are. */
#define WHEEL_SCALE 0.8f
static void put_int(char* buf, int* n, int v);

typedef uint64_t (*texture_fn)(int32_t);
typedef int32_t (*measure_fn)(uint32_t, int32_t);
typedef void (*print_scaled_fn)(float, float, uint64_t, uint32_t, int32_t, float, uint64_t, uint32_t);

static uint32_t wheel_element(void) {
    uint32_t e = R(D->hud) + 3u * 0x90u; /* level-region data: the level's copy */
    int level = g_api->loaded_level();
    if (level < 0 || level > 30 || !D->wheel_draw[level]) return 0;
    return rd32(e + 0x38) == D->wheel_draw[level] ? e : 0;
}

/* Draws "Platinum Mega Meteor Gun" (game address `name`) in the quick select element `e`: a new line
 * after the second word, 20% smaller, each line centred where the game's would be. Called from the
 * text hook while the quick select draws (as Armor Overhaul's arena prompt), with the game's own
 * FontPrintScaled (func_0027F640: x, y, colour, text, length, scale, the font's texture, its glyphs),
 * the small font's texture (GetEffectTextureDescriptor(1)) and glyphs (g_font_glyphs_small). */
static int wheel_draw(uint32_t e, uint32_t name, int ammo) {
    texture_fn texture = (texture_fn)g_api->function_at(D->font[0]);
    measure_fn measure = (measure_fn)g_api->function_at(D->font[1]);
    print_scaled_fn print = (print_scaled_fn)g_api->function_at(D->font[2]);
    int x, y, w, h, flags, two = 0, i, len[2] = {0, 0}, words = 0, in_word = 0, line = 0;
    uint32_t start[2] = {name, 0};
    float fade, sel, top;
    uint64_t colour, font;
    uint32_t glyphs = R(D->glyphs); /* boot data above 0x1A7C80: the level's copy (0.2.4 read the boot one) */
    if (!texture || !measure || !print) return 0;
    /* the small font's table: ' ' advances 5, 'A' is the cell at 0, 0 and advances 14 */
    if (rd8(glyphs + 0x20u * 4u + 3u) != 5 || rd32(glyphs + 0x41u * 4u) != 0x0E000000u) return 0;
    /* the two lines: "Platinum" and the version words after it (Mega, Ultra, NG++'s tiers), then the
     * rest: "Platinum Mega" / "Meteor Gun", "Platinum" / "Tetrabomb Gun" */
    {
        static const char* const PREFIXES[] = {"Mega", "Ultra", "Alpha", "Beta", "Gamma", "Delta",
                                               "Epsilon", "Zeta", "Eta", "Omega"};
        uint32_t w = name, end;
        int k, first = 1;
        line = 0;
        for (;;) {
            int wl = 0, match = 0;
            while (rd8(w) == ' ') w++;
            for (end = w; rd8(end) && rd8(end) != ' '; end++) wl++;
            if (!wl) break;
            for (k = 0; k < (int)(sizeof PREFIXES / sizeof PREFIXES[0]) && !match; k++) {
                const char* q = PREFIXES[k];
                int j = 0;
                while (q[j] && j < wl && rd8(w + (uint32_t)j) == (uint8_t)q[j]) j++;
                match = !q[j] && j == wl;
            }
            if (!first && !match) break;
            first = 0;
            w = end;
        }
        len[0] = (int)(w - name);
        while (len[0] > 0 && rd8(name + (uint32_t)len[0] - 1) == ' ') len[0]--;
        while (rd8(w) == ' ') w++;
        start[1] = w;
        for (len[1] = 0; rd8(w + (uint32_t)len[1]); len[1]++) {}
        line = len[1] > 0;
        (void)words;
        (void)in_word;
    }
    two = line == 1 && len[1] > 0;
    x = (int32_t)rd32(e + 0x50);
    y = (int32_t)rd32(e + 0x54);
    w = (int32_t)rd32(e + 0x58);
    h = (int32_t)rd32(e + 0x5C);
    flags = (int32_t)rd32(e + 0x60);
    if (!(flags & 1) && !(flags & 2)) y -= h >> 1;
    if (!(flags & 4)) x -= (flags & 8) ? w : w >> 1;
    fade = rd8(e + 0x70) / 8.0f;
    sel = rd8(e + 0x71) / 8.0f;
    if (fade > 1.0f) fade = 1.0f;
    if (sel > 1.0f) sel = 1.0f;
    colour = ((uint64_t)(uint32_t)(int)(128.0f * fade * sel) << 24) | 0xF0F0F0u;
    top = (float)(y + (ammo ? 75 : (two ? 85 : 100)));
    font = texture(1);
    for (i = 0; i < 1 + two; i++) {
        float width = (float)measure(start[i], len[i]) * WHEEL_SCALE;
        float lx = (float)(x + 105) - width * 0.5f;
        float ly = top + 16.0f * (float)i + 8.0f * (1.0f - WHEEL_SCALE); /* the same line centre */
        print(lx, ly, colour, start[i], len[i], WHEEL_SCALE, font, glyphs);
    }
    return 1;
}

/* --- the Platinum Weapons Vendor (Todano) ------------------------------------------------------ *
 * In the room near the Armor Magnetizer trader (the Platinum Bolt at 133.7, 313.3, 173.3), Triangle opens
 * the game's weapon vendor (request_begin_slot(5, 1, 0, 0, 0), as its own Square) with the mod's list:
 * each of the 16 weapons owned at its second version on and not Platinum yet, as an upgrade entry
 * (Vendor_BuildList, not passed on), then each Platinum weapon's ammo (the game's own ammo entry,
 * price and purchase). An upgrade's price (Vendor_Price) is 75,000 bolts + 2 Platinum Bolts, or
 * 100,000 + 3 for the stronger eight, at any version or tier: when they aren't there the price is
 * out of reach, so the game refuses. The purchase (Item_Upgrade, after the
 * game took the bolts) sets the Platinum bit and spends the Platinum Bolts. Triangle in the room is
 * kept from the game (it would open the quick select). */
static const float ROOM[3] = {133.7f, 313.3f, 173.3f};
#define ROOM_RADIUS 6.0f
#define TRIANGLE 0x10u /* report[1]: bit 12 */
static int g_pv_wait;
static int g_in_room;
static int g_tri_down, g_tri_was;
static openrac_rac2_Vendor_BuildList g_build_original;
static openrac_rac2_Vendor_Price g_price_original;
static openrac_rac2_Item_Upgrade g_upgrade_original;
typedef int (*request_fn)(int, int, int, int, int);

static int strong(int item) {
    return item == 42 || item == 41 || item == 31 || item == 45 || item == 28 || item == 37 || item == 25 ||
           item == 29;
}
static int pb_cost(int item) { return strong(item) ? 3 : 2; }
/* 75,000, or 100,000 for the stronger eight, at any version or tier. */
static int32_t bolt_price(int item) { return strong(item) ? 100000 : 75000; }
static int pb_available(void) {
    int i, n = 0;
    for (i = 0; i < 28 * 4; i++) n += rd8(D->pb_flags + (uint32_t)i) != 0;
    n -= rd8(D->pb_spent);
    return n < 0 ? 0 : (n > 40 ? 40 : n);
}
static int for_platinum(int item) {
    return item > 0 && item < ITEM_COUNT && !(g_platinum & bit(item)) && eligible(item) &&
           (strong(item) || item == 30 || item == 22 || item == 24 || item == 23 || item == 26 || item == 27 ||
            item == 32 || item == 16);
}
static int vendor_item(void) {
    uint32_t v = R(D->vendor);
    int cursor = (int32_t)rd32(v + 0x80), count = (int32_t)rd32(v + 0x740);
    if (cursor < 0 || cursor >= count) return -1;
    return (int32_t)rd32(v + 0x140u + 0x18u * (uint32_t)cursor);
}

static int vendor_kind(void) { /* the entry under the cursor: 1 ammo, 0 an upgrade */
    uint32_t v = R(D->vendor);
    int cursor = (int32_t)rd32(v + 0x80), count = (int32_t)rd32(v + 0x740);
    if (cursor < 0 || cursor >= count) return -1;
    return (int32_t)rd32(v + 0x144u + 0x18u * (uint32_t)cursor);
}
/* A Platinum weapon whose ammo the vendor sells (the game's own ammo entry and price). */
static int for_ammo(int item) {
    uint32_t row = row_of(item);
    return (g_platinum & bit(item)) && eligible(item) && in_ram(row) && rd16(row + 0x88) > 0; /* its ammo price, as the game's test */
}
static int vendor_has_any(void) {
    int i, any = 0;
    for (i = 0; i < 16; i++) any |= for_platinum(ITEMS[i]) || for_ammo(ITEMS[i]);
    return any;
}
/* The list (shop_build_vendor_weapon_list's entries, 0x18 each: item, kind, class, price text,
 * marked, upgrade): each weapon to make Platinum, then each Platinum weapon's ammo. */
static void build_list(int32_t hide_unowned) {
    uint32_t v, e;
    int i, n = 0, pass;
    if (!g_pv) {
        g_build_original(hide_unowned);
        return;
    }
    v = R(D->vendor);
    for (pass = 0; pass < 2; pass++)
        for (i = 0; i < 16 && n < 64; i++) {
            int item = ITEMS[i];
            if (pass ? !for_ammo(item) : !for_platinum(item)) continue;
            e = v + 0x140u + 0x18u * (uint32_t)n++;
            wr32(e + 0x00, (uint32_t)item);
            wr32(e + 0x04, (uint32_t)pass);            /* 0 an upgrade, 1 ammo */
            wr32(e + 0x08, rd32(row_of(item) + 0x14)); /* the preview model */
            wr32(e + 0x0C, 0xCDBu);                    /* the price's text, as the game's entries */
            wr32(e + 0x10, 0);
            wr32(e + 0x14, pass ? 0u : 1u);
        }
    wr32(v + 0x740, (uint32_t)n);
}

static int32_t vendor_price(void) {
    int item;
    if (!g_pv) return g_price_original();
    item = vendor_item();
    if (vendor_kind() != 0 || !for_platinum(item)) return g_price_original();
    if (pb_available() < pb_cost(item)) return 999999999; /* out of reach: the game refuses */
    return bolt_price(item);
}

static int32_t g_ammo_before[ITEM_COUNT];

static int32_t item_upgrade(int32_t id) {
    if (!g_pv || id != vendor_item() || vendor_kind() != 0 || !for_platinum(id) || pb_available() < pb_cost(id))
        return g_pv ? 0 : g_upgrade_original(id);
    /* The vendor's upgrade purchase set the ammo to the next version's capacity before this call:
     * the ammo as it was (Platinum changes no version, ammo or damage). */
    wr32(D->ammo + 4u * (uint32_t)id, (uint32_t)g_ammo_before[id]);
    *(volatile uint8_t*)(g_api->memory + D->pb_spent) = (uint8_t)(rd8(D->pb_spent) + pb_cost(id));
    g_platinum |= bit(id); /* kept in the book when the game next saves (its clock moves) */
    return 1;
}

/* Whether text `id` is the label (+0x08) of a version of `item` other than its current one: the
 * vendor names an upgrade entry by another version's row ("Mega HK22 Gun"). Versions are the rows
 * chained by +0x4A (the next version's row) through the current one. */
static int linked(int from, int to) {
    int step, r = from;
    for (step = 0; step < 8 && r >= 0 && r < 128; step++) {
        r = (int16_t)rd16(g_table + (uint32_t)r * ROW_BYTES + 0x4A);
        if (r == to) return 1;
    }
    return 0;
}

/* Whether text `id` is a text at `field` (+0x08 label, +0x46 description) of a version of `item`:
 * any row chained to its current row by +0x4A (the next version's row), before or after it (the
 * vendor names an upgrade entry by another version's row, "Mega HK22 Gun"). Every row is looked
 * at: challenge mode's versions are rows of their own, away from the first ones. */
static int version_text(int item, int32_t id, uint32_t field) {
    int cur = rd8(g_slot + (uint32_t)item), k;
    for (k = 0; k < 120; k++) {
        uint32_t row = g_table + (uint32_t)k * ROW_BYTES;
        int32_t t = field == ROW_LABEL ? (int32_t)rd32(row + field) : (int16_t)rd16(row + field);
        if (t != id) continue;
        if (k == cur || linked(k, cur) || linked(cur, k)) return 1;
    }
    return 0;
}

static const char TICKER[] = "Platinum Weapons! Infuse your Megacorp weaponry with rare metals to access unique "
                             "abilities and show off to your friends!";

/* The vendor's texts while it is the Platinum one: "Platinum" under each entry, the weapon's name as
 * "Platinum" + its name now (NG++'s tier included), the ticker's line. 0 for another text. */
static openrac_gaddr vendor_text(int32_t id, uint32_t original) {
    char buf[256];
    if (g_in_room && id == D->prompt_text && g_guest_text)
        return g_guest_text(g_mod, "\x12 Activate Platinum Weapons Vendor");
    int n = 0, item;
    uint32_t a, row;
    const char* c;
    (void)original;
    if (g_pv != 2 || !g_guest_text || !g_table) return 0;
    preview_looks();
    if (id == D->mega_text) return g_guest_text(g_mod, "Platinum");
    item = vendor_item();
    if (!for_platinum(item)) return 0;
    row = row_of(item);
    if (version_text(item, id, 0x46)) return g_guest_text(g_mod, TICKER);
    if (version_text(item, id, ROW_LABEL)) {
        for (c = "Platinum "; *c; c++) buf[n++] = *c;
        a = (uint32_t)g_text_original((int32_t)rd32(row + ROW_LABEL));
        while (n < 250 && a >= 0x100000u && rd8(a)) buf[n++] = (char)rd8(a++);
        buf[n] = 0;
        return g_guest_text(g_mod, buf);
    }
    /* "Cost:": the mod draws "+ N Platinum Bolts" centred at the top of the preview's box (the game's
     * own call, as the quick select's names; the bolt price and its icon stay the game's) */
    if (id == D->texts[0]) {
        print_scaled_fn print = (print_scaled_fn)g_api->function_at(D->font[2]);
        texture_fn texture = (texture_fn)g_api->function_at(D->font[0]);
        uint32_t glyphs = R(D->glyphs);
        float aspect = (float)(int32_t)rd32(D->screen + 4) / 448.0f;
        if (!(aspect > 0.5f && aspect < 2.0f)) aspect = 1.0f;
        if (print && texture && rd8(glyphs + 0x20u * 4u + 3u) == 5) {
            uint32_t t;
            for (c = "+ "; *c; c++) buf[n++] = *c;
            put_int(buf, &n, pb_cost(item));
            for (c = " Platinum Bolts"; *c; c++) buf[n++] = *c;
            buf[n] = 0;
            t = g_guest_text(g_mod, buf);
            if (t) {
                measure_fn measure = (measure_fn)g_api->function_at(D->font[1]);
                float sw = (float)(int32_t)rd32(D->screen), width = measure ? (float)measure(t, n) : 0.0f;
                if (!(sw > 100.0f)) sw = 512.0f;
                print(sw * 0.5f - width * 0.5f, 126.0f * aspect,
                      pb_available() < pb_cost(item) ? 0x802020F0u : 0x80F0F0F0u, t, n, 1.0f, texture(1), glyphs);
            }
        }
        return 0;
    }
    return 0;
}

static int g_now;
static int g_circle_at = -1000;
static uint32_t g_bot;
static uint8_t g_bot_state;
static uint32_t g_barrier;
static float g_barrier_tally;
/* Multi-Star, thrown the Miniturret Glove's way. On the ground and not standing (+0x2294 1) or
 * strafing (29), the game's item input (ProcessHeroEquippedItemInput, case 22) roots Ratchet in 131
 * to throw; the Miniturret Glove (megaturret_glove_update) instead only starts the item animation
 * (start_equipped_item_animation) and he keeps moving. With a Platinum Multi-Star the mod keeps that
 * Circle from the game there, and does what chopper_update itself does for a throw in the air: the
 * item animation, the weapon to state 2, its cooldown and 8 ticks; the game then fires the shot. */
static const uint32_t ITEM_ANIM_NTSC[31] = {0x2AF568, 0x2B0020, 0x2B2868, 0x2B4E28, 0x2D5A50, 0x2C7DE8, 0x2EEB68, 0x2AE388, 0x2C0C18, 0x2B1FB8, 0x2CA2E8, 0x2C78F0, 0x2B4DA0, 0x2BA370, 0x2B6CE8, 0x2C83E8, 0x2AFA48, 0x2B08F0, 0x2CC890, 0x2B2370, 0x2C22F8, 0, 0x2B3C20, 0x2B8320, 0x2AE668, 0x2C2768, 0x2AFB68, 0, 0, 0, 0x2B6368};
static const uint32_t ITEM_ANIM_NTSC2[31] = {0x2AF5E0, 0x2B0198, 0x2B2960, 0x2B4FA0, 0x2D5BC8, 0x2C7E60, 0x2EECE0, 0x2AE400, 0x2C0D90, 0x2B20B0, 0x2CA360, 0x2C7A68, 0x2B4E18, 0x2BA468, 0x2B6DE0, 0x2C8460, 0x2AFAC0, 0x2B09E8, 0x2CC908, 0x2B23E8, 0x2C2370, 0, 0x2B3C98, 0x2B8398, 0x2AE6E0, 0x2C27E0, 0x2AFC60, 0, 0, 0, 0x2B62E0};
static const uint32_t ITEM_ANIM_PAL[31] = {0x2AF458, 0x2AFF10, 0x2B2758, 0x2B4D18, 0x2D59C0, 0x2C7C58, 0x2EEAD8, 0x2AE2F8, 0x2C0B88, 0x2B1F28, 0x2CA158, 0x2C7860, 0x2B4C10, 0x2BA260, 0x2B6BD8, 0x2C82D8, 0x2AF8B8, 0x2B07E0, 0x2CC750, 0x2B2230, 0x2C2238, 0, 0x2B3A90, 0x2B8190, 0x2AE4D8, 0x2C25D8, 0x2AFAD8, 0, 0, 0, 0x2B6258};
static volatile int g_ms_press;
static void multistar_throw(void);
static int multistar_rooted(void) {
    uint32_t hero = D->hero, act, st;
    if (!(g_effective & ~g_fx_off & bit(22)) || (int32_t)rd32(hero + 0x1248u) != 22 || rd32(hero + 0x1500u)) return 0;
    act = rd32(hero + 0x2294u);
    st = rd32(hero + 0x229Cu);
    if (act == 1 || act == 29 || act == 0x83) return 0;
    return st < 2 || st == 12 || (st == 4 && rd8(hero + 0x49Cu));
}
static void pad(void* user, int port, uint8_t* report, int size) {
    (void)user;
    if (port != 0 || size < 2) return;
    /* the buttons are report[0..1], a clear bit held (SDK native-c.md: Cross is report[1] 0x40) */
    g_tri_down = !(report[1] & TRIANGLE);
    if (!(report[1] & 0x20)) {
        if (g_circle_at != g_now - 1 && g_circle_at != g_now && multistar_rooted()) g_ms_press = 12; /* a new press, kept 12 ticks */
        g_circle_at = g_now; /* Circle down: the bot's detonate (held 0x20) */
        if (multistar_rooted()) report[1] |= 0x20; /* the game doesn't see it: no rooted throw */
    }
    if (g_in_room && g_tri_down) report[1] |= TRIANGLE; /* the game doesn't see it: no quick select */
}

static void vendor(void) {
    float dx, dy, dz;
    int press;
    if (!g_pv && (int32_t)rd32(D->game_mode) == 5 && rd32(R(D->vendor) + 0x50) == 0) preview_looks();
    press = g_tri_down && !g_tri_was;
    g_tri_was = g_tri_down;
    if (g_pv) {
        int mode = (int32_t)rd32(D->game_mode);
        if (mode == 5) {
            int k;
            g_pv = 2;
            for (k = 0; k < 16; k++) g_ammo_before[ITEMS[k]] = (int32_t)rd32(D->ammo + 4u * ITEMS[k]);
        }
        else if (g_pv == 2 || --g_pv_wait <= 0) {
            g_pv = 0;
            g_pv_wait = -30; /* half a second before Triangle opens it again */
        }
    }
    g_in_room = 0;
    if (!g_pv && g_api->loaded_level() == 12 && (int32_t)rd32(D->game_mode) == 0) {
        dx = rdf(D->hero + 0x80) - ROOM[0];
        dy = rdf(D->hero + 0x84) - ROOM[1];
        dz = rdf(D->hero + 0x88) - ROOM[2];
        g_in_room = dx * dx + dy * dy < ROOM_RADIUS * ROOM_RADIUS && dz > -4.0f && dz < 4.0f;
        if (g_in_room) g_in_room = vendor_has_any(); /* nothing to sell: no prompt, Triangle the game's */
    }
    if (g_pv_wait < 0 && !g_pv) {
        g_pv_wait++;
        press = 0;
    }
    if (g_in_room && press) {
        request_fn request = (request_fn)g_api->function_at(D->request);
        if (vendor_has_any() && request) {
            int k;
            for (k = 0; k < 16; k++) g_ammo_before[ITEMS[k]] = (int32_t)rd32(D->ammo + 4u * ITEMS[k]);
            g_pv = 1;
            g_pv_wait = 60;
            if (request(5, 1, 0, 0, 0) != 0) g_pv = 0;
        }
    }
    /* the game's own vendor notice (as UpdateMoby_11: TryClaimNotice(1, its text, 1) each tick in
     * reach), its text the mod's while in the room */
    if (g_in_room) {
        typedef int (*notice_fn)(int, int, int);
        notice_fn notice = (notice_fn)g_api->function_at(D->notice);
        if (notice) notice(1, D->prompt_text, 1);
    }
}

static openrac_gaddr shop_text(int32_t id, uint32_t original);
static char g_names[ITEM_COUNT][96];
static int32_t g_names_label[ITEM_COUNT];

static int g_text_depth; /* a text asked from inside the mod's own text hook (NG++ asks again) */
/* NG++'s damage factor for `item`'s tier (its README: Alpha x1.5 ... Eta x5.5), read from the
 * name the menus last showed for it ("Platinum Alpha Megarocket Cannon"); 1 with no tier (or no
 * name seen yet). */
static float ngpp_tier(int item) {
    static const char* const W[] = {"Alpha", "Beta", "Gamma", "Delta", "Epsilon", "Zeta", "Eta"};
    static const float F[] = {1.5f, 2.0f, 2.5f, 3.0f, 3.75f, 4.5f, 5.5f};
    const char* n;
    int k, i;
    if (item < 0 || item >= ITEM_COUNT) return 1.0f;
    for (n = g_names[item]; *n;) {
        while (*n == ' ') n++;
        for (k = 0; k < 7; k++) {
            for (i = 0; W[k][i] && n[i] == W[k][i]; i++) {}
            if (!W[k][i] && (n[i] == ' ' || !n[i])) return F[k];
        }
        while (*n && *n != ' ') n++;
    }
    return 1.0f;
}
static int32_t text_by_id_inner(int32_t id);
static int32_t text_by_id(int32_t id) {
    int32_t r;
    /* NG++ builds its tier's name from the game's text again: that inner text is passed through,
     * or it would come back "Platinum Ultra ..." and the tier be put before it */
    if (g_text_depth) return g_text_original(id);
    g_text_depth = 1;
    r = text_by_id_inner(id);
    g_text_depth = 0;
    return r;
}
static int32_t text_by_id_inner(int32_t id) {
    int32_t text = g_text_original(id);
    openrac_gaddr shop_line = shop_text(id, (uint32_t)text);
    if (shop_line || (shop_line = vendor_text(id, (uint32_t)text)) != 0) return (int32_t)shop_line;
    static const char PREFIX[] = "Platinum ";
    char buf[1024];
    uint32_t a = (uint32_t)text, g, e;
    int n = 0, i, item, wheel = 0;
    /* The chain's string may be in the port's text slots (NG++'s tier names), above main memory. */
    if (!g_effective || !g_guest_text || id <= 0 || a < 0x100000u) return text;
    if (!g_table || g_api->loaded_level() < 0 || (item = platinum_name(id, &wheel)) < 0) return text;
    /* The quick select's name: the game's own (+0x48) through the chain. It can come back without
     * NG++'s tier ("Ultra" for "Gamma"): then the menus' kept name, when it has a tier. (0.6.2 used
     * the label, +0x08, there: the Mega Kilonoid's label is the unused "Mega Ultranoid".) */
    {
        int32_t label = (int32_t)rd32(row_of(item) + ROW_LABEL);
        int in_wheel = wheel && (e = wheel_element()) != 0 && rd8(e + 0x70);
        for (i = 0; PREFIX[i]; i++) buf[n++] = PREFIX[i];
        while (n < (int)sizeof buf - 1 && rd8(a)) buf[n++] = (char)rd8(a++);
        buf[n] = 0;
        /* The name as the weapons screen and the menus get it (NG++'s tier in it) is kept per weapon;
         * inside the quick select the chain can answer the version's name without the tier, so the
         * kept one is used there. */
        if (!in_wheel && n < 96) {
            for (i = 0; i <= n; i++) g_names[item][i] = buf[i];
            g_names_label[item] = label;
        } else if (in_wheel && g_names_label[item] == label && g_names[item][0] && ngpp_tier(item) != 1.0f) {
            for (n = 0; g_names[item][n]; n++) buf[n] = g_names[item][n];
            buf[n] = 0;
        }
    }
    g = g_guest_text(g_mod, buf);
    if (!g) return text;
    /* The quick select's name, while it shows: the mod draws it; the game gets an empty one. */
    if (wheel && (e = wheel_element()) != 0 && rd8(e + 0x70)) {
        uint32_t empty = g_guest_text(g_mod, "");
        if (empty && wheel_draw(e, g, rd16(row_of(item) + 0x88) != 0)) {
            return (int32_t)empty;
        }
    }
    return (int32_t)g;
}

/* --- icons ----------------------------------------------------------------------------------- */

/* A Platinum weapon's icon and name in the quick select and the weapons screen take a cool
 * blue-silver, in place of NG++'s tier colour. 0x00BBGGRR. */
#define ICON_PLATINUM 0x00FFD4C0u

/* The vendor's list icons: every entry's in platinum in the Platinum vendor; in a normal weapon
 * vendor the ammo entries of a weapon owned as Platinum. DrawVendorItemSelectList (func_002F9C80)
 * asks Item_VersionColor once for each row it draws, rows cursor-5 to cursor+6 within the list, in
 * order: Vendor_DrawList counts them so each call knows its row. */
static openrac_rac2_Item_VersionColor g_version_color_original;
static openrac_rac2_Vendor_DrawList g_draw_list_original;
static int g_dl_row = -1;
static void draw_list(void) {
    int cursor = (int32_t)rd32(R(D->vendor) + 0x80);
    g_dl_row = cursor - 5 < 0 ? 0 : cursor - 5;
    g_draw_list_original();
    g_dl_row = -1;
}
static uint32_t version_color(int32_t kind) {
    uint32_t c = g_version_color_original(kind);
    if (g_pv == 2) return (c & 0xFF000000u) | ICON_PLATINUM;
    if (g_dl_row >= 0) {
        uint32_t v = R(D->vendor), e = v + 0x140u + 0x18u * (uint32_t)g_dl_row;
        int row = g_dl_row++, item = (int32_t)rd32(e);
        if (row < (int32_t)rd32(v + 0x740) && rd32(v + 0x50) == 0 && rd32(e + 4) == 1 && item > 0 && item < ITEM_COUNT &&
            (g_effective & bit(item)))
            return (c & 0xFF000000u) | ICON_PLATINUM;
    }
    return c;
}

static void item_colors(int32_t id, uint32_t first, uint32_t second, uint32_t tint) {
    g_colors_original(id, first, second, tint);
    if (!tint || id <= 0 || id >= ITEM_COUNT || !(g_effective & bit(id))) return;
    wr32(tint, (rd32(tint) & 0xFF000000u) | ICON_PLATINUM);
}

/* --- Slim Cognito's weapon mods in raritanium ------------------------------------------------- *
 * The Ship Shack's weapon mods are the vendor's mode 1 (UpdateItemPurchaseConfirmation,
 * L00_00373F48): rows +0x140 the mod (category), +0x144 the weapon (item), +0x148 the price in
 * Platinum Bolts, 16 bytes each, the count at +0x740, cursor +0x80, state +0x84 (2 asking, 3 asked,
 * 4 buying). It buys when the Platinum Bolts available (collected less spent, at most 40) are the
 * price, spends them and sets bit (category * 2) of the weapon's mod byte. The mod shows each price
 * x30 in raritanium; on a confirm it gives the game a price of 0 (enough raritanium: the game sells
 * for no bolts) or 255 (not enough: the game refuses), and takes the raritanium once the mod's bit
 * is set. The price lines' formats ("%s %s %s", "%s %d %s", level data) become "%s" while the shop
 * shows, and their labels carry the raritanium figures. */
#define BOLT_RARITANIUM 30
#define SHOP_ROWS 54
static int g_shop;                  /* the shop showed last tick */
static int32_t g_pb[SHOP_ROWS], g_written[SHOP_ROWS];
static int g_hold = -1, g_hold_price, g_hold_item, g_hold_bit, g_hold_had;
static uint32_t g_formats;          /* "%s %s %s", then "%s %d %s" 16 bytes on; 0 not patched */
static uint8_t g_format_bytes[2][9];

static uint32_t shop_row(int i) { return R(D->vendor) + 0x140u + 16u * (uint32_t)i; }
static int32_t raritanium_now(void) { return (int32_t)rd32(D->progress + 4u); }

static uint32_t find_formats(void) {
    static const char A[] = "%s %s %s", B[] = "%s %d %s";
    int level = g_api->loaded_level();
    uint32_t base = g_api->relocate_level_data(level, 0x1AC000u), a;
    int i, ok;
    if (!in_ram(base)) return 0;
    for (a = base; a < base + 0x3000u; a += 4) {
        for (ok = 1, i = 0; i < 9 && ok; i++)
            ok = rd8(a + (uint32_t)i) == (uint8_t)A[i] && rd8(a + 16u + (uint32_t)i) == (uint8_t)B[i];
        if (ok) return a;
    }
    return 0;
}

static void formats(int patch) {
    int k, i;
    if (patch && !g_formats && (g_formats = find_formats()) != 0) {
        for (k = 0; k < 2; k++)
            for (i = 0; i < 9; i++) g_format_bytes[k][i] = rd8(g_formats + 16u * (uint32_t)k + (uint32_t)i);
        for (k = 0; k < 2; k++) {
            uint32_t f = g_formats + 16u * (uint32_t)k;
            *(volatile uint8_t*)(g_api->memory + f) = '%';
            *(volatile uint8_t*)(g_api->memory + f + 1) = 's';
            *(volatile uint8_t*)(g_api->memory + f + 2) = 0;
        }
    } else if (!patch && g_formats) {
        for (k = 0; k < 2; k++)
            for (i = 0; i < 9; i++)
                *(volatile uint8_t*)(g_api->memory + g_formats + 16u * (uint32_t)k + (uint32_t)i) = g_format_bytes[k][i];
        g_formats = 0;
    }
}

static int mod_bit(int item, int bit_) { return (rd8(D->mods + (uint32_t)item) >> bit_) & 1; }

static void shop(void) {
    uint32_t v = R(D->vendor);
    int open = (int32_t)rd32(D->game_mode) == 5 && (int32_t)rd32(v + 0x50) == 1;
    int count, state, cursor, i;
    if (!open) {
        if (g_shop) formats(0);
        g_shop = 0;
        g_hold = -1;
        return;
    }
    if (!g_shop) {
        for (i = 0; i < SHOP_ROWS; i++) g_written[i] = -1;
        g_shop = 1;
        formats(1);
    }
    count = (int32_t)rd32(v + 0x740);
    state = (int32_t)rd32(v + 0x84);
    cursor = (int32_t)rd32(v + 0x80);
    if (count < 0 || count > SHOP_ROWS) return;

    /* A confirm that went through: the mod's bit is set, so the raritanium is taken. */
    if (g_hold >= 0 && state != 3 && state != 4) {
        if (g_hold_price >= 0 && !g_hold_had && mod_bit(g_hold_item, g_hold_bit)) {
            int32_t r = raritanium_now() - g_hold_price;
            wr32(D->progress + 4u, (uint32_t)(r < 0 ? 0 : r));
        }
        g_hold = -1;
    }
    /* A confirm: the game checks the price on its next tick. */
    if (g_hold < 0 && state == 3 && cursor >= 0 && cursor < count) {
        uint32_t row = shop_row(cursor);
        g_hold = cursor;
        g_hold_item = (int32_t)rd32(row + 4);
        g_hold_bit = 2 * (int32_t)rd32(row);
        g_hold_had = g_hold_item >= 0 && g_hold_item < ITEM_COUNT && g_hold_bit >= 0 && g_hold_bit < 8 &&
                     mod_bit(g_hold_item, g_hold_bit);
        g_hold_price = g_pb[cursor] * BOLT_RARITANIUM;
        if (raritanium_now() < g_hold_price) g_hold_price = -1; /* refused: 255 */
    }
    for (i = 0; i < count; i++) {
        uint32_t cost = shop_row(i) + 8u;
        int32_t now = (int32_t)rd32(cost), want;
        if (now != g_written[i]) g_pb[i] = now; /* the game's own price (the list was built again) */
        want = (i == g_hold) ? (g_hold_price >= 0 ? 0 : 255) : g_pb[i] * BOLT_RARITANIUM;
        if (now != want) wr32(cost, (uint32_t)want);
        g_written[i] = want;
    }
}

static void put_number(char* buf, int* n, int32_t v) {
    char d[16];
    int k = 0, g = 0;
    if (v < 0) v = 0;
    do {
        if (g == 3) d[k++] = ',', g = 0;
        d[k++] = (char)('0' + v % 10);
        g++;
    } while ((v /= 10) && k < 15);
    while (k) buf[(*n)++] = d[--k];
}

/* The shop's labels while it shows: "<label> <price> Raritanium", "<you have> <raritanium> Raritanium",
 * the unit "Raritanium". Returns 0 for another text. */
static openrac_gaddr shop_text(int32_t id, uint32_t original) {
    char buf[256];
    int n = 0, which;
    uint32_t v;
    const char* c;
    if (!g_shop || !g_formats || !g_guest_text) return 0;
    for (which = 0; which < 3 && D->texts[which] != id; which++) {}
    if (which == 3) return 0;
    if (which != 1) {
        while (n < 200 && original >= 0x100000u && rd8(original)) buf[n++] = (char)rd8(original++);
        buf[n++] = ' ';
        if (which == 0) {
            int cursor = (int32_t)rd32(R(D->vendor) + 0x80);
            put_number(buf, &n, (cursor >= 0 && cursor < SHOP_ROWS) ? g_pb[cursor] * BOLT_RARITANIUM : 0);
        } else {
            put_number(buf, &n, raritanium_now());
        }
        buf[n++] = ' ';
    }
    for (c = "Raritanium"; *c; c++) buf[n++] = *c;
    buf[n] = 0;
    v = (uint32_t)g_guest_text(g_mod, buf);
    return v;
}

/* --- Tabora and Grelbin ---------------------------------------------------------------------- */

/* Tabora (8) or Grelbin (19), only once that level is the one loaded: the game's level number
 * changes as a save is loaded, before the level itself is (0.7.2 then reached for Tabora's data while
 * another level was still in memory). */
static int mining_level(void) {
    int l = g_api->loaded_level();
    return (l == 8 || l == 19) && (int32_t)rd32(D->map) == l ? l : -1;
}

static void raritanium(void) {
    uint32_t at = D->progress + 4u;
    int32_t r = (int32_t)rd32(at);
    if (mining_level() < 0) {
        g_rar_last = -1;
        return;
    }
    /* Raritanium comes only from mining here, one crystal at a time (raritanium_pickup_update:
     * +1). The ship isn't checked: 0.7.4's log had hero +0x1830 out of main memory as a crystal
     * counted. A jump of more than a few (a save loaded) is left alone, and the clock resets it. */
    if (S.rar && g_rar_last >= 0 && r > g_rar_last && r - g_rar_last <= 5) {
        r += 2 * (r - g_rar_last);
        wr32(at, (uint32_t)r);
    }
    g_rar_last = r;
}

/* The level's three max-health floats (8, 8, 200) find the vehicle's data; its top speed (80) is the
 * float 0xC8 before them. Health is never written: the vehicle reads it once, as it is boarded. */
static const float HP[3] = {8.0f, 8.0f, 200.0f};
#define SPEED 80.0f
#define SPEED_SCALE 0.7f
#define HP_SCALE 4.0f

static int hp_at(uint32_t a) {
    int i;
    for (i = 0; i < 3; i++)
        if (rdf(a + 4u * (uint32_t)i) != HP[i]) return 0;
    return 1;
}

static uint32_t find_vehicle(int level) {
    uint32_t base = g_api->relocate_level_data(level, D->vehicle[level == 19]), a;
    if (!in_ram(base)) return 0;
    for (a = base - 0x200u; a <= base + 0x200u; a += 4)
        if (hp_at(a)) return a;
    return 0;
}

/* Puts the vehicle's top speed as the setting says (the level's data reloads with it). */
static void vehicle(void) {
    int level = mining_level();
    float want, now;
    if (level < 0) return;
    if (!g_vehicle_at) {
        if (!(g_vehicle_at = find_vehicle(level))) return;
    }
    want = SPEED * (S.vehicle ? SPEED_SCALE : 1.0f);
    now = rdf(g_vehicle_at - 0xC8u);
    if (now != want && (now == SPEED || now == SPEED * SPEED_SCALE)) wrf(g_vehicle_at - 0xC8u, want);
}

static void put_int(char* buf, int* n, int v) {
    char d[12];
    int k = 0;
    if (v < 0) buf[(*n)++] = '-', v = -v;
    do d[k++] = (char)('0' + v % 10); while ((v /= 10) && k < 11);
    while (k) buf[(*n)++] = d[--k];
}

/* Four times the health: once the vehicle has set its health from the level's max (its state 0), the
 * max, the health and the vehicle's own copy (pvars +0x60) are made four times. */
static void boost_vehicle(void) {
    uint32_t v = rd32(D->hero + 0x1830u), pv;
    float mx, hp;
    int i, original = 0;
    if (!S.vehicle || mining_level() < 0 || !in_ram(v) || rd16(v + 0xAA) != 0xEEF) return;
    pv = rd32(v + 0x68);
    mx = rdf(D->hero + 0x1840u);
    for (i = 0; i < 3; i++) original |= mx == HP[i];
    if (!original || !in_ram(pv)) return;
    hp = rdf(D->hero + 0x183Cu);
    if (hp <= 0.0f) return;
    wrf(D->hero + 0x1840u, mx * HP_SCALE);
    wrf(D->hero + 0x183Cu, hp * HP_SCALE);
    wrf(pv + 0x60, rdf(pv + 0x60) * HP_SCALE);
}

/* Resistance: the vehicle takes 5% of each hit (Moby_GetHitMessage's entry, damage +0x2C, scaled
 * once). With four times the health, a 30-point hit (challenge mode's crystal carriers) takes 1.5 of
 * 32: about 21 hits. */
#define VEHICLE_TAKES 0.05f
static uint32_t g_vehicle_entry;
static float g_vehicle_written = -1.0f;

static void stun_read(uint32_t moby, uint32_t hit);
static void read_hit(uint32_t moby, uint32_t hit);
static void read_platinum_hit(uint32_t moby, uint32_t hit, int item, int post, float d, uint32_t src);
static uint32_t get_hit(uint32_t moby, uint32_t mask, int32_t keep) {
    uint32_t hit;
    hit = g_get_hit_original(moby, mask, keep);
    if (hit && moby != rd32(D->hero + 0x2290u)) read_hit(moby, hit), stun_read(moby, hit);
    /* Tesla Barrier: the hits Ratchet reads while a Platinum one is up (+0x2C their damage) */
    if (hit && g_barrier && moby == rd32(D->hero + 0x2290u) && (g_effective & ~g_fx_off & bit(45))) {
        static uint32_t last_hit_at;
        static int last_tick = -1;
        float d = rdf(hit + 0x2C);
        if ((hit != last_hit_at || last_tick != g_now) && d > 0.0f && d < 100000.0f) {
            g_barrier_tally += d;
        }
        last_hit_at = hit;
        last_tick = g_now;
    }
    if (hit && S.vehicle && in_ram(moby) && rd16(moby + 0xAA) == 0xEEF) {
        float now = rdf(hit + 0x2C);
        if (hit != g_vehicle_entry || now != g_vehicle_written) {
            g_vehicle_entry = hit;
            g_vehicle_written = now * VEHICLE_TAKES;
            wrf(hit + 0x2C, g_vehicle_written);
        }
    }
    return hit;
}

static int32_t level_load(int32_t load, int32_t resume) {
    int32_t r = g_load_original(load, resume);
    g_vehicle_at = 0;
    g_rar_last = -1;
    vehicle();
    return r;
}

/* --- the Platinum weapons' effects (0.4.0) ---------------------------------------------------- *
 * NG++'s ways (combat.cpp, perks.cpp, shots.cpp): a hit's weapon is its source moby's class's
 * (kHitSources) or the one in hand; extra hits go through Moby_PostHit's original with the
 * weapon's own request (inside the hit) or a copy of its last one on the game's stack (later,
 * from the hero); a stun is OpenRAC 1.29's moby_status freeze; speeds and fire rates are the
 * weapon's record (weapon_record: +0x50 shot speed, +0x54 shots a second), the record's own value
 * kept and given back. Each weapon's effects can be turned off in its settings. Damage is always the
 * owned version's (NG++'s tier on top, as it scales every hit posted through it). */

typedef struct { uint32_t size; int32_t item, slot, oclass, owner, target; uint32_t serial, flags; float pos[3], dir[3], speed; } pw_shot;
typedef struct { uint32_t size; int32_t item, slot, oclass, owner, target; uint32_t serial, flags; int32_t reason; float pos[3]; } pw_shot_end;
typedef int (*on_fire_fn)(openrac_mod*, void (*)(void*, const pw_shot*), void*);
typedef int (*on_end_fn)(openrac_mod*, void (*)(void*, const pw_shot_end*), void*);
typedef uint32_t (*record_fn)(openrac_mod*, int32_t);
#define OFF_ON_FIRE 1464u
#define OFF_ON_END 1480u
#define OFF_RECORD 1512u
static record_fn g_record;
static openrac_rac2_Moby_PostHit g_post_original;
static openrac_rac2_Moby_RecordDeath g_death_original;

#define HIT_SOURCE 0x10u
#define HIT_DAMAGE 0x1Cu
#define REQ_BYTES 0x40u
#define SECOND (D == &DISCS[2] ? 50 : 60) /* game ticks a second: PAL runs at 50 */

/* Each Platinum weapon's settings ("<key>_effects_off", "<key>_visuals_off"), by its place in ITEMS. */
static const char* const WEAPON_KEYS[16] = {"lancer", "nuke", "multistar", "hk22", "vaporizer", "megaturret",
    "blitz", "kilonoid", "meteor", "bouncer", "megarocket", "plasma", "tetrabomb", "tankbot", "sheepinator", "tesla"};
/* g_now: game ticks (declared with pad) */

static void put_int(char* buf, int* n, int v);
/* A Platinum weapon whose effects the player hasn't turned off. */
static int g_ice; /* item 29 is NG++'s Ice Gun (its tiers with the Ice Gun setting): Platinum's look, no effect */
static int fx(int item) { return item >= 0 && item < 64 && !(item == 29 && g_ice) && (g_effective & ~g_fx_off & bit(item)); }

/* Moby slots and their mobys. */
static uint32_t moby_base(void) { return rd32(R(D->mobys)); }
static uint32_t moby_end(void) { return rd32(R(D->mobys) + 8u); }
static uint32_t hero_moby(void) { return rd32(D->hero + 0x2290u); }
static int live(uint32_t m) { return in_ram(m) && rd8(m + 0x20) < 0x80; }
static int enemy(uint32_t m) {
    uint32_t info;
    if (!live(m) || m == hero_moby()) return 0;
    info = rd32(m + 0x24u);
    return in_ram(info) && (int16_t)rd16(info + 0x46u) == 5;
}
static float dist2(uint32_t m, const float* p) {
    float x = rdf(m + 0x10) - p[0], y = rdf(m + 0x14) - p[1], z = rdf(m + 0x18) - p[2];
    return x * x + y * y + z * z;
}
/* A boss of the level (NG++'s kBossClasses) alive within 80 units: taken as its health bar shown. */
static const int16_t BOSSES[] = {2644, 2701, 2702, 2552, 2628, 3210, 3679, 3973, 2874, 3402, 4785, 3961, 3145, 3806, 3967, 4623, 4576};
static int g_boss_tick = -1, g_boss_near;
static int boss_near(void) {
    uint32_t m, end = moby_end();
    float p[3];
    unsigned k;
    if (g_boss_tick == g_now) return g_boss_near;
    g_boss_tick = g_now, g_boss_near = 0;
    p[0] = rdf(D->hero + 0x80), p[1] = rdf(D->hero + 0x84), p[2] = rdf(D->hero + 0x88);
    for (m = moby_base(); in_ram(m) && m + 0x100u <= end && !g_boss_near; m += 0x100u) {
        int c = rd16(m + 0xAA);
        for (k = 0; k < sizeof BOSSES / sizeof BOSSES[0]; k++)
            if (BOSSES[k] == c && live(m) && dist2(m, p) < 80.0f * 80.0f) g_boss_near = 1;
    }
    return g_boss_near;
}
/* The game's own stun: an enemy reads its hits in moby_apply_damage_to_object (func_002B0ED8, boot code
 * copied into each level), which picks a reaction from the damage against its health - and always the
 * flinch (2) when the hit's source (message +0x20) is the wrench (class 71), unless the enemy is set
 * against it (bosses). stun() marks the enemy; the next hit message it reads (Moby_GetHitMessage)
 * gets the wrench as its source. A stun lasts the enemy's own flinch; one already flinching takes a
 * new one only once its animation is done (the game's rule), so steady hits lock it. */
#define STUNS 24
static uint32_t g_stun[STUNS];
static int g_stun_until[STUNS];
static uint32_t g_wrench;
static int g_wrench_tick = -1;
static void stun(uint32_t m) {
    int i, j = 0;
    for (i = 0; i < STUNS; i++) {
        if (g_stun[i] == m) { j = i; break; }
        if (g_stun_until[i] - g_stun_until[j] < 0) j = i; /* the oldest */
    }
    g_stun[j] = m;
    g_stun_until[j] = g_now + 3;
}
static uint32_t wrench(void) {
    uint32_t m, end;
    if (g_wrench_tick == g_now) return g_wrench;
    g_wrench_tick = g_now;
    if (g_wrench && live(g_wrench) && rd16(g_wrench + 0xAA) == 71) return g_wrench;
    g_wrench = 0;
    for (m = moby_base(), end = moby_end(); in_ram(m) && m + 0x100u <= end && !g_wrench; m += 0x100u)
        if (live(m) && rd16(m + 0xAA) == 71) g_wrench = m;
    return g_wrench;
}
static void stun_read(uint32_t moby, uint32_t hit) {
    int i;
    for (i = 0; i < STUNS; i++)
        if (g_stun[i] == moby && g_stun_until[i] - g_now >= 0) {
            uint32_t w = wrench();
            g_stun[i] = 0;
            if (w) wr32(hit + 0x20, w);
            return;
        }
}

/* The weapon a hit is from: its source's class's (NG++'s kHitSources), else the one in hand. */
static const uint16_t SOURCES[][2] = {{1490, 30}, {3077, 30}, {1489, 26}, {2801, 26}, {1481, 29}, {4406, 29},
    {1486, 24}, {1497, 24}, {3329, 24}, {1498, 27}, {3300, 42}, {3684, 37}, {3070, 42}, {3301, 42},
    {3790, 37}, {3755, 32}, {2652, 45}, {4498, 45}, {3146, 28}, {4966, 41}, {4967, 41}, {2661, 41}, {3162, 41}, {2818, 31}, {3250, 31}, {3209, 30}, {3319, 23}};
static int turret_missile(uint32_t src);
static int hit_item(uint32_t request) {
    uint32_t src = rd32(request + HIT_SOURCE);
    unsigned i;
    if (in_ram(src)) {
        int c = rd16(src + 0xAA);
        for (i = 0; i < sizeof SOURCES / sizeof SOURCES[0]; i++)
            if (SOURCES[i][0] == c) return SOURCES[i][1];
        if (turret_missile(src)) return 41;
    }
    return (int32_t)rd32(D->hero + 0x1248u);
}

/* Each weapon's last request, for hits posted later. */
static uint8_t g_req[64][REQ_BYTES];
static uint64_t g_have_req;
static int g_posting; /* the mod's own hits: no effects from them */
static void post_later(int item, uint32_t victim, float damage) {
    openrac_gaddr saved = 0, room;
    uint32_t k;
    if (!(g_have_req & bit(item))) { /* none of its own yet: any weapon's will do as a form */
        int k2;
        for (k2 = 0; k2 < 64 && !(g_have_req & bit(k2)); k2++) {}
        if (k2 == 64) return;
        item = k2;
    }
    if (damage <= 0.0f || !enemy(victim)) return;
    room = g_api->stack_push(REQ_BYTES, &saved);
    for (k = 0; k < REQ_BYTES; k++) *(volatile uint8_t*)(g_api->memory + room + k) = g_req[item][k];
    wrf(room + HIT_DAMAGE, damage);
    wr32(room + HIT_SOURCE, hero_moby());
    g_posting++;
    g_post_original(victim, room);
    g_posting--;
    g_api->stack_pop(saved);
}
static float req_damage(int item) {
    uint32_t k = 0;
    float f;
    uint8_t* b = (uint8_t*)&f;
    for (k = 0; k < 4; k++) b[k] = g_req[item][HIT_DAMAGE + k];
    return f;
}
/* Every enemy within `r` of `p` (but `skip`) hit by `item` for `damage`. */
static void burst(int item, const float* p, float r, float damage, uint32_t skip) {
    uint32_t m, end = moby_end();
    int n = 0;
    for (m = moby_base(); in_ram(m) && m + 0x100u <= end && n < 24; m += 0x100u)
        if (m != skip && enemy(m) && dist2(m, p) <= r * r) {
            post_later(item, m, damage);
            n++;
        }
}

/* Kilonoid: +2% for every Kilonoid hit the same enemy has taken (at most +100%), added to NG++'s tier
 * factor. Counted per enemy (by moby and class), with no time limit; cleared when it dies. */
#define MARKS 64
static uint32_t g_mark[MARKS][2]; /* victim, class << 16 | hits */
static int mark_at(uint32_t victim) {
    int i;
    for (i = 0; i < MARKS; i++)
        if (g_mark[i][0] == victim && (g_mark[i][1] >> 16) == rd16(victim + 0xAA)) return i;
    return -1;
}
static int kilonoid_marks(uint32_t victim) {
    int i = mark_at(victim);
    return i < 0 ? 0 : (int)(g_mark[i][1] & 0xFFFFu);
}
static void kilonoid_mark(uint32_t victim) {
    int i = mark_at(victim), k;
    if (i < 0) {
        for (i = 0, k = 1; k < MARKS; k++) /* a free one, else the one with fewest hits */
            if (!g_mark[i][0]) break;
            else if (!g_mark[k][0] || (g_mark[k][1] & 0xFFFFu) < (g_mark[i][1] & 0xFFFFu)) i = k;
        g_mark[i][0] = victim;
        g_mark[i][1] = (uint32_t)rd16(victim + 0xAA) << 16;
    }
    if ((g_mark[i][1] & 0xFFFFu) < 50u) g_mark[i][1]++;
}
static void kilonoid_clear(uint32_t victim) {
    int i = mark_at(victim);
    if (i >= 0) g_mark[i][0] = 0;
}

/* The weapon that last hit each enemy (for its death). */
#define LAST 32
static uint32_t g_last[LAST][4]; /* victim, item, tick, source */
static int g_last_next;
static void last_hit(uint32_t victim, int item, uint32_t src) {
    int i;
    for (i = 0; i < LAST && g_last[i][0] != victim; i++) {}
    if (i == LAST) i = g_last_next++ % LAST;
    g_last[i][0] = victim;
    g_last[i][1] = (uint32_t)item;
    g_last[i][2] = (uint32_t)g_now;
    g_last[i][3] = src;
}
/* Whether `item` hit `victim` within the last `ticks`. */
static int hit_lately(uint32_t victim, int item, int ticks) {
    int i;
    for (i = 0; i < LAST; i++)
        if (g_last[i][0] == victim && (int)g_last[i][1] == item && g_now - (int)g_last[i][2] <= ticks) return 1;
    return 0;
}

/* A hit as an enemy reads it (Moby_GetHitMessage: +0x20 the source, +0x2C the damage, after NG++).
 * The Heavy Lancer's (shot class 3209), Vaporizer's and Kilonoid's hits don't reach post_hit (0.6.3's
 * log: "not seen by post_hit"), so NG++ never scales them either; their effects are here. Each
 * message once (an enemy can read one more than once). */
static int item_of_source(uint32_t src) {
    unsigned i;
    int k;
    for (k = 0; k < 2 && in_ram(src); k++, src = rd32(src + 0xB8)) { /* the source, then its owner */
        int c = rd16(src + 0xAA);
        for (i = 0; i < sizeof SOURCES / sizeof SOURCES[0]; i++)
            if (SOURCES[i][0] == c) return SOURCES[i][1];
    }
    return (int32_t)rd32(D->hero + 0x1248u);
}
/* Heavy Lancer: its 1st, 6th, 11th... hit on an enemy pushes it 2 units away from Ratchet (level
 * ground only: over 4 ticks, a step the level's walls block is left out). */
static float sqrtf_(float x);
#define PUSHES 16
static uint32_t g_lancer_hits[PUSHES][2]; /* enemy, hits */
static uint32_t g_push[PUSHES];
static float g_push_step[PUSHES][2];
static int g_push_left[PUSHES];
static void lancer_push(uint32_t e) {
    int i, k = 0;
    float dx, dy, l;
    for (i = 0; i < PUSHES && g_lancer_hits[i][0] != e; i++) {}
    if (i == PUSHES) {
        for (i = 0; i < PUSHES && g_lancer_hits[i][0] && enemy(g_lancer_hits[i][0]); i++) {}
        if (i == PUSHES) i = 0;
        g_lancer_hits[i][0] = e, g_lancer_hits[i][1] = 0;
    }
    if (g_lancer_hits[i][1]++ % 5) return; /* the first hit, then every fifth */
    dx = rdf(e + 0x10) - rdf(D->hero + 0x80);
    dy = rdf(e + 0x14) - rdf(D->hero + 0x84);
    l = sqrtf_(dx * dx + dy * dy);
    if (l < 0.01f) return;
    for (i = 0; i < PUSHES; i++) {
        if (g_push[i] == e) { k = i; break; }
        if (!g_push_left[i]) k = i;
    }
    g_push[k] = e, g_push_left[k] = 4;
    g_push_step[k][0] = dx / l * 0.5f, g_push_step[k][1] = dy / l * 0.5f;
}
static int level_blocked(const float* a, const float* b);
static void pushes_tick(void) {
    int i;
    for (i = 0; i < PUSHES; i++) {
        uint32_t e = g_push[i];
        float from[3], to[3];
        if (!g_push_left[i]) continue;
        g_push_left[i]--;
        if (!enemy(e)) { g_push_left[i] = 0; continue; }
        from[0] = rdf(e + 0x10), from[1] = rdf(e + 0x14), from[2] = rdf(e + 0x18) + 0.5f;
        to[0] = from[0] + g_push_step[i][0], to[1] = from[1] + g_push_step[i][1], to[2] = from[2];
        if (level_blocked(from, to)) {
            g_push_left[i] = 0;
            continue;
        }
        wrf(e + 0x10, to[0]), wrf(e + 0x14, to[1]);
    }
}
/* Black Sheepinator: an enemy a Dark Sheep's explosion hurts (moby_explode_and_hurt_nearby: the
 * sheep, class 3760, the hit's source) takes 30% more from every other hit for 15 s. */
#define SHEEP_HURT 16
static uint32_t g_sheep_hurt[SHEEP_HURT];
static int g_sheep_hurt_until[SHEEP_HURT];
static int sheep_hurt(uint32_t e) {
    int i;
    for (i = 0; i < SHEEP_HURT; i++)
        if (g_sheep_hurt[i] == e && g_sheep_hurt_until[i] - g_now > 0) return 1;
    return 0;
}
static void sheep_hurt_mark(uint32_t e) {
    int i, k = 0;
    for (i = 0; i < SHEEP_HURT; i++) {
        if (g_sheep_hurt[i] == e) { k = i; break; }
        if (g_sheep_hurt_until[i] - g_sheep_hurt_until[k] < 0) k = i; /* else the one ending first */
    }
    g_sheep_hurt[k] = e;
    g_sheep_hurt_until[k] = g_now + 15 * SECOND;
}
static void read_hit(uint32_t moby, uint32_t hit) {
    static uint32_t seen[16][2];
    static int seen_at[16], seen_next;
    uint32_t src = rd32(hit + 0x20);
    float d = rdf(hit + 0x2C);
    int item, k, post;
    if (!g_effective || !enemy(moby) || !(d > 0.0f && d < 100000.0f)) return;
    for (k = 0; k < 16; k++)
        if (seen[k][0] == hit && seen[k][1] == moby && g_now - seen_at[k] <= 1) return;
    k = seen_next++ % 16;
    seen[k][0] = hit, seen[k][1] = moby, seen_at[k] = g_now;
    if (in_ram(src) && rd16(src + 0xAA) == 3760) { /* a Dark Sheep's explosion */
        if (fx(16)) sheep_hurt_mark(moby);
        return;
    }
    item = item_of_source(src);
    post = hit_lately(moby, item, 1);
    if (item >= 0 && item < 64 && (g_effective & bit(item))) read_platinum_hit(moby, hit, item, post, d, src);
    if (sheep_hurt(moby)) wrf(hit + 0x2C, rdf(hit + 0x2C) * 1.3f);
}
static void read_platinum_hit(uint32_t moby, uint32_t hit, int item, int post, float d, uint32_t src) {
    if (item == 30 && fx(30)) lancer_push(moby);
    if (item == 23 && fx(23) && !post) { /* +50% of its own damage (post_hit does it when it sees the hit) */
        wrf(hit + 0x2C, d * 1.5f);
    }
    if (item == 31 && fx(31)) { /* +2% a hit on that enemy (its own count, at most +100%) added to NG++'s tier */
        int n = kilonoid_marks(moby);
        if (n > 0) {
            float t = post ? ngpp_tier(31) : 1.0f;
            wrf(hit + 0x2C, d * (t + 0.02f * (float)n) / t);
        }
        kilonoid_mark(moby);
    }
    if (!post && (item == 30 || item == 23 || item == 31)) last_hit(moby, item, src);
}

/* Kilonoid fire rate: each drone (class 2818, kilonoid_fire_shot L00_003D40D8: pvars +0x28 its
 * target, f32 +0x3C its cooldown, 1/rate + up to 0.17 s as it fires) counts down 2% faster for every
 * Kilonoid hit its target has taken (at most 100%: twice as fast). */
static uint32_t g_drone[8];
static float g_drone_cool[8];
static void drones_tick(void) {
    uint32_t m, end = moby_end(), pv, t;
    int k, f;
    float now, b;
    for (m = moby_base(); in_ram(m) && m + 0x100u <= end; m += 0x100u) {
        if (!live(m) || rd16(m + 0xAA) != 2818 || !in_ram(pv = rd32(m + 0x68))) continue;
        for (k = 0, f = -1; k < 8; k++) {
            if (g_drone[k] == m) { f = k; break; }
            if (f < 0 && !(g_drone[k] && live(g_drone[k]) && rd16(g_drone[k] + 0xAA) == 2818)) f = k;
        }
        if (f < 0) continue;
        if (g_drone[f] != m) g_drone[f] = m, g_drone_cool[f] = 0.0f;
        now = rdf(pv + 0x3C);
        t = rd32(pv + 0x28);
        b = in_ram(t) ? 0.02f * (float)kilonoid_marks(t) : 0.0f;
        if (b > 0.0f && now > 0.0f && now < g_drone_cool[f]) {
            now -= (g_drone_cool[f] - now) * b;
            wrf(pv + 0x3C, now > 0.0f ? now : 0.0f);
        }
        g_drone_cool[f] = now > 0.0f ? now : 0.0f;
    }
}

/* Plasma Storm: its orb (class 2473, UpdateMovingEffectState, L00_003B9CB8) flies (phase 0/1) and
 * each tick sends an arc (spark_spawn_orbiting_record, func_L00_003BB8B8) at each enemy within 15
 * units its tracker (pair_is_owner_key_free: the orb and that enemy, 120 ticks) hasn't had yet, 15 at
 * most; then fades (2, 40 ticks; its arcs still fly and hit). As a Platinum one's flight ends the
 * mod sends one more arc at every enemy within 15 units, the tracker passed over. */
static const uint32_t ORBIT_NTSC[31] = {0x3BB8B8, 0x3B7870, 0x3C7E50, 0x3CD198, 0x3E9278, 0x3D43B0, 0x4065D0, 0x3B17A0, 0x3D5578, 0x3C3680, 0x3D48D8, 0x3D2FA0, 0x3C6E18, 0x3C9560, 0x3CD218, 0x3D94B0, 0x3B9C00, 0x3CA780, 0x3DCF48, 0x3C1E78, 0x3DE058, 0, 0x3C7958, 0x3CF658, 0x3AF150, 0x3CD050, 0x3B9600, 0, 0, 0, 0x3C1E58};
static const uint32_t ORBIT_NTSC2[31] = {0x3BCD00, 0x3B8C78, 0x3C93A8, 0x3CE7A0, 0x3EA730, 0x3D5898, 0x407B20, 0x3B2A88, 0x3D69D0, 0x3C4AB8, 0x3D5DC0, 0x3D44A8, 0x3C81B8, 0x3CAA20, 0x3CE6E8, 0x3DA9A0, 0x3BB048, 0x3CBD08, 0x3DE380, 0x3C30B0, 0x3DF538, 0, 0x3C8DA0, 0x3D0AA0, 0x3B0590, 0x3CE538, 0x3BAAC8, 0, 0, 0, 0x3C23E0};
static const uint32_t ORBIT_PAL[31] = {0x3BF548, 0x3BB3F8, 0x3CBCE8, 0x3D12F0, 0x3ED1E8, 0x3D8118, 0x40A440, 0x3B5280, 0x3D9628, 0x3C7628, 0x3D8650, 0x3D6C70, 0x3CAB50, 0x3CD250, 0x3D1098, 0x3DD2C0, 0x3BD840, 0x3CEA60, 0x3E0BA8, 0x3C5C08, 0x3E1FE0, 0, 0x3CB620, 0x3D33E0, 0x3B2CA8, 0x3D0D08, 0x3BD308, 0, 0, 0, 0x3C5D10};
static void arc_to(uint32_t orb, uint32_t target) {
    const uint32_t* t = D == &DISCS[2] ? ORBIT_PAL : D == &DISCS[1] ? ORBIT_NTSC2 : ORBIT_NTSC;
    int level = g_api->loaded_level();
    typedef void (*arc_fn)(uint32_t, uint32_t, int32_t);
    arc_fn f;
    if (level < 0 || level > 30 || !t[level] || !(f = (arc_fn)g_api->function_at(t[level]))) return;
    f(orb, target, 10);
}
#define PLASMA 8
static uint32_t g_plasma[PLASMA];
static uint8_t g_plasma_state[PLASMA];
static void plasma_tick(void) {
    uint32_t m, end = moby_end();
    int i, j;
    for (i = 0; i < PLASMA; i++) {
        uint8_t st;
        if (!g_plasma[i]) continue;
        if (!live(g_plasma[i]) || rd16(g_plasma[i] + 0xAA) != 2473) { g_plasma[i] = 0; continue; }
        st = rd8(g_plasma[i] + 0x20);
        if (st == 2 && g_plasma_state[i] < 2) {
            float p[3];
            uint32_t t, e2 = moby_end();
            int n = 0;
            p[0] = rdf(g_plasma[i] + 0x10); p[1] = rdf(g_plasma[i] + 0x14); p[2] = rdf(g_plasma[i] + 0x18);
            for (t = moby_base(); in_ram(t) && t + 0x100u <= e2 && n < 15; t += 0x100u)
                if (enemy(t) && dist2(t, p) <= 225.0f) arc_to(g_plasma[i], t), n++;
        }
        g_plasma_state[i] = st;
    }
    for (m = moby_base(); in_ram(m) && m + 0x100u <= end; m += 0x100u) {
        if (!live(m) || rd16(m + 0xAA) != 2473) continue;
        for (i = 0, j = -1; i < PLASMA && g_plasma[i] != m; i++)
            if (!g_plasma[i] && j < 0) j = i;
        if (i == PLASMA && j >= 0) g_plasma[j] = m, g_plasma_state[j] = rd8(m + 0x20);
    }
}

/* Blitz Cannon: +20% fire rate for 4 s a kill, each its own. Mini-Nuke: its fields. */
#define BOOSTS 15 /* 1 + 0.2 x 15: at most 4x the fire rate */
#define BOOST_TIME (20 * SECOND) /* each boost lasts 20 s, all restarted on a weapon swap */
static int g_boost[BOOSTS];
static void blitz_boost(void) { /* a new boost; with all in use the one ending first is renewed */
    int i, k = 0;
    for (i = 0; i < BOOSTS; i++)
        if (g_boost[i] - g_boost[k] < 0) k = i;
    g_boost[k] = g_now + BOOST_TIME;
}
static int g_blitz_boss_tick = -1;
static uint32_t g_rand = 0x2545F491u;
static int chance(int percent) {
    g_rand = g_rand * 1664525u + 1013904223u + (uint32_t)g_now;
    return (int)((g_rand >> 16) % 100u) < percent;
}
#define FIELDS 4
static float g_field[FIELDS][4]; /* x y z, ticks left */
/* Mini-Nuke: where it goes off (its blast, class 3078, mini_nuke_blast_create; or its shot's end), an
 * invisible field 40 units round: each second for 4 s every enemy in it takes 10% of the blast's
 * damage (its last hit's, before NG++; else the record's +0x70). */
static void field_at(const float* p) {
    int i;
    for (i = 0; i < FIELDS; i++) /* the same blast seen twice (its moby and its shot's end) */
        if (g_field[i][3] > (float)(4 * SECOND - 20) && (g_field[i][0] - p[0]) * (g_field[i][0] - p[0]) +
            (g_field[i][1] - p[1]) * (g_field[i][1] - p[1]) + (g_field[i][2] - p[2]) * (g_field[i][2] - p[2]) < 100.0f) return;
    for (i = 0; i < FIELDS && g_field[i][3] > 0.0f; i++) {}
    if (i == FIELDS) return;
    g_field[i][0] = p[0]; g_field[i][1] = p[1]; g_field[i][2] = p[2];
    g_field[i][3] = (float)(4 * SECOND);
}
static float field_damage(void) {
    uint32_t rec;
    if (g_have_req & bit(42)) return req_damage(42) * 0.05f;
    rec = g_record ? g_record(g_mod, 42) : 0;
    return in_ram(rec) ? rdf(rec + 0x70) * 0.05f : 0.0f;
}
/* Its bombs: class 3300 (gravity_bomb_projectile_update L00_003EE920; the Gravity Bomb / Mini-Nuke
 * item 42): in state 2 it calls blast_spawn and deletes itself in the same update, so one gone from
 * the list went off where it was last seen. */
#define NUKES 8
static uint32_t g_nuke[NUKES];
static float g_nuke_at[NUKES][3];
static void nukes_tick(void) {
    uint32_t m, end = moby_end();
    int i, k;
    for (i = 0; i < NUKES; i++)
        if (g_nuke[i] && !(live(g_nuke[i]) && rd16(g_nuke[i] + 0xAA) == 3300)) {
            field_at(g_nuke_at[i]);
            g_nuke[i] = 0;
        }
    for (m = moby_base(); in_ram(m) && m + 0x100u <= end; m += 0x100u) {
        int f = -1;
        if (!live(m) || rd16(m + 0xAA) != 3300) continue;
        for (i = 0; i < NUKES && g_nuke[i] != m; i++) if (!g_nuke[i] && f < 0) f = i;
        if (i == NUKES) { if (f < 0) continue; i = f; g_nuke[i] = m; }
        for (k = 0; k < 3; k++) g_nuke_at[i][k] = rdf(m + 0x10 + 4u * (uint32_t)k);
    }
}
static uint32_t g_blast_seen[4];
static void blasts_tick(void) {
    uint32_t m, end = moby_end();
    int i;
    for (m = moby_base(); in_ram(m) && m + 0x100u <= end; m += 0x100u) {
        if (!live(m) || rd16(m + 0xAA) != 3078) continue;
        for (i = 0; i < 4 && g_blast_seen[i] != m; i++) {}
        if (i < 4) continue;
        for (i = 0; i < 3; i++) g_blast_seen[i] = g_blast_seen[i + 1];
        g_blast_seen[3] = m;
        {
            float p[3];
            p[0] = rdf(m + 0x10); p[1] = rdf(m + 0x14); p[2] = rdf(m + 0x18);
            field_at(p);
        }
    }
    for (i = 0; i < 4; i++) if (g_blast_seen[i] && !(live(g_blast_seen[i]) && rd16(g_blast_seen[i] + 0xAA) == 3078)) g_blast_seen[i] = 0;
}

static void turrets_tick(void);
static void tankbot_tick(void);
static int g_timer_shown = -1;
static void rings_tick(void);
static uint32_t nearest_live(const float* p, float r);
static void mines_tick(void);
static void missiles_tick(void);
static void bombs_tick(void);
/* The Tesla Barrier's own tendril (lightning_arc_spawn, func_L00_00412FF8: class 4501, from Ratchet to
 * its target; its hit when it lands is the barrier's). The game keeps four arc shapes (it counts them
 * mod 4), so the mod sends four at a time, 8 ticks apart; their own hits are dropped in post_hit (the
 * damage is the mod's). */
static const uint32_t ARC_NTSC[31] = {0x412FF8, 0x415418, 0x43E4A0, 0x423C18, 0x455600, 0x429538, 0x4625C0, 0x40D170, 0x42CF80, 0x420488, 0x42A4D8, 0x473190, 0x425510, 0x423700, 0x4311A0, 0x42CCB8, 0x41D348, 0x41D100, 0x43CDF8, 0x41F3C8, 0x43D898, 0, 0x414A20, 0x424540, 0x3F3800, 0x41BAD0, 0x4060D0, 0, 0, 0, 0x4138C8};
static const uint32_t ARC_NTSC2[31] = {0x4144F8, 0x416998, 0x43FCE8, 0x4252F0, 0x456DB0, 0x42B2C0, 0x463BD8, 0x40E520, 0x42E5E8, 0x421988, 0x42C218, 0x474C48, 0x426978, 0x424BD8, 0x432780, 0x42E260, 0x41E780, 0x41E790, 0x43E2E8, 0x4206F8, 0x43EE30, 0, 0x415F20, 0x425A40, 0x3F4CF8, 0x41D070, 0x407670, 0, 0, 0, 0x413F48};
static const uint32_t ARC_PAL[31] = {0x417ED0, 0x41A8A8, 0x443F08, 0x429150, 0x45B210, 0x42F0C0, 0x467940, 0x412078, 0x432770, 0x425BE8, 0x430258, 0x479570, 0x42A9C8, 0x428778, 0x436B58, 0x432010, 0x422718, 0x422920, 0x442200, 0x424A88, 0x443240, 0, 0x4199B8, 0x429920, 0x3F8398, 0x420B28, 0x40B0D8, 0, 0, 0, 0x418C08};
#define ARCQ 20
static uint32_t g_arc_queue[ARCQ], g_arc_sent[16];
static int g_arc_n, g_arc_wave, g_arc_until[16];
static int my_arc(uint32_t m) {
    int i;
    for (i = 0; i < 16; i++) if (m && g_arc_sent[i] == m && g_arc_until[i] - g_now > 0) return 1;
    return 0;
}
static void arcs_tick(void) {
    const uint32_t* t = D == &DISCS[2] ? ARC_PAL : D == &DISCS[1] ? ARC_NTSC2 : ARC_NTSC;
    int level = g_api->loaded_level(), k, i, j;
    typedef uint32_t (*arc_fn)(uint32_t, uint32_t);
    arc_fn f;
    if (!g_arc_n || g_now - g_arc_wave < 8) return;
    g_arc_wave = g_now;
    if (level < 0 || level > 30 || !t[level] || !(f = (arc_fn)g_api->function_at(t[level]))) { g_arc_n = 0; return; }
    for (k = 0; k < 4 && g_arc_n; k++) {
        uint32_t target = g_arc_queue[--g_arc_n], a;
        if (!live(target)) continue;
        a = f(target, 0);
        for (i = 0, j = 0; i < 16; i++) if (g_arc_until[i] - g_arc_until[j] < 0) j = i; /* the oldest */
        if (a) g_arc_sent[j] = a, g_arc_until[j] = g_now + 180;
    }
}
/* Tesla Barrier (classes 2652 / 4498, tesla_barrier_update, L00_003C3D90): while a Platinum one is
 * up, the damage of every hit on Ratchet and of its own arcs is added up; when it goes, every enemy
 * within 25 units is hit for 30% of that and gets the barrier's own tendril. Its colour (pvars +8, tweened by the game each tick
 * from the level's g_tesla_barrier_alt_color_a/b to its timer, 4498's; then given to its particles
 * and its sphere) comes from two words of the level's data: the mod finds them by the colour the
 * barrier shows and gives them purple ones. */
static uint32_t g_barrier;
static float g_barrier_tally;
static uint32_t g_tesla_col_at, g_tesla_col_was[2];
static int g_tesla_col_level = -2;
static int barrier_class(uint32_t m) { int k = rd16(m + 0xAA); return k == 4498 || k == 2652; }
static void barrier_colours(uint32_t b) {
    uint32_t pv = rd32(b + 0x68), col, base, a;
    int level = g_api->loaded_level();
    if (!in_ram(pv)) return;
    if (level != g_tesla_col_level) g_tesla_col_level = level, g_tesla_col_at = 0;
    if (g_look_off & bit(45)) {
        if (g_tesla_col_at) wr32(g_tesla_col_at, g_tesla_col_was[0]), wr32(g_tesla_col_at + 4, g_tesla_col_was[1]), g_tesla_col_at = 0;
        return;
    }
    if (g_tesla_col_at) return;
    col = rd32(pv + 8); /* this tick's colour: one of the two at either end of its time */
    base = g_api->relocate_level_data(level, 0x1AE000u);
    for (a = base; in_ram(base) && a < base + 0x8000u; a += 4) {
        uint32_t w0 = rd32(a), w1 = rd32(a + 4);
        if ((w0 == col || w1 == col) && w0 != w1 && (w0 >> 24) == (w1 >> 24) && (w0 & 0xFFFFFF) && (w1 & 0xFFFFFF)) {
            g_tesla_col_at = a;
            g_tesla_col_was[0] = w0;
            g_tesla_col_was[1] = w1;
            /* purple of the same strength (PS2 colour: 0xAABBGGRR) */
            wr32(a, (w0 & 0xFF000000u) | 0x00A01050u);
            wr32(a + 4, (w1 & 0xFF000000u) | 0x00701038u);
            return;
        }
    }
}
static void barrier_tick(void) {
    uint32_t m, end = moby_end(), b = 0;
    for (m = moby_base(); in_ram(m) && m + 0x100u <= end && !b; m += 0x100u)
        if (live(m) && barrier_class(m)) b = m;
    if (b) barrier_colours(b);
    if (b && !g_barrier) g_barrier_tally = 0.0f;
    if (!b && g_barrier && fx(45)) {
        uint32_t hero = hero_moby(), e2 = moby_end(), t;
        float p[3];
        p[0] = rdf(hero + 0x10); p[1] = rdf(hero + 0x14); p[2] = rdf(hero + 0x18);
        int n = 0;
        float hit = g_barrier_tally * 0.3f;
        for (t = moby_base(); in_ram(t) && t + 0x100u <= e2 && n < 20; t += 0x100u)
            if (enemy(t) && dist2(t, p) <= 625.0f) { /* tagged: a tendril to it, and the hit now */
                n++;
                if (g_arc_n < ARCQ) g_arc_queue[g_arc_n++] = t;
                stun(t);
                if (hit > 0.0f) post_later(45, t, hit);
            }
        g_barrier_tally = 0.0f;
    }
    g_barrier = b;
}

/* Blitz Cannon (class 2801, UpdateSpreadWeapon L00_003D1D28; the Blitz Gun, 1489, is never touched):
 * it counts down a cooldown (pvars f32 +0, 1/rate as a shot goes) and holds state 6 for 28 ticks
 * after a shot (pvars s16 +4). With n kills' boosts both count
 * down 1 + 0.2n times as fast: what the game took off each tick, the mod takes 0.2n of it more. */
static uint32_t g_blitz;
static float g_blitz_cool, g_blitz_part;
static void blitz_tick(int boosts) {
    uint32_t m, end = moby_end(), pv;
    float k = 0.2f * (float)boosts, now;
    if (!(g_blitz && live(g_blitz) && rd16(g_blitz + 0xAA) == 2801)) {
        g_blitz = 0;
        for (m = moby_base(); in_ram(m) && m + 0x100u <= end && !g_blitz; m += 0x100u)
            if (live(m) && rd16(m + 0xAA) == 2801) g_blitz = m;
        g_blitz_cool = 0.0f;
        if (!g_blitz) return;
    }
    pv = rd32(g_blitz + 0x68);
    if (!in_ram(pv)) return;
    now = rdf(pv);
    if (boosts && now > 0.0f && now < g_blitz_cool) {
        now -= (g_blitz_cool - now) * k;
        wrf(pv, now > 0.0f ? now : 0.0f);
    }
    g_blitz_cool = now > 0.0f ? now : 0.0f;
    if (boosts && rd8(g_blitz + 0x20) == 6) {
        int16_t wait = (int16_t)rd16(pv + 4);
        for (g_blitz_part += k; g_blitz_part >= 1.0f && wait > 1; g_blitz_part -= 1.0f) wait--;
        if (g_blitz_part >= 1.0f) g_blitz_part = 0.0f;
        *(volatile uint16_t*)(g_api->memory + pv + 4) = (uint16_t)wait;
    }
}

static float sqrtf_(float x) { /* Newton's, no libm */
    float r = x > 1.0f ? x : 1.0f;
    int k;
    if (x <= 0.0f) return 0.0f;
    for (k = 0; k < 24; k++) r = 0.5f * (r + x / r);
    return r;
}

/* Meteor Gun (class 3161, meteor_gun_update L00_003EA540): each shot is a moby, class 2862
 * (projectile_spawn_small L00_003DBF50; shot +0xB8 = the gun), run by UpdateCollidingTrailProjectile
 * (L00_003DB118): pos += pvars +0 a tick, then gravity added to pvars +0. Platinum, for each new shot
 * (its life, pvars +0x60, counts down from 680):
 * - without a lock-on (hero +0xBF8) its way is set: in first person (hero +0x1500, as the Vaporizer
 *   checks) at the reticle, by the game's own math_compute_aim_direction (func_L00_0037FA90: the
 *   camera's line out to 128 units, kept within 20 deg of his aim, as the Vaporizer's first-person
 *   shots); else level along Ratchet's facing (the gun sways as it fires) - in place of the gun's
 *   random +-0.15 x / y;
 * - without a lock-on, x METEOR_SPEED, once (as the Tetrabomb's mines); lock-on shots untouched;
 * - without a lock-on, each tick only METEOR_DROP of the game's gravity (a level shot falls its
 *   height over 1 / sqrt(METEOR_DROP) the distance: 0.4 -> 1.58x). Lock-on shots keep the game's. */
#define METEOR_SPEED 4.0f
#define METEOR_DROP 0.4f
#define METEORS 64
static uint32_t g_meteor[METEORS];
static float g_meteor_v[METEORS][3];
static uint8_t g_meteor_free[METEORS]; /* 1: not locked on, its gravity cut */
static const uint32_t AIM_NTSC[31] = {0x37FA90, 0x375D50, 0x387240, 0x381000, 0x3A57B0, 0x394C80, 0x3C3170, 0x375B68, 0x3903C8, 0x37CFB8, 0x396960, 0x3942F8, 0x385308, 0x3893F0, 0x38A240, 0x39B5E8, 0x377758, 0x3830B8, 0x39DEC0, 0x37DBE8, 0x397BC0, 0, 0x383210, 0x387928, 0x376D18, 0x38EB28, 0x37F238, 0, 0, 0, 0x3801C0};
static const uint32_t AIM_NTSC2[31] = {0x380EF8, 0x377168, 0x388728, 0x382568, 0x3A6BC8, 0x3960F0, 0x3C46E0, 0x376E70, 0x391840, 0x37E350, 0x397DD0, 0x395708, 0x386608, 0x38A8D0, 0x38B730, 0x39CA60, 0x378BC0, 0x3845A0, 0x39F308, 0x37EE30, 0x399020, 0, 0x384678, 0x388D90, 0x378178, 0x38FF98, 0x380720, 0, 0, 0, 0x381468};
static const uint32_t AIM_PAL[31] = {0x3828C8, 0x378988, 0x38A178, 0x383EB0, 0x3A85F8, 0x397A78, 0x3C6030, 0x3787C8, 0x393268, 0x37FD80, 0x399758, 0x3970D8, 0x388000, 0x38C1F8, 0x38D080, 0x39E4B0, 0x37A478, 0x385F40, 0x3A0C78, 0x380778, 0x39AB28, 0, 0x385FC0, 0x38A6D8, 0x379A50, 0x3918E8, 0x382110, 0, 0, 0, 0x382F18};
/* The game's first-person aim from P (a unit vector in OUT); 0 if not to be had. */
static int reticle_way(const float* p, float* out) {
    const uint32_t* t = D == &DISCS[2] ? AIM_PAL : D == &DISCS[1] ? AIM_NTSC2 : AIM_NTSC;
    int level = g_api->loaded_level(), k;
    typedef void (*aim_fn)(uint32_t, uint32_t, float, float, float);
    aim_fn f;
    openrac_gaddr saved = 0, at;
    float l;
    if (level < 0 || level > 30 || !t[level] || !(f = (aim_fn)g_api->function_at(t[level]))) return 0;
    at = g_api->stack_push(32, &saved);
    for (k = 0; k < 4; k++) wrf(at + 4u * (uint32_t)k, 0.0f), wrf(at + 16u + 4u * (uint32_t)k, k < 3 ? p[k] : 1.0f);
    f(at, at + 16u, 1.0f, 128.0f, 0.34906590f);
    for (k = 0; k < 3; k++) out[k] = rdf(at + 4u * (uint32_t)k);
    g_api->stack_pop(saved);
    l = sqrtf_(out[0] * out[0] + out[1] * out[1] + out[2] * out[2]);
    if (l < 0.5f || l > 2.0f) return 0;
    for (k = 0; k < 3; k++) out[k] /= l;
    return 1;
}
static int nearest_way(uint32_t mob, const float* v, int level, float* out) {
    /* the +-row of MOB's matrix (+0xC0) nearest V; LEVEL: rows 0 / 1 flattened, else all three rows */
    float best = 0.0f;
    int r, sg, k;
    for (r = 0; r < 3; r++)
        for (sg = -1; sg <= 1; sg += 2) {
            float c[3], l, d;
            for (k = 0; k < 3; k++) c[k] = rdf(mob + 0xC0 + 0x10u * (uint32_t)r + 4u * (uint32_t)k) * (float)sg;
            if (level) { if (r == 2) continue; c[2] = 0.0f; }
            l = sqrtf_(c[0] * c[0] + c[1] * c[1] + c[2] * c[2]);
            if (l < 0.01f) continue;
            d = (c[0] * v[0] + c[1] * v[1] + c[2] * v[2]) / l;
            if (d > best) for (best = d, k = 0; k < 3; k++) out[k] = c[k] / l;
        }
    return best > 0.0f;
}
/* NG++'s Ice Gun: with its "Lava Gun's tiers" setting at Ice Gun, the Meteor Gun's NG++ tiers are
 * "Alpha Ice Gun" to "Omega Ice Gun" (the same model). Another mod's setting can't be read, but the
 * Ice Gun only exists at those tiers and its name says so: the name the text chain gives item 29's
 * label (NG++'s, or the game's own without NG++: never "Ice Gun"), looked at as a save loads
 * (g_ice_dirty) and whenever item 29's row (its version or tier) changes. A Platinum Ice Gun keeps
 * Platinum's look, name and vendor entries, without the Meteor Gun's effect. */
static void ice_check(void) {
    static uint32_t last_row;
    uint32_t row = row_of(29), a;
    int k;
    if (!g_text_original || (row == last_row && !g_ice_dirty)) return;
    last_row = row, g_ice_dirty = 0, g_ice = 0;
    if (!in_ram(row)) return;
    a = (uint32_t)g_text_original((int32_t)rd32(row + ROW_LABEL));
    if (!in_ram(a)) return;
    for (k = 0; k < 64 && rd8(a + (uint32_t)k); k++)
        if (rd8(a + (uint32_t)k) == 'I' && rd8(a + (uint32_t)k + 1) == 'c' && rd8(a + (uint32_t)k + 2) == 'e' &&
            rd8(a + (uint32_t)k + 3) == ' ' && rd8(a + (uint32_t)k + 4) == 'G') {
            g_ice = 1;
            return;
        }
}

static void meteor_tick(void) {
    uint32_t m, end = moby_end(), pv, gun, hero_m = rd32(D->hero + 0x2290u);
    int i, k, f;
    for (i = 0; i < METEORS; i++) /* gone, or another shot in its place */
        if (g_meteor[i] && (!live(g_meteor[i]) || rd16(g_meteor[i] + 0xAA) != 2862 || rd8(g_meteor[i] + 0x20) > 1)) g_meteor[i] = 0;
    for (m = moby_base(); in_ram(m) && m + 0x100u <= end; m += 0x100u) {
        if (!live(m) || rd16(m + 0xAA) != 2862 || !in_ram(pv = rd32(m + 0x68))) continue;
        for (i = 0; i < METEORS && g_meteor[i] != m; i++) {}
        if (i < METEORS) { /* known: cut the gravity this tick added */
            if (g_meteor_free[i] && rd8(m + 0x20) == 1)
                for (k = 0; k < 3; k++) {
                    float now = rdf(pv + 4u * (uint32_t)k);
                    g_meteor_v[i][k] += (now - g_meteor_v[i][k]) * METEOR_DROP;
                    wrf(pv + 4u * (uint32_t)k, g_meteor_v[i][k]);
                }
            continue;
        }
        gun = rd32(m + 0xB8);
        if (!in_ram(gun) || rd16(gun + 0xAA) != 3161) continue;
        { /* not a new one: its life (counted down from 680, PAL's own figure there) has run a few ticks */
            static int32_t life_max;
            int32_t life = (int32_t)rd32(pv + 0x60);
            if (life > life_max && life < 100000) life_max = life;
            if (life < life_max - 4) continue;
        }
        for (f = 0; f < METEORS && g_meteor[f]; f++) {}
        if (f == METEORS) continue; /* no room: left as the game made it */
        g_meteor[f] = m;
        g_meteor_free[f] = !rd32(D->hero + 0xBF8u);
        if ((int32_t)rd32(pv + 0x60) > 8 * SECOND) wr32(pv + 0x60, (uint32_t)(8 * SECOND)); /* at most 8 s */
        {
            float v[3], sp, w[3];
            for (k = 0; k < 3; k++) v[k] = rdf(pv + 4u * (uint32_t)k);
            sp = sqrtf_(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
            if (g_meteor_free[f] && sp > 0.0f && in_ram(hero_m)) {
                int first = rd32(D->hero + 0x1500u) != 0;
                float p[3];
                p[0] = rdf(m + 0x10); p[1] = rdf(m + 0x14); p[2] = rdf(m + 0x18);
                if (first ? reticle_way(p, w) : nearest_way(hero_m, v, 1, w)) {
                    for (k = 0; k < 3; k++) v[k] = w[k] * sp;
                }
            }
            if (g_meteor_free[f]) /* lock-on shots stay the game's (at x4 they all landed at once: the heavy stagger ate the rest) */
                for (k = 0; k < 3; k++) v[k] *= METEOR_SPEED, wrf(pv + 4u * (uint32_t)k, v[k]);
            for (k = 0; k < 3; k++) g_meteor_v[f][k] = v[k];
        }
    }
}

/* Vaporizer: its bolt (class 3319, vaporizer_bolt_update L00_003F4EC8) flies for pvars +0x10 ticks
 * (an int; 128 units' worth). Platinum: that life x3 as it's first seen (so 3x as far at its own
 * speed). Each tick in flight it adds 4 trail joints (vaporizer_add_chain_joint: index pvars s16
 * +0x20, 0x30 a joint, no bound) into a buffer sized for its own life - 0.5.12's longer life overran
 * it (crash) - so the index is held at 4 x its own life: past that the last 4 joints are rewritten
 * (the trail's end follows the bolt). */
#define BOLTS 12
static uint32_t g_bolt[BOLTS];
static int g_bolt_cap[BOLTS];
static void bolts_tick(void) {
    uint32_t m, end = moby_end(), pv;
    int i, j;
    for (i = 0; i < BOLTS; i++)
        if (g_bolt[i] && !(live(g_bolt[i]) && rd16(g_bolt[i] + 0xAA) == 3319)) g_bolt[i] = 0;
    for (m = moby_base(); in_ram(m) && m + 0x100u <= end; m += 0x100u) {
        if (!live(m) || rd16(m + 0xAA) != 3319 || !in_ram(pv = rd32(m + 0x68))) continue;
        for (i = 0, j = -1; i < BOLTS && g_bolt[i] != m; i++) if (!g_bolt[i] && j < 0) j = i;
        if (i == BOLTS) { /* new: its life x3 */
            int32_t life = (int32_t)rd32(pv + 0x10);
            if (j < 0 || life <= 0 || life > 600) continue;
            g_bolt[j] = m, g_bolt_cap[j] = 4 * life;
            wr32(pv + 0x10, (uint32_t)(life * 3));
            continue;
        }
        if ((int16_t)rd16(pv + 0x20) > g_bolt_cap[i]) /* the trail's joints stay inside its buffer */
            *(volatile uint16_t*)(g_api->memory + pv + 0x20) = (uint16_t)g_bolt_cap[i];
    }
}

/* Black Sheepinator (class 3757, MorphorayUpdate L00_00405808): its targets (sheepinator_find_target,
 * L00_004051C8) and its beam's length (sheepinator_update_beam_shape) both go by
 * g_sheepinator_beam_range, a float in the level's gp data - the first gp-relative float
 * sheepinator_find_target loads. While the Platinum one's effect is on, that range is x1.5 (the
 * level's own value kept, and put back otherwise). */
static const uint32_t SHEEP_NTSC[31] = {0x4051C8, 0x406A50, 0x430420, 0x4110F8, 0x442648, 0x40BC80, 0x44C838, 0x3FFC60, 0x415388, 0x412280, 0x40C740, 0x463570, 0x40A030, 0x40FAD8, 0x416B18, 0x415FE8, 0x3FE610, 0x40E130, 0x422E20, 0x405AF8, 0x42C368, 0, 0x404408, 0x40B018, 0x3E6728, 0x404920, 0x3F8F50, 0, 0, 0, 0x3FF038};
static const uint32_t SHEEP_NTSC2[31] = {0x4066B8, 0x407FB0, 0x431C48, 0x4127A8, 0x443DD8, 0x40D210, 0x44DE30, 0x400FF0, 0x416940, 0x413760, 0x40DCD0, 0x465018, 0x40B478, 0x410F58, 0x4180C8, 0x417580, 0x3FFA28, 0x40F7A0, 0x424300, 0x406DD8, 0x42D8F0, 0, 0x4058F8, 0x40C508, 0x3E7C10, 0x405EB0, 0x3FA4D0, 0, 0, 0, 0x3FF668};
static const uint32_t SHEEP_PAL[31] = {0x409BD0, 0x40BA00, 0x435988, 0x416060, 0x447BC0, 0x410558, 0x451548, 0x404688, 0x41A2E0, 0x417500, 0x411028, 0x469408, 0x40EBA0, 0x4143F0, 0x41BB40, 0x41AAF0, 0x402ED8, 0x4133E8, 0x427838, 0x40A6A8, 0x431510, 0, 0x408E90, 0x40FAC0, 0x3EADF0, 0x409148, 0x3FDA78, 0, 0, 0, 0x403B38};
static uint32_t g_sheep_at;
static float g_sheep_base;
static int g_sheep_level = -2;
static void sheep_tick(int on) {
    const uint32_t* t = D == &DISCS[2] ? SHEEP_PAL : D == &DISCS[1] ? SHEEP_NTSC2 : SHEEP_NTSC;
    uint32_t gp = D == &DISCS[2] ? 0x1AF070u : 0x1AEFF0u;
    int level = g_api->loaded_level(), k;
    if (level != g_sheep_level) {
        g_sheep_level = level, g_sheep_at = 0, g_sheep_base = 0.0f;
        if (level >= 0 && level <= 30 && t[level])
            for (k = 0; k < 64 && !g_sheep_at; k++) {
                uint32_t w = rd32(t[level] + 4u * (uint32_t)k);
                if (w >> 26 == 0x31 && ((w >> 21) & 31) == 28) /* lwc1 $f, off($gp) */
                    g_sheep_at = g_api->relocate_level_data(level, gp + (uint32_t)(int32_t)(int16_t)(w & 0xFFFFu));
            }
        if (g_sheep_at) {
            float r = rdf(g_sheep_at);
            if (r >= 2.0f && r <= 200.0f) g_sheep_base = r;
            else g_sheep_at = 0;
        }
    }
    if (!g_sheep_at || g_sheep_base <= 0.0f) return;
    {
        float want = on ? g_sheep_base * 1.5f : g_sheep_base;
        if (rdf(g_sheep_at) != want) wrf(g_sheep_at, want);
    }
}

static void fx_tick(void) {
    int i, boosts = 0;
    g_now++;
    if (fx(28)) plasma_tick();
    if (g_effective & bit(45)) barrier_tick();
    arcs_tick();
    {
        static int32_t held = -1;
        int32_t now_held = (int32_t)rd32(D->hero + 0x1248u);
        for (i = 0; i < BOOSTS; i++)
            if (g_boost[i] - g_now > 0) {
                if (now_held != held) g_boost[i] = g_now + BOOST_TIME;
                boosts++;
            }
        held = now_held;
    }
    if (fx(41)) turrets_tick();
    if ((g_effective & bit(32)) || g_timer_shown >= 0) tankbot_tick();
    rings_tick();
    if (fx(41)) missiles_tick();                 /* Megaturret: its turrets' missiles 3x as fast */
    if (g_ms_press && g_ms_press-- > 0) multistar_throw(); /* Multi-Star: the Miniturret Glove's throw */
    if (fx(26)) blitz_tick(boosts);
    if (fx(31)) drones_tick();
    if (fx(30)) pushes_tick();
    if (fx(42)) blasts_tick(), nukes_tick();
    sheep_tick(fx(16));
    ice_check();
    if (fx(29)) meteor_tick();
    if (fx(23)) bolts_tick();
    if (fx(25)) mines_tick();                    /* Tetrabomb mines */
    if (fx(37)) bombs_tick();                    /* Heavy Bouncer's child bombs */
    for (i = 0; i < FIELDS; i++) {
        if (g_field[i][3] <= 0.0f) continue;
        g_field[i][3] -= 1.0f;
        if (((int)g_field[i][3]) % SECOND == 0) burst(42, g_field[i], 40.0f, field_damage(), 0); /* at 1, 2, 3, 4 s */
    }
}

/* Moby_PostHit: the hit as the game posts it, then the weapon's effect. */
static void post_hit(uint32_t victim, uint32_t request) {
    int item;
    uint32_t src, k;
    float damage, scale = 1.0f;
    if (request && g_barrier && victim == rd32(D->hero + 0x2290u) && fx(45)) {
        float d = rdf(request + HIT_DAMAGE);
        if (d > 0.0f && d < 100000.0f) g_barrier_tally += d;
    }
    if (request && my_arc(rd32(request + HIT_SOURCE))) return; /* the mod's tendrils: a look only */
    /* the request can be in the scratchpad (0x70000000): any address but 0 reads (0.1.3's lesson) */
    if (g_posting || !request || victim == hero_moby() || !g_effective) {
        g_post_original(victim, request);
        return;
    }
    item = hit_item(request);
    if (item < 0 || item >= 64 || !(g_effective & bit(item))) {
        g_post_original(victim, request);
        return;
    }
    for (k = 0; k < REQ_BYTES; k++) g_req[item][k] = rd8(request + k);
    g_have_req |= bit(item);
    if (item == 45 && g_barrier && fx(45)) { /* the barrier's own arcs: what they deal counts too */
        float d = rdf(request + HIT_DAMAGE);
        if (d > 0.0f && d < 100000.0f) g_barrier_tally += d;
    }
    src = rd32(request + HIT_SOURCE);
    damage = rdf(request + HIT_DAMAGE);
    last_hit(victim, item, src);
    if (item == 23 && fx(23)) scale = 1.5f; /* before NG++'s tier */
    if (scale != 1.0f) wrf(request + HIT_DAMAGE, damage * scale);
    g_post_original(victim, request);
    if (scale != 1.0f) wrf(request + HIT_DAMAGE, damage);
    if (!enemy(victim)) return;
    switch (item) {
    case 26:                                                 /* Blitz Cannon: every shot stuns */
        if (!fx(26)) break;
        stun(victim);
        /* with a boss's health bar up, a hit of half its full damage or more (it does more up close)
         * gives a boost as a kill does (no ammo), one a tick (a shot's pellets are one) */
        if (g_blitz_boss_tick != g_now && boss_near()) {
            uint32_t rec = g_record ? g_record(g_mod, 26) : 0;
            float full = in_ram(rec) ? rdf(rec + 0x70) : 0.0f;
            if (full > 0.0f && damage >= 0.5f * full) g_blitz_boss_tick = g_now, blitz_boost();
        }
        break;
    }
}

/* Megaturret Glove: a turret that kills is as new again: its life (pvars +0x40, counted down by
 * megaturret_update, func_00306A40) back to what it started with. The turret is the hit's source
 * when it is one (4966 / 4967), else the turret nearest the kill. */
#define TURRETS 8
static uint32_t g_turret[TURRETS][3]; /* moby, its life and its rounds when first seen */
static int turret_class(uint32_t m) { return rd16(m + 0xAA) == 4967; } /* the Megaturret */
static void turrets_tick(void) {
    uint32_t m, end = moby_end();
    int i, j;
    for (i = 0; i < TURRETS; i++)
        if (g_turret[i][0] && !(live(g_turret[i][0]) && turret_class(g_turret[i][0]))) g_turret[i][0] = 0;
    for (m = moby_base(); in_ram(m) && m + 0x100u <= end; m += 0x100u) {
        uint32_t v;
        if (!live(m) || !turret_class(m) || !in_ram(v = rd32(m + 0x68))) continue;
        for (i = 0, j = -1; i < TURRETS && g_turret[i][0] != m; i++)
            if (!g_turret[i][0] && j < 0) j = i;
        if (i == TURRETS && j >= 0) g_turret[j][0] = m, g_turret[j][1] = g_turret[j][2] = 0, i = j;
        if (i < TURRETS && rd32(v + 0x40) > g_turret[i][1] && (int32_t)rd32(v + 0x40) < 100000) g_turret[i][1] = rd32(v + 0x40);
        if (i < TURRETS && rd32(v + 0x60) > g_turret[i][2] && (int32_t)rd32(v + 0x60) < 1000) g_turret[i][2] = rd32(v + 0x60);
        /* twice the fire rate: megaturret_fire_shot waits 2/3 s (pvars +0x5C) after each shot */
        if (rdf(v + 0x5C) > 0.34f) wrf(v + 0x5C, rdf(v + 0x5C) - 0.33333334f);
    }
}
static int turret_missile(uint32_t src) {
    int i;
    for (i = 0; i < TURRETS; i++)
        if (g_turret[i][0] && rd16(src + 0xAA) == 2690 && rd32(src + 0xB8) == rd32(rd32(g_turret[i][0] + 0x68) + 0x68)) return 1;
    return 0;
}
static void turret_refresh(uint32_t src, const float* p) {
    int i, best = -1;
    float d, bd = 40.0f * 40.0f;
    for (i = 0; i < TURRETS; i++) {
        if (!g_turret[i][0] || !g_turret[i][1]) continue;
        /* its missile (shot_moby_create in megaturret_fire_shot) keeps the turret's pvars +0x68 at +0xB8 */
        if (g_turret[i][0] == src || (in_ram(src) && rd16(src + 0xAA) == 2690 && rd32(src + 0xB8) == rd32(rd32(g_turret[i][0] + 0x68) + 0x68))) { best = i; break; }
        if ((d = dist2(g_turret[i][0], p)) < bd) bd = d, best = i;
    }
    if (best >= 0) {
        uint32_t v = rd32(g_turret[best][0] + 0x68);
        wr32(v + 0x40, g_turret[best][1]); /* its life (megaturret_update's timer40) */
        if (g_turret[best][2]) wr32(v + 0x60, g_turret[best][2]); /* its rounds (megaturret_fire_shot) */
    }
}

/* Tankbot Glove: the bot (2904 the Spiderbot's, 3705 the Tankbot's; spider_bot_update,
 * UpdateTimedGroundActor) runs for twice its time. Its touch on an enemy (SweepMobyArcProbe: a moby
 * of kind 5 in its sweep sets state 9, its fuse pvars +0x60 = 10): the mod puts that back to 3 after
 * the tick, before the fuse runs. */
static int g_bot_ticks;

/* Its timer on screen (spider_bot_draw_timer, L00_004003F0): the game sprintf's its time into the
 * level's "%d:%02d:%02d" (one for each bot's timer, the level's two past 0x1AE000) and draws that
 * in its own font. While a Platinum bot is out the mod writes the time left of its doubled time
 * there instead, in the game's m:ss:cc, from 1:00:00, so the game draws it as it is; given back when the bot is gone. */
static const char TIMER_FMT[] = "%d:%02d:%02d";
static uint32_t g_timer_fmt[2];
static int g_timer_level = -2;
static void timer_text(int seconds) { /* the ticks left, or -1 the game's own text */
    int k, level = g_api->loaded_level(), n;
    uint32_t base, a;
    char t[13];
    if (level != g_timer_level) {
        g_timer_level = level;
        g_timer_fmt[0] = g_timer_fmt[1] = 0;
        g_timer_shown = -1;
        base = g_api->relocate_level_data(level, 0x1AE000u);
        for (a = base, n = 0; in_ram(base) && a < base + 0x6000u && n < 2; a += 4) {
            for (k = 0; k < 13 && rd8(a + (uint32_t)k) == (uint8_t)TIMER_FMT[k]; k++) {}
            if (k == 13) g_timer_fmt[n++] = a;
        }
    }
    if (seconds == g_timer_shown) return;
    g_timer_shown = seconds;
    if (seconds < 0) for (k = 0; k < 13; k++) t[k] = TIMER_FMT[k]; /* the game's own */
    else { /* the game's own look, m:ss:cc, of the ticks left */
        int fps = D == &DISCS[2] ? 50 : 60, s = seconds / fps, cs = seconds % fps * 100 / fps;
        n = 0;
        put_int(t, &n, s / 60);
        t[n++] = ':';
        t[n++] = (char)('0' + s % 60 / 10);
        t[n++] = (char)('0' + s % 10);
        t[n++] = ':';
        t[n++] = (char)('0' + cs / 10);
        t[n++] = (char)('0' + cs % 10);
        while (n < 13) t[n++] = 0;
    }
    for (n = 0; n < 2; n++)
        if (g_timer_fmt[n])
            for (k = 0; k < 13; k++) *(volatile uint8_t*)(g_api->memory + g_timer_fmt[n] + (uint32_t)k) = (uint8_t)t[k];
}
/* The bot's own timer (g_global_object_timer / g_spider_bot_timer, a level's gp data): found when
 * a bot is out as the int in the level's data that counts down by one each tick it's driven, from
 * 1800 (PAL 1500); then held back every other tick, so it runs out at twice its time. */
#define TCAND 48
static uint32_t g_tc[TCAND], g_tv[TCAND], g_timer_at;
static int g_tc_n = -1, g_tc_ticks;
static void timer_find(int full) {
    int i, n = 0;
    if (g_timer_at) return;
    if (g_tc_n < 0) { /* first tick driven: every int near the full time */
        uint32_t base = g_api->relocate_level_data(g_api->loaded_level(), 0x1AE000u), a;
        g_tc_n = 0;
        g_tc_ticks = 0;
        for (a = base; in_ram(base) && a < base + 0x8000u && g_tc_n < TCAND; a += 4) {
            int32_t v = (int32_t)rd32(a);
            if (v <= full && v > full - 30) g_tc[g_tc_n] = a, g_tv[g_tc_n++] = (uint32_t)v;
        }
        return;
    }
    for (i = 0; i < g_tc_n; i++) { /* those that went down by one */
        uint32_t v = rd32(g_tc[i]);
        if (v + 1u == g_tv[i]) g_tc[n] = g_tc[i], g_tv[n++] = v;
    }
    g_tc_n = n;
    if (++g_tc_ticks >= 4 && n == 1) {
        g_timer_at = g_tc[0];
    }
}

static void tankbot_tick(void) {
    uint32_t m, end = moby_end(), bot = 0;
    uint8_t st;
    int full = D == &DISCS[2] ? 1500 : 1800, limit = full * 2;
    for (m = moby_base(); in_ram(m) && m + 0x100u <= end && !bot; m += 0x100u)
        if (live(m) && (rd16(m + 0xAA) == 2904 || rd16(m + 0xAA) == 3705)) bot = m;
    if (bot != g_bot) g_bot = bot, g_bot_ticks = 0, g_bot_state = 0, g_tc_n = -1, g_timer_at = 0;
    if (!bot || !fx(32)) {
        if (g_timer_shown >= 0) timer_text(-1);
        return;
    }
    st = rd8(bot + 0x20);
    if (st == 3) {
        g_bot_ticks++;
        timer_find(full);
        /* twice its time: the game's timer goes back up by one every other tick */
        if (g_timer_at && (g_bot_ticks & 1) && g_bot_ticks < limit && (int32_t)rd32(g_timer_at) > 0)
            wr32(g_timer_at, rd32(g_timer_at) + 1u);
    }
    {
        int left = limit - g_bot_ticks;
        timer_text(left > 0 ? left : 0);
    }
    /* the touch: the bot's sweep (SweepMobyArcProbe) met an enemy and set state 9 with +0x60 = 10 in
     * pvars (its fuse). Not by Circle, not at the end of its time (timer 0), and an enemy within 6
     * units: put back to driving before the next tick blows it up. Falls and hazards are the game's. */
    if (g_bot_state == 3 && st == 9 && g_bot_ticks < limit && g_now - g_circle_at > 2 &&
        !(g_timer_at && (int32_t)rd32(g_timer_at) <= 0)) {
        uint32_t pv = rd32(bot + 0x68), t;
        float p[3];
        int near = 0;
        p[0] = rdf(bot + 0x10); p[1] = rdf(bot + 0x14); p[2] = rdf(bot + 0x18);
        for (t = moby_base(); in_ram(t) && t + 0x100u <= end && !near; t += 0x100u)
            if (t != bot && enemy(t) && dist2(t, p) <= 36.0f) near = 1;
        if (near && in_ram(pv) && rd32(pv + 0x60) == 10) {
            wr8(bot + 0x20, 3);
            st = 3;
        }
    }
    g_bot_state = st;
}

/* Megarocket Cannon: its rockets' blast (homing_shot_spawn_explosion L00_003AC8E8) reaches 3 or 4
 * units (constants in its code) at the record's +0x74 damage. Platinum: two ticks after each one,
 * every enemy within 10 units the blast didn't reach takes that same damage (NG++'s tier on top). */
#define RINGS 8
static float g_ring[RINGS][4]; /* x y z, the tick it goes off */
static void rings_tick(void) {
    int i;
    for (i = 0; i < RINGS; i++) {
        uint32_t m, end = moby_end(), rec = g_record ? g_record(g_mod, 27) : 0;
        float d = in_ram(rec) ? rdf(rec + 0x74) : 0.0f;
        if (g_ring[i][3] == 0.0f || (int)g_ring[i][3] > g_now) continue;
        g_ring[i][3] = 0.0f;
        if (!(d > 0.0f && d < 100000.0f)) continue;
        for (m = moby_base(); in_ram(m) && m + 0x100u <= end; m += 0x100u)
            if (enemy(m) && dist2(m, g_ring[i]) <= 100.0f && !hit_lately(m, 27, 6)) post_later(27, m, d);
    }
}

/* Heavy Bouncer: its child bombs (class 3790, UpdateBouncingBlastProjectile, L00_004096B0): pvars +0
 * the velocity, +0x20 s16 the time left (it blows up at 0), +0x22 s16 a wait before its contact check,
 * +0x24 charged. The contact check (2 units, 8 charged) takes any moby with health (crates, props,
 * other objects) as well as enemies, and blows the bomb on it; the hit and its damage are the game's.
 * Platinum (user's spec):
 * - the contact check is held off (its wait kept above 0) until an enemy is within a unit of the
 *   bomb (its origin + 1 up within 2 units: about a unit from a man-sized body), then let run that
 *   tick: the game hits it as its own; so nothing but an enemy sets a bomb off (hazard surfaces,
 *   which the game blows bombs on before any check, still do);
 * - one that runs out stops a moment (its time held, in place), rises 4 units, then flies straight
 *   and fast at the nearest enemy within 45 units (re-picked if it dies; waits in the air while
 *   there's none); 5 s after its own time ran out it blows up wherever it is. */
#define BOMBS 16
#define BOMB_PAUSE 12
#define BOMB_SPEED 0.8f
#define BOMB_REACH 45.0f
static uint32_t g_bomb[BOMBS], g_bomb_target[BOMBS];
static int g_bomb_phase[BOMBS], g_bomb_t[BOMBS], g_bomb_wait[BOMBS];
static float g_bomb_at[BOMBS][3];
static void bomb_set16(uint32_t a, int16_t v) { *(volatile int16_t*)(g_api->memory + a) = v; }
static void bomb_fly(uint32_t pv, const float* d0, float speed) { /* along d0 at speed (0: stop) */
    float d[3], l = 0.0f, g;
    int k, n;
    for (k = 0; k < 3; k++) d[k] = d0[k], l += d[k] * d[k];
    if (l <= 0.0f || speed <= 0.0f) {
        for (k = 0; k < 3; k++) wrf(pv + 4u * (uint32_t)k, k == 2 ? 0.0040555559f : 0.0f);
        return;
    }
    for (g = l > 1.0f ? l : 1.0f, n = 0; n < 12; n++) g = 0.5f * (g + l / g);
    /* the game adds its gravity (0.004 a tick) before it moves: put that back in */
    for (k = 0; k < 3; k++) wrf(pv + 4u * (uint32_t)k, d[k] / g * speed + (k == 2 ? 0.0040555559f : 0.0f));
}
static int bomb_enemy_close(const float* at) {
    uint32_t e, end = moby_end();
    for (e = moby_base(); in_ram(e) && e + 0x100u <= end; e += 0x100u) {
        float x, y, z;
        if (!enemy(e) || !rd8(e + 0x31)) continue;
        x = rdf(e + 0x10) - at[0], y = rdf(e + 0x14) - at[1], z = rdf(e + 0x18) + 1.0f - at[2];
        if (x * x + y * y + z * z <= 4.0f) return 1;
    }
    return 0;
}
static void bombs_tick(void) {
    uint32_t m, end = moby_end(), pv;
    int i, j, k;
    for (i = 0; i < BOMBS; i++)
        if (g_bomb[i] && (!live(g_bomb[i]) || rd16(g_bomb[i] + 0xAA) != 3790)) g_bomb[i] = 0;
    for (m = moby_base(); in_ram(m) && m + 0x100u <= end; m += 0x100u) {
        int16_t left;
        float at[3];
        if (!live(m) || rd16(m + 0xAA) != 3790 || !in_ram(pv = rd32(m + 0x68))) continue;
        for (i = 0, j = -1; i < BOMBS && g_bomb[i] != m; i++)
            if (!g_bomb[i] && j < 0) j = i;
        if (i == BOMBS) {
            if (j < 0) continue;
            i = j;
            g_bomb[i] = m;
            g_bomb_phase[i] = 0;
            g_bomb_wait[i] = (int16_t)rd16(pv + 0x22); /* its own first wait (the bombs spread out) */
        }
        for (k = 0; k < 3; k++) at[k] = rdf(m + 0x10 + 4u * (uint32_t)k);
        /* the contact check: off, but for an enemy within a unit, after its own first wait */
        if (g_bomb_wait[i] > 0) g_bomb_wait[i]--;
        bomb_set16(pv + 0x22, g_bomb_wait[i] <= 0 && bomb_enemy_close(at) ? 0 : 3);
        left = (int16_t)rd16(pv + 0x20);
        switch (g_bomb_phase[i]) {
        case 0: /* bouncing as the game does, until its time would run out */
            if (left > 2) break;
            g_bomb_phase[i] = 1;
            g_bomb_t[i] = 5 * SECOND; /* it blows up 5 s after its own time */
            g_bomb_wait[i] = BOMB_PAUSE; /* used as the pause here: the check is off till it's past */
            for (k = 0; k < 3; k++) g_bomb_at[i][k] = at[k];
            /* fall through */
        case 1: /* a moment's stop: in place, its time held */
            bomb_set16(pv + 0x20, 600);
            for (k = 0; k < 3; k++) wrf(m + 0x10 + 4u * (uint32_t)k, g_bomb_at[i][k]), wrf(pv + 4u * (uint32_t)k, 0.0f);
            --g_bomb_t[i];
            if (g_bomb_wait[i] > 0) break;
            g_bomb_phase[i] = 3;
            break;
        case 3: { /* up 4 units */
            float up[3] = {0.0f, 0.0f, 1.0f};
            bomb_set16(pv + 0x20, 600);
            if (--g_bomb_t[i] <= 0) { bomb_set16(pv + 0x20, 1); break; }
            if (at[2] < g_bomb_at[i][2] + 4.0f) { bomb_fly(pv, up, BOMB_SPEED); break; }
            g_bomb_target[i] = nearest_live(at, BOMB_REACH);
            g_bomb_phase[i] = 2;
        }
            /* fall through */
        case 2: { /* straight at the target, fast, aimed again each tick; waits in the air with none */
            uint32_t t = g_bomb_target[i];
            float d[3];
            bomb_set16(pv + 0x20, 600);
            if (--g_bomb_t[i] <= 0) { bomb_set16(pv + 0x20, 1); break; } /* 5 s up: it blows */
            if (!t || !enemy(t) || !rd8(t + 0x31)) t = g_bomb_target[i] = nearest_live(at, BOMB_REACH);
            if (!t) { bomb_fly(pv, at, 0.0f); break; }
            for (k = 0; k < 3; k++) d[k] = rdf(t + 0x10 + 4u * (uint32_t)k) - at[k];
            d[2] += 1.0f; /* its middle, not its feet */
            bomb_fly(pv, d, BOMB_SPEED);
            break;
        }
        }
    }
}

/* The nearest enemy within `r` a shot can go for: shown and active (+0x31, the Bouncer's own test)
 * and one a seeker may steer at (+0x98). */
static uint32_t nearest_live(const float* p, float r) {
    uint32_t m, end = moby_end(), best = 0;
    float bd = r * r, d;
    for (m = moby_base(); in_ram(m) && m + 0x100u <= end; m += 0x100u)
        if (enemy(m) && rd8(m + 0x31) && rd32(m + 0x98) && (d = dist2(m, p)) <= bd) bd = d, best = m;
    return best;
}

/* Megaturret Glove: its turrets' missiles (class 2690, shot_moby_create, func_0031D3E0, called by
 * megaturret_fire_shot) fly at pvars +0x60 (2.0, set by the call, the row's speed only aims them)
 * with their velocity at pvars +0; each new one of a Platinum Megaturret's gets both times 3. */
#define MISSILES 32
static uint32_t g_missile[MISSILES];
static int g_missile_next;
static void missiles_tick(void) {
    uint32_t m, end = moby_end(), pv;
    int i, k;
    for (m = moby_base(); in_ram(m) && m + 0x100u <= end; m += 0x100u) {
        if (!live(m) || rd16(m + 0xAA) != 2690 || !turret_missile(m) || !in_ram(pv = rd32(m + 0x68))) continue;
        for (i = 0; i < MISSILES && g_missile[i] != m; i++) {}
        if (i < MISSILES) continue;
        g_missile[g_missile_next++ % MISSILES] = m;
        wrf(pv + 0x68, rdf(pv + 0x68) * 3.0f); /* its top speed (UpdateTargetSeekingProjectile) */
        wrf(pv + 0x60, rdf(pv + 0x68));        /* at its top speed from the start */
        wrf(pv + 0x70, rdf(pv + 0x70) * 3.0f); /* its acceleration */
        {   /* its velocity at that speed (per tick: /60) */
            float v[3], l = 0.0f, g, s = rdf(pv + 0x68) * 0.016666668f;
            int n;
            for (k = 0; k < 3; k++) v[k] = rdf(pv + 4u * (uint32_t)k), l += v[k] * v[k];
            if (l > 0.0f) {
                for (g = l > 1.0f ? l : 1.0f, n = 0; n < 12; n++) g = 0.5f * (g + l / g);
                for (k = 0; k < 3; k++) wrf(pv + 4u * (uint32_t)k, v[k] / g * s);
            }
        }
    }
    for (i = 0; i < MISSILES; i++)
        if (g_missile[i] && (!live(g_missile[i]) || rd16(g_missile[i] + 0xAA) != 2690)) g_missile[i] = 0;
}

/* Tetrabomb Gun: its mines (class 1496, made by tetrabomb_gun_update's spread shot) move by pvars
 * +0 and ease it toward pvars +0x50 (hoverbomb_projectile_update): each new one of a Platinum
 * Tetrabomb Gun gets both times 2. */
#define MINES 16
static uint32_t g_mine[MINES];
static int g_mine_next;
static void mines_tick(void) {
    uint32_t m, end = moby_end(), pv;
    int i, k;
    for (m = moby_base(); in_ram(m) && m + 0x100u <= end; m += 0x100u) {
        if (!live(m) || rd16(m + 0xAA) != 1496 || !in_ram(pv = rd32(m + 0x68))) continue;
        for (i = 0; i < MINES && g_mine[i] != m; i++) {}
        if (i < MINES) continue;
        g_mine[g_mine_next++ % MINES] = m;
        for (k = 0; k < 3; k++) {
            wrf(pv + 4u * (uint32_t)k, rdf(pv + 4u * (uint32_t)k) * 2.0f);
            wrf(pv + 0x50 + 4u * (uint32_t)k, rdf(pv + 0x50 + 4u * (uint32_t)k) * 2.0f);
        }
    }
    for (i = 0; i < MINES; i++)
        if (g_mine[i] && (!live(g_mine[i]) || rd16(g_mine[i] + 0xAA) != 1496)) g_mine[i] = 0;
}

static void multistar_throw(void) {
    const uint32_t* t = D == &DISCS[2] ? ITEM_ANIM_PAL : D == &DISCS[1] ? ITEM_ANIM_NTSC2 : ITEM_ANIM_NTSC;
    int level = g_api->loaded_level();
    uint32_t m, end = moby_end(), ctx = 0, rec;
    typedef void (*anim_fn)(void);
    anim_fn f;
    float rate;
    if (!multistar_rooted() || (int32_t)rd32(D->ammo + 4u * 22u) <= 0) { g_ms_press = 0; return; }
    if ((int32_t)rd32(D->hero + 0x1240u) < 23) return;
    for (m = moby_base(); in_ram(m) && m + 0x100u <= end; m += 0x100u)
        if (live(m) && (rd16(m + 0xAA) == 2806 || rd16(m + 0xAA) == 2169)) { ctx = rd32(m + 0x68); break; }
    if (!in_ram(ctx) || rd8(m + 0x20) != 1 || rdf(ctx + 0xC) != 0.0f) return; /* kept: tried again next tick */
    if (level < 0 || level > 30 || !t[level] || !(f = (anim_fn)g_api->function_at(t[level]))) return;
    rec = g_record ? g_record(g_mod, 22) : 0;
    rate = in_ram(rec) ? rdf(rec + 0x54) : 0.0f;
    g_ms_press = 0;
    f();
    wr8(m + 0x20, 2);
    if (rate > 0.0f) wrf(ctx + 0xC, 1.0f / (rate * 1.5f)); /* Platinum: 50% faster than its own rate */
    wr32(ctx + 0x10, 8);
}
/* Moby_RecordDeath: kills by the Blitz Cannon (fire rate) and the Megaturret (turret refresh). */
static void record_death(uint32_t moby, int32_t flags, int32_t arg) {
    int item = -1, i, foe;
    float p[3];
    uint32_t src = 0, info = rd32(moby + 0x24u);
    /* an enemy by its class record only: a dying one's state byte is past 0x80 already */
    foe = in_ram(moby) && moby != hero_moby() && in_ram(info) && (int16_t)rd16(info + 0x46u) == 5;
    for (i = 0; i < LAST; i++)
        if (g_last[i][0] == moby) item = (int)g_last[i][1], src = g_last[i][3], g_last[i][0] = 0;
    p[0] = rdf(moby + 0x10); p[1] = rdf(moby + 0x14); p[2] = rdf(moby + 0x18);
    g_death_original(moby, flags, arg);
    if (!foe) return;
    kilonoid_clear(moby);
    if (item == 26 && fx(26)) {
        blitz_boost();
        if (chance(5)) { /* 5%: 2 ammo back, up to its max */
            uint32_t row = row_of(26);
            int32_t ammo = (int32_t)rd32(D->ammo + 4u * 26u), cap = in_ram(row) ? rd16(row + 0x8E) : 0;
            if (ammo < cap) wr32(D->ammo + 4u * 26u, (uint32_t)(ammo + 2 > cap ? cap : ammo + 2));
        }
    }
    if (item == 41 && fx(41)) turret_refresh(src, p);
}

/* HK22 smart targeting (Platinum HK22 only). The HK22's missiles (class 3329; the Seeker Gun's 1497 are left alone)
 * run UpdateHomingProjectile (L00_003AA708): pvars +0x14 the target, +0x74 a target waiting, +0x78
 * its wait in ticks (then it becomes +0x14 and the missile locks on). For each missile the Platinum
 * HK22 fires, with 3 or more enemies within 35 units in its sight (no wall between), the mod picks the nearest one no other HK22
 * missile has: a missile still launching gets it as its waiting target, 4 ticks after the one
 * before (the split-second between them); one that has locked on already is turned to it. */
#define HK_RANGE 35.0f
#define HK_STAGGER 4
static int g_hk_tick = -1, g_hk_volley;
static int hk_taken(uint32_t target) {
    uint32_t m, end = moby_end(), pv;
    for (m = moby_base(); in_ram(m) && m + 0x100u <= end; m += 0x100u)
        if (live(m) && rd16(m + 0xAA) == 3329 && in_ram(pv = rd32(m + 0x68)) &&
            (rd32(pv + 0x14) == target || rd32(pv + 0x74) == target))
            return 1;
    return 0;
}
/* The level's walls or ground on the line a-b. collision_line where OpenRAC answers it (in Going
 * Commando it may answer UNKNOWN); else the level's own collision triangles around the line
 * (collision_triangles), each tested against it (Moller-Trumbore). */
#define LINE_TRIS 2048
static openrac_collision_triangle g_line_tri[LINE_TRIS];
static int level_blocked(const float* a, const float* b) {
    float lo[3], hi[3], d[3];
    int i, k, n;
    openrac_line_hit h;
    if (g_api->collision_line) {
        h.size = sizeof h, h.hit = 0;
        if (g_api->collision_line(a, b, OPENRAC_LINE_LEVEL, -1, &h) == OPENRAC_HOOK_OK) return h.hit != 0;
    }
    if (!g_api->collision_triangles) return 0;
    for (k = 0; k < 3; k++) {
        lo[k] = (a[k] < b[k] ? a[k] : b[k]) - 0.1f, hi[k] = (a[k] < b[k] ? b[k] : a[k]) + 0.1f;
        d[k] = b[k] - a[k];
    }
    n = g_api->collision_triangles(lo, hi, g_line_tri, LINE_TRIS);
    if (n > LINE_TRIS) n = LINE_TRIS;
    for (i = 0; i < n; i++) {
        const float *p0 = g_line_tri[i].corners[0], *p1 = g_line_tri[i].corners[1], *p2 = g_line_tri[i].corners[2];
        float e1[3], e2[3], q[3], t[3], r[3], det, u, v, w;
        if (g_line_tri[i].moby != OPENRAC_COLLISION_LEVEL) continue;
        for (k = 0; k < 3; k++) e1[k] = p1[k] - p0[k], e2[k] = p2[k] - p0[k], t[k] = a[k] - p0[k];
        q[0] = d[1] * e2[2] - d[2] * e2[1], q[1] = d[2] * e2[0] - d[0] * e2[2], q[2] = d[0] * e2[1] - d[1] * e2[0];
        det = e1[0] * q[0] + e1[1] * q[1] + e1[2] * q[2];
        if (det > -1e-8f && det < 1e-8f) continue;
        u = (t[0] * q[0] + t[1] * q[1] + t[2] * q[2]) / det;
        if (u < 0.0f || u > 1.0f) continue;
        r[0] = t[1] * e1[2] - t[2] * e1[1], r[1] = t[2] * e1[0] - t[0] * e1[2], r[2] = t[0] * e1[1] - t[1] * e1[0];
        v = (d[0] * r[0] + d[1] * r[1] + d[2] * r[2]) / det;
        if (v < 0.0f || u + v > 1.0f) continue;
        w = (e2[0] * r[0] + e2[1] * r[1] + e2[2] * r[2]) / det; /* along the line, 0 at a, 1 at b */
        if (w > 0.001f && w < 0.999f) return 1;
    }
    return 0;
}
/* Nothing of the level's walls or ground between `from` and the middle of moby `m` (1 up). */
static int clear_line(const float* from, uint32_t m) {
    float b[3];
    b[0] = rdf(m + 0x10), b[1] = rdf(m + 0x14), b[2] = rdf(m + 0x18) + 1.0f;
    return !level_blocked(from, b);
}
static void hk22_target(const pw_shot* s) {
    uint32_t missile, pv, m, end = moby_end(), best = 0;
    float p[3], d, bd = HK_RANGE * HK_RANGE;
    int n = 0;
    if (s->item != 24 || !fx(24) || s->slot < 0 || s->oclass != 3329) return;
    missile = moby_base() + 0x100u * (uint32_t)s->slot;
    if (!live(missile) || !in_ram(pv = rd32(missile + 0x68))) return;
    p[0] = rdf(missile + 0x10); p[1] = rdf(missile + 0x14); p[2] = rdf(missile + 0x18);
    for (m = moby_base(); in_ram(m) && m + 0x100u <= end; m += 0x100u) {
        if (!enemy(m) || !rd32(m + 0x98) || (d = dist2(m, p)) > HK_RANGE * HK_RANGE || !clear_line(p, m)) continue;
        n++; /* 0x98: one a seeker can steer at (the game's own test) */
        if (d < bd && !hk_taken(m)) bd = d, best = m;
    }
    if (n < 3 || !best) return; /* fewer than 3: the game's own choice */
    if (g_hk_tick != g_now) g_hk_tick = g_now, g_hk_volley = 0;
    if (rd8(missile + 0x20) == 0 || !rd32(pv + 0x14)) {
        wr32(pv + 0x14, 0);
        wr32(pv + 0x74, best);
        wr32(pv + 0x78, (uint32_t)(1 + HK_STAGGER * g_hk_volley++));
    } else
        wr32(pv + 0x14, best);
}

/* Shots fired: the HK22's. */
static void on_fire(void* user, const pw_shot* s) {
    (void)user;
    hk22_target(s);
}

/* Shots ended: the Mini-Nuke's field, the Heavy Bouncer's ball that hit nothing. */
static void on_end(void* user, const pw_shot_end* e) {
    int i;
    (void)user;
    if (e->item == 42 && fx(42) && e->reason != 3) field_at(e->pos);
    if (e->item == 27 && fx(27) && e->reason != 3 && e->slot >= 0) {
        /* a Megarocket Cannon's rocket only: its owner (pvars +0xC) is the gun, class 4100 (the
         * Minirocket Tube's is 1487; both fire class 1498) */
        uint32_t pv = rd32(moby_base() + 0x100u * (uint32_t)e->slot + 0x68u), gun = in_ram(pv) ? rd32(pv + 0xCu) : 0;
        for (i = 0; i < RINGS && g_ring[i][3] != 0.0f; i++) {}
        if (i < RINGS && in_ram(gun) && rd16(gun + 0xAA) == 4100) {
            g_ring[i][0] = e->pos[0]; g_ring[i][1] = e->pos[1]; g_ring[i][2] = e->pos[2];
            g_ring[i][3] = (float)(g_now + 2);
        }
    }
}

static int weapon_setting(int i, const char* what) {
    char key[40];
    int n = 0;
    const char* c;
    for (c = WEAPON_KEYS[i]; *c;) key[n++] = *c++;
    for (c = what; *c;) key[n++] = *c++;
    key[n] = 0;
    return g_api->setting_bool(g_mod, key);
}
static void fx_settings(void) {
    int i;
    g_fx_off = g_look_off = 0;
    for (i = 0; i < 16; i++) {
        if (weapon_setting(i, "_effects_off")) g_fx_off |= bit(ITEMS[i]);
        if (weapon_setting(i, "_visuals_off")) g_look_off |= bit(ITEMS[i]);
    }
}

static void fx_start(const openrac_api* api, openrac_mod* mod) {
    on_fire_fn on_fire_ = (on_fire_fn)entry(api, OFF_ON_FIRE, 29);
    on_end_fn on_end_ = (on_end_fn)entry(api, OFF_ON_END, 29);
    g_record = (record_fn)entry(api, OFF_RECORD, 29);
    if (!on_fire_ || !on_end_ || !g_record) {
        log_("OpenRAC older than mod interface 1.29: no Platinum weapon effects", 0);
        return;
    }
    on_fire_(mod, on_fire, 0);
    on_end_(mod, on_end, 0);
    if (OPENRAC_RAC2_HOOK(api, mod, Moby_PostHit, post_hit, &g_post_original) != OPENRAC_HOOK_OK ||
        OPENRAC_RAC2_HOOK(api, mod, Moby_RecordDeath, record_death, &g_death_original) != OPENRAC_HOOK_OK)
        log_("no Moby_PostHit / Moby_RecordDeath hook point: no Platinum weapon effects", 0);
}

/* --- the tick ------------------------------------------------------------------------------- */

static void read_settings(void* user) {
    (void)user;
    S.refund = g_api->setting_bool(g_mod, "slim_refund");
    S.rar = g_api->setting_bool(g_mod, "raritanium_x3");
    S.vehicle = g_api->setting_bool(g_mod, "mining_vehicle");
    fx_settings();
}

/* --- the Platinum Weapons Vendor, standing in its room on Todano ------------------------------ *
 * The game's own vendor (class 11, copied from the level's placed one: its model comes from the
 * player's disc) spawned against the room's back wall, facing the doorway (measured from the
 * level's collision), drawn platinum with its floating logo (class 1143, which it makes itself).
 * The logo's lettering (its joint 2) is dropped out of sight and glawks' PLATINUM lettering
 * (assets/platinum_letters.glb, no game data) is placed at the logo each tick and turned at the
 * game's rate (the logo itself does not move). Without the 1.35 joint call or props the
 * logo keeps its own lettering. Triangle and the prompt are the room's (vendor()). */
typedef int (*set_joints_fn)(openrac_mod*, int, const openrac_joint_offset*, int);
#define OFF_SET_JOINTS 1704u /* 1.35 */
#define STAND_DROP 4000.0f /* model units the lettering's joint is dropped (out of sight, as tested) */
#define STAND_SPIN 0.035f /* the lettering's turn a tick at 60 a second (glawks' measure) */
#define STAND_SIZE 3.07f  /* the game draws the logo about 3.07 times its scale (measured against the vendor) */
static set_joints_fn g_set_joints;
static const float STAND_AT[4] = {131.49f, 314.15f, 172.41f, -0.39f}; /* x, y, z, facing */
static int g_stand_state, g_stand_vendor = -1, g_stand_logo = -1, g_stand_t, g_stand_prop = -1;
static int g_stand_prior[16], g_stand_prior_n;
static float g_stand_scale, g_stand_at[3], g_stand_angle;
static openrac_moby g_stand_list[1024];
static int stand_list(void) {
    int i, n;
    for (i = 0; i < 1024; i++) g_stand_list[i].size = sizeof(openrac_moby);
    n = g_api->moby_list(g_stand_list, 1024);
    return n > 1024 ? 1024 : (n < 0 ? 0 : n);
}
static void stand_spawn(void) {
    int i, n = stand_list(), ref = -1;
    openrac_moby pose;
    g_stand_prior_n = 0;
    for (i = 0; i < n; i++) {
        if (g_stand_list[i].oclass == 1143 && g_stand_prior_n < 16) g_stand_prior[g_stand_prior_n++] = g_stand_list[i].slot;
        if (g_stand_list[i].oclass == 11 && (g_stand_list[i].flags & OPENRAC_MOBY_PLACED) && ref < 0) ref = i;
    }
    if (ref < 0) return;
    pose = g_stand_list[ref];
    pose.size = sizeof pose;
    pose.position[0] = STAND_AT[0], pose.position[1] = STAND_AT[1], pose.position[2] = STAND_AT[2];
    pose.rotation[0] = pose.rotation[1] = 0.0f, pose.rotation[2] = STAND_AT[3];
    g_stand_vendor = g_api->moby_spawn(g_mod, 11, &pose);
    if (g_stand_vendor >= 0 && g_material)
        g_material(g_mod, moby_base() + 0x100u * (uint32_t)g_stand_vendor, MATERIAL_PLATINUM, NO_TINT);
}
static int stand_logo(void) { /* the logo the vendor made: new, a class 1143 just above it */
    int i, j, n = stand_list();
    for (i = 0; i < n; i++) {
        openrac_moby* m = &g_stand_list[i];
        float dx = m->position[0] - STAND_AT[0], dy = m->position[1] - STAND_AT[1];
        if (m->oclass != 1143 || (m->flags & OPENRAC_MOBY_PLACED) || dx * dx + dy * dy > 1.0f) continue;
        for (j = 0; j < g_stand_prior_n && g_stand_prior[j] != m->slot; j++) {}
        if (j < g_stand_prior_n) continue;
        g_stand_logo = m->slot;
        if (g_material) g_material(g_mod, moby_base() + 0x100u * (uint32_t)m->slot, MATERIAL_PLATINUM, NO_TINT);
        if (g_set_joints && g_api->prop_pose && m->scale > 0.0f) {
            openrac_joint_offset o;
            int prop = g_api->prop_create(g_mod, "assets/platinum_letters.glb");
            o.joint = 2;
            o.rotation[0] = o.rotation[1] = o.rotation[2] = 0.0f, o.rotation[3] = 1.0f;
            o.translation[0] = o.translation[1] = 0.0f, o.translation[2] = -STAND_DROP;
            if (prop >= 0 && g_set_joints(g_mod, m->slot, &o, 1) == OPENRAC_HOOK_OK)
                g_stand_prop = prop, g_stand_scale = m->scale * STAND_SIZE, g_stand_at[0] = m->position[0],
                g_stand_at[1] = m->position[1], g_stand_at[2] = m->position[2];
            else if (prop >= 0) g_api->prop_remove(g_mod, prop);
        }
        return 1;
    }
    return 0;
}
static void stand_tick(void) {
    static int level_seen = -2;
    int level = g_api->loaded_level();
    if (level != level_seen) { /* a new load: the vendor, its logo and the prop went with the last */
        level_seen = level;
        g_stand_state = 0, g_stand_vendor = g_stand_logo = g_stand_prop = -1, g_stand_t = 0, g_stand_angle = 0.0f;
    }
    if (level != 12 || g_stand_state == 2 || !g_api->moby_spawn || !g_api->moby_list) return;
    if (g_stand_state == 3 && (g_stand_vendor < 0 || rd16(moby_base() + 0x100u * (uint32_t)g_stand_vendor + 0xAA) != 11)) return;
    if (g_stand_state == 0) { /* once Ratchet is within 40 units of the room */
        float dx = rdf(D->hero + 0x80) - ROOM[0], dy = rdf(D->hero + 0x84) - ROOM[1];
        if ((int32_t)rd32(D->game_mode) != 0 || dx * dx + dy * dy > 1600.0f) return;
        stand_spawn();
        g_stand_state = g_stand_vendor >= 0 ? 1 : 2;
        return;
    }
    if (g_stand_state == 1) {
        if (stand_logo()) g_stand_state = 3, g_stand_t = 0;
        else if (++g_stand_t > 300) g_stand_state = 3; /* the logo comes within a few seconds */
        return;
    }
    /* the platinum kept on: a live list the game rebuilds drops a moby's material */
    if (g_material) {
        g_material(g_mod, moby_base() + 0x100u * (uint32_t)g_stand_vendor, MATERIAL_PLATINUM, NO_TINT);
        if (g_stand_logo >= 0) g_material(g_mod, moby_base() + 0x100u * (uint32_t)g_stand_logo, MATERIAL_PLATINUM, NO_TINT);
    }
    /* the lettering placed at the logo each tick, turned a step (the game turns its own on joint 2) */
    if (g_stand_prop >= 0) {
        openrac_prop_pose pp;
        float c, sn, a2, t;
        int k;
        g_stand_angle -= STAND_SPIN * 60.0f / (float)SECOND;
        if (g_stand_angle < -3.14159265f) g_stand_angle += 6.2831853f;
        a2 = g_stand_angle * g_stand_angle, sn = g_stand_angle, c = 1.0f;
        for (t = g_stand_angle, k = 1; k < 10; k++) t *= -a2 / (float)((2 * k) * (2 * k + 1)), sn += t;
        for (t = 1.0f, k = 1; k < 10; k++) t *= -a2 / (float)((2 * k - 1) * (2 * k)), c += t;
        for (k = 0; k < 16; k++) pp.matrix[k] = 0.0f;
        pp.size = sizeof pp;
        pp.flags = OPENRAC_PROP_MATRIX;
        pp.matrix[0] = c * g_stand_scale, pp.matrix[1] = sn * g_stand_scale;
        pp.matrix[4] = -sn * g_stand_scale, pp.matrix[5] = c * g_stand_scale;
        pp.matrix[10] = g_stand_scale, pp.matrix[15] = 1.0f;
        pp.matrix[12] = g_stand_at[0], pp.matrix[13] = g_stand_at[1], pp.matrix[14] = g_stand_at[2];
        g_api->prop_pose(g_mod, g_stand_prop, &pp);
    }
}

static void on_frame(void* user) {
    int level = g_api->loaded_level();
    (void)user;
    watch_clock();
    if (level != g_level) {
        g_level = level;
        g_drawn_n = 0;
        g_looked = 0;
        {
            int k;
            for (k = 0; k < CLEAR_MAX; k++) g_clear[k][1] = 0;
        }
        g_rar_last = -1;
        g_vehicle_at = 0;
    }
    if (level < 0) {
        g_table = 0;
        g_shop = 0;
        g_formats = 0;
        return;
    }
    g_table = R(D->table);
    g_slot = R(D->slot);
    g_owned = R(D->owned);
    update_effective();
    looks();
    raritanium();
    vehicle();
    boost_vehicle();
    shop();
    vendor();
    stand_tick();
    fx_tick();
}

/* Platinum's looks and names go over NG++'s only from below it in the Mods tab. */
static void check_order(void) {
    int i, count, ng = -1, self = -1;
    if (g_api->api_minor < 14 || !g_api->mod_count) return;
    count = g_api->mod_count();
    for (i = 0; i < count; i++) {
        openrac_mod_entry e;
        const char *id, *a = "ng-plus-plus", *b = "rac2-platinum-weapons";
        e.size = sizeof e;
        if (g_api->mod_entry(i, &e) != OPENRAC_HOOK_OK || !e.id) continue;
        for (id = e.id; *id && *id == *a; id++, a++) {}
        if (!*id && !*a) ng = i;
        for (id = e.id; *id && *id == *b; id++, b++) {}
        if (!*id && !*b) self = i;
    }
    if (ng >= 0 && self >= 0 && ng > self)
        g_api->log(g_mod, OPENRAC_LOG_WARN,
                   "NG++ is below Platinum Weapons in the Mods tab: move Platinum Weapons below it, "
                   "or NG++'s colours and names win");
}

OPENRAC_MOD_EXPORT int openrac_mod_load(const openrac_api* api, openrac_mod* mod) {
    int i;
    g_api = api;
    g_mod = mod;
    if (api->api_major != 1 || api->api_minor < 16) {
        api->fail(mod, "needs OpenRAC's mod interface 1.16 or newer");
        return 1;
    }
    if (!api->game || api->game[0] != 'r' || api->game[3] != '2' || !api->version) {
        api->fail(mod, "only for Going Commando");
        return 1;
    }
    for (i = 0; i < 3 && !D; i++) {
        const char *v = api->version, *w = DISCS[i].version;
        while (*v && *v == *w) v++, w++;
        if (!*v && !*w) D = &DISCS[i];
    }
    if (!D) {
        api->fail(mod, "unknown Going Commando disc (needs ntsc, ntsc2 or pal)");
        return 1;
    }
    g_guest_text = (guest_text_fn)entry(api, OFF_GUEST_TEXT, 22);
    g_material = (moby_material_fn)entry(api, OFF_MOBY_MATERIAL, 23);
    g_material_class = (material_class_fn)entry(api, OFF_MOBY_MATERIAL_CLASS, 34);
    g_weapon_look = (weapon_look_fn)entry(api, OFF_WEAPON_LOOK, 29);
    g_set_joints = (set_joints_fn)entry(api, OFF_SET_JOINTS, 35);
    if (OPENRAC_RAC2_HOOK(api, mod, Text_ById, text_by_id, &g_text_original) != OPENRAC_HOOK_OK)
        api->log(mod, OPENRAC_LOG_WARN, "no Text_ById hook point: no Platinum names");
    if (OPENRAC_RAC2_HOOK(api, mod, Vendor_BuildList, build_list, &g_build_original) != OPENRAC_HOOK_OK ||
        OPENRAC_RAC2_HOOK(api, mod, Vendor_Price, vendor_price, &g_price_original) != OPENRAC_HOOK_OK ||
        OPENRAC_RAC2_HOOK(api, mod, Item_Upgrade, item_upgrade, &g_upgrade_original) != OPENRAC_HOOK_OK) {
        api->fail(mod, "no vendor hook points");
        return 1;
    }
    api->on_pad(mod, pad, 0);
    OPENRAC_RAC2_HOOK(api, mod, Vendor_DrawList, draw_list, &g_draw_list_original);
    if (OPENRAC_RAC2_HOOK(api, mod, Item_VersionColor, version_color, &g_version_color_original) != OPENRAC_HOOK_OK)
        api->log(mod, OPENRAC_LOG_WARN, "no Item_VersionColor hook point: the vendor's icons keep their colour");
    if (OPENRAC_RAC2_HOOK(api, mod, Item_Colors, item_colors, &g_colors_original) != OPENRAC_HOOK_OK)
        api->log(mod, OPENRAC_LOG_WARN, "no Item_Colors hook point: no Platinum icons");
    if (OPENRAC_RAC2_HOOK(api, mod, Moby_GetHitMessage, get_hit, &g_get_hit_original) != OPENRAC_HOOK_OK)
        api->log(mod, OPENRAC_LOG_WARN, "no Moby_GetHitMessage hook point: the Mining Vehicle has no resistance");
    if (OPENRAC_RAC2_HOOK(api, mod, Level_Load, level_load, &g_load_original) != OPENRAC_HOOK_OK) {
        api->fail(mod, "no Level_Load hook point");
        return 1;
    }
    if (!g_weapon_look)
        api->log(mod, OPENRAC_LOG_WARN, "OpenRAC older than mod interface 1.29: shots keep their look");
    fx_start(api, mod);
    read_settings(0);
    api->on_settings(mod, read_settings, 0);
    api->on_frame(mod, on_frame, 0);
    book_file(0);
    check_order();
    log_(VERSION_LINE, 0);
    log_(D->name, 0);
    return 0;
}

/* Only for a build without the C runtime (clang -ffreestanding, lld-link /noentry /nodefaultlib);
 * the SDK's CMake build links the runtime, which has its own. */
#ifdef OPENRAC_FREESTANDING
int _fltused = 0;
int __stdcall _DllMainCRTStartup(void* h, unsigned reason, void* p) {
    (void)h; (void)reason; (void)p;
    return 1;
}
#endif
