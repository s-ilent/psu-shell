"""Regression checks for legacy host-test declaration selection."""
import _repo  # Shared tool import paths
import unittest
from pathlib import Path
from tempfile import TemporaryDirectory
from source_slice import declaration_range, declaration_start, host_font_queue, u32_array_declaration


class SourceSliceTests(unittest.TestCase):
    def test_array_formatting(self):
        for text in ('static const u32 sites[]={1,2};',
                     '  static const u32 sites [ ] =\n{\n  1, 2,\n};',
                     'static const u32 sites[] = PSU_SITES;'):
            self.assertEqual(u32_array_declaration(text, 'sites'), text.lstrip())

    def test_comments_and_strings(self):
        text = '/*\nstatic int start(void);\n*/\nconst char *s = "static int start";\nstatic int start(void) {}\n'
        self.assertEqual(declaration_start(text, 'static int start'), text.rindex('static int start'))

    def test_range_preserves_source(self):
        text = 'static\n int start(void) { return 1; }\nstatic int end(void) {}\n'
        self.assertEqual(declaration_range(text, 'static int start', 'static int end'), text[:text.index('static int end')])

    def test_missing_duplicate_or_reversed(self):
        with self.assertRaises(ValueError):
            declaration_start('static int starts(void);', 'static int start')
        with self.assertRaises(ValueError):
            declaration_start('static int start(void);\nstatic int start(void) {}', 'static int start')
        with self.assertRaises(ValueError):
            declaration_range('static int end(void);\nstatic int start(void);', 'static int start', 'static int end')

    def test_invalid_array(self):
        for text in ('static const u32 sites[]={1;2};',
                     'static const u32 sites[]=compute();',
                     'static const u32 sites[]={1,{2}};'):
            with self.subTest(text=text), self.assertRaises(ValueError):
                u32_array_declaration(text, 'sites')

    def test_host_queue_keeps_c_and_skips_naked_adapter(self):
        before = 'static const u32 glyph_sites [ ] = {1};\nstatic void tag_glyph(void) {}\n'
        naked = 'static __declspec ( naked ) void hook_glyph_queue(void) { __asm { ret } }\n'
        after = 'static __declspec ( noinline ) void __cdecl identify_glyph(u32 ptr) {}\n'
        with TemporaryDirectory() as directory:
            root = Path(directory)
            (root / 'modules').mkdir()
            (root / 'modules/font_queue.inc').write_text('#pragma intrinsic(_ReturnAddress)\n' + before + naked + after)
            self.assertEqual(host_font_queue(root), before + after)


if __name__ == '__main__':
    unittest.main()
