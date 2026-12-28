/* Capacities of the original EMPRESS resources, not catalog/library limits.
 * Imported data needs its own identity mapping before these can be extended. */
#ifndef SONG_RESOURCES_H
#define SONG_RESOURCES_H
#define E16_RESOURCE_SONGS 99
#define E16_RESOURCE_STYLES 2
#define E16_RESOURCE_DIFFS 5
#define E16_RANKING_DIFFS 3
#define E16_RANKING_SECTORS 30
#ifndef __ASSEMBLER__
int song_catalog_row(int song);
/* Container zero belongs to SELECT, never the imported PLAY title card.
 * Preserve every legitimate alternate and only repair a nonzero dangling
 * SELECT sprite reference when the imported base card is well-formed. */
static inline unsigned resource_title_fallback(unsigned selected, unsigned base, unsigned card)
{
    if (selected && !(selected >> 16) && card >= 463 && card < 0x8000 && (base >> 16) == card)
        return base;
    return selected;
}
#endif
#endif
