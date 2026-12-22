#include <assert.h>
#include <stdio.h>

typedef unsigned int u32;
typedef int s32;
typedef unsigned char u8;
typedef unsigned long long arg;

static u32 dp, owner_mask_state, autoplay, phase, frame;

#define FAST_SLOW_TEST 1
#define LOOP_PAD() ((void)0)
#define fs_dp() (dp)
#define gsm_mask() (owner_mask_state)
#define fs_auto() (autoplay)
#define fs_phase() (phase)
#define fs_frame() (frame)
#define fs_player_ghost(side) (0u)
#define fs_player_counters(side) (1u)
#define fs_judge_y(hud, side) (235)
#define fs_layout() (4)

static u32 fs_word(u32 address) { (void)address; return 0; }
static void gsm_reset(void) {}
static arg fs_ring_body(arg a, arg b, arg c, arg d, arg e, arg f, arg g, arg h)
{ (void)a;(void)b;(void)c;(void)d;(void)e;(void)f;(void)g;(void)h;return 0; }
static arg fs_input_body(arg a, arg b, arg c, arg d, arg e, arg f, arg g, arg h)
{ (void)a;(void)b;(void)c;(void)d;(void)e;(void)f;(void)g;(void)h;return 0; }
static arg fs_play_body(arg a, arg b, arg c, arg d, arg e, arg f, arg g, arg h)
{ (void)a;(void)b;(void)c;(void)d;(void)e;(void)f;(void)g;(void)h;return 0; }
static arg fs_result_body(arg a, arg b, arg c, arg d, arg e, arg f, arg g, arg h)
{ (void)a;(void)b;(void)c;(void)d;(void)e;(void)f;(void)g;(void)h;return 0; }
static s32 fs_native_text(const char *text, s32 colour, s32 x, s32 y,
                          s32 alpha, s32 rotation, s32 layer,
                          const void *rect, s32 flags)
{ (void)text;(void)colour;(void)x;(void)y;(void)alpha;(void)rotation;(void)layer;(void)rect;(void)flags;return 0; }
static arg fs_native_small_text(arg a, arg b, arg c, arg d, arg e, arg f,
                                arg g, arg h, arg i)
{ (void)a;(void)b;(void)c;(void)d;(void)e;(void)f;(void)g;(void)h;(void)i;return 0; }

#include "../offdisc/fast_slow.c"

int main(void)
{
    fast_slow_enabled = 1;
    fs_counters_enabled = 1;
    phase = 5;
    frame = 100;
    dp = 1;
    owner_mask_state = 1;

    fs_record(5, 3, 0, -1, 1);
    fs_record(7, 4, 1, 1, 1);

    assert(fs_side[0].word.shown && !fs_side[0].word.late);
    assert(fs_side[1].word.shown && fs_side[1].word.late);
    assert(fs_side[0].fast == 1 && fs_side[0].slow == 1);
    assert(fs_side[1].fast == 0 && fs_side[1].slow == 0);

    assert(fs_word_mask(1, 0) == 3);
    assert(fs_word_mask(1, 1) == 3);
    assert(fs_word_mask(1, 2) == 3);
    assert(fs_word_mask(1, 3) == 1);
    owner_mask_state = 3;
    assert(fs_word_mask(1, 0) == 3);
    owner_mask_state = 0;
    assert(fs_word_mask(1, 2) == 0);
    dp = 0;
    owner_mask_state = 1;
    assert(fs_word_mask(0, 0) == 1);
    assert(fs_word_mask(0, 1) == 1);
    assert(fs_word_mask(0, 2) == 1);
    owner_mask_state = 3;
    assert(fs_word_mask(0, 0) == 3);

    dp = 1;
    owner_mask_state = 1;
    fs_record(10, 1, 0, 0, 1);
    assert(!fs_side[0].word.shown);
    assert(fs_side[1].word.shown && fs_side[1].word.late);

    fs_reset();
    assert(!fs_side[0].word.shown && !fs_side[1].word.shown);
    assert(fs_side[0].fast == 0 && fs_side[0].slow == 0);
    assert(fs_side[1].fast == 0 && fs_side[1].slow == 0);

    dp = 0;
    fs_record(5, 2, 1, -1, 1);
    assert(fs_side[1].word.shown && !fs_side[1].word.late);
    assert(fs_side[1].fast == 1 && fs_side[0].fast == 0);

    puts("DP Type A/B/C side ownership, shared counters, PGREAT and reset: PASS");
    return 0;
}
