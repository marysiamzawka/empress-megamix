"""Fix08 pins for saved-song restore and first wheel rebase."""
import json
from pathlib import Path
import sys
import unittest

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools' / 'offdisc'))
import build_vdisc


class SongWindowRestoreTests(unittest.TestCase):
    def test_native_restore_call_and_delay_slot_are_pinned(self):
        self.assertEqual(
            build_vdisc.HOOKS[0x19229c],
            (build_vdisc.JAL(0x18fd40), 'jal', 'restore_open_hook'),
        )
        words = json.loads((ROOT / 'tools/offdisc/reference-words.json').read_text())['words']
        self.assertEqual(words['19229c'], '0c063f50')
        self.assertEqual(words['1922a0'], '0260302d')
        source = (ROOT / 'tools/offdisc/build_vdisc.py').read_text()
        self.assertIn("assert word(0x1922a0) == 0x0260302d", source)

    def test_restore_wrapper_and_request_are_scoped(self):
        asm = (ROOT / 'tools/offdisc/songdb.S').read_text()
        c = (ROOT / 'tools/offdisc/song_window.c').read_text()
        self.assertIn('CCALL restore_open_hook, song_restore_open', asm)
        self.assertIn('request={*(u8 **)(scene+0xd4),folder,alias_key(song),song}', c)
        self.assertIn('const restore_request_t *outer=restore_request;', c)
        self.assertIn('restore_request=outer;', c)
        self.assertIn('if (r && (r->ctx!=ctx || r->folder!=id))r=0;', c)
        self.assertIn('window.rows[i].diff==d', c)
        self.assertIn('bind_keys(keys,window.view,r?r->song:-1)', c)

    def test_phase_zero_rebase_syncs_only_matching_initial_real_row(self):
        c = (ROOT / 'tools/offdisc/song_window.c').read_text()
        tick = c.split('void song_window_tick(u8 *wheel)', 1)[1].split(
            '\ns32 song_window_random', 1
        )[0]
        self.assertIn('window.initial && I32(MS_STATE+0x3c)==0', tick)
        self.assertIn('physical>=window.header', tick)
        self.assertIn('I32(MS_STATE+8)==physical', tick)
        self.assertIn('alias_key(I32(MS_STATE+0x24))==window.rows[focus-window.header].key', tick)
        self.assertIn('if (!menu || entry)I32(MS_STATE+8)=n/2;', tick)
        self.assertNotIn('physical==49', tick)


if __name__ == '__main__':
    unittest.main()
