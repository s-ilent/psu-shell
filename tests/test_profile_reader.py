"""Whitespace perturbation and fail-closed tests for native table readers."""
import _repo  # Shared tool import paths
import unittest
from profile_reader import hex_array, literal_defines, macro_rows, signature_spans


class ProfileReaderTests(unittest.TestCase):
    def test_array_whitespace(self):
        for text in ('static const u32 sites[]={0x12,0x34};',
                     'static const u32 sites [ ] =\n{\n  0x12, 0x34,\n}\n;'):
            self.assertEqual(hex_array(text, 'sites'), [0x12, 0x34])

    def test_changed_literal_not_hidden(self):
        self.assertNotEqual(hex_array('sites[]={0x12,0x35};', 'sites'), [0x12, 0x34])

    def test_invalid_arrays(self):
        for text in ('sites[]={};', 'sites[]={PSU_MISSING,0x34};',
                     'sites[]={0x12 0x34};', 'sites[]={0x12,,0x34};',
                     'sites[]={0x12+0x34};', 'other_sites[]={0x12};',
                     'sites[]={0x12}; sites[]={0x34};'):
            with self.subTest(text=text), self.assertRaises(ValueError):
                hex_array(text, 'sites')

    def test_define_alignment_and_continuation(self):
        text = '#define PSU_A  0x12\n  # define PSU_B\t{0x01, \\\n  0x02}\n'
        values = literal_defines(text)
        self.assertEqual(values['PSU_A'], '0x12')
        self.assertEqual(hex_array('sites[]=' + values['PSU_B'] + ';', 'sites'), [1, 2])

    def test_unsupported_define_not_read_as_literal(self):
        self.assertEqual(literal_defines('#define PSU_A 0x12 + 0x34\n#define PSU_B(x) 0x56\n'), {})

    def test_macro_rows_whitespace(self):
        fields = ('address', 'identifier', 'decimal')
        for text in ('SITE(0x123u,hook,2,0x12,0x34)',
                     '/* inventory */ SITE ( 0x123U, hook,\n 2, 0x12, /* byte */ 0x34 ) // end'):
            self.assertEqual(macro_rows(text, 'SITE', fields), [(0x123, 'hook', 2, b'\x12\x34')])

    def test_macro_rows_reject_unparsed_content(self):
        for text in ('SITE(0x12u,0x100)', 'SITE(0x12u,0x01,)',
                     'SITE(0x12u,0x01 0x02)', 'SITE(0x12u,0x01+0x02)',
                     'SITE(0x12u,0x01) BROKEN(0x13u,0x02)',
                     'SITE(0x12u,0x01) SITE(0x13u,)',
                     'SITE(0x12u,0x0/* split */1)'):
            with self.subTest(text=text), self.assertRaises(ValueError):
                macro_rows(text, 'SITE', ('address',))

    def test_macro_rows_preserve_mutated_bytes(self):
        self.assertEqual(macro_rows('SITE(0x12u,0x02)', 'SITE', ('address',)), [(0x12, b'\x02')])

    def test_signature_spans(self):
        text = '#define PSU_TEST_A_SITE  0x12\n#define PSU_TEST_A_SIG {0x01, 0x02}\n'
        self.assertEqual(signature_spans(text, 'PSU_TEST_', 1), [(0x12, b'\x01\x02')])
        for broken in (text.replace('A_SIG', 'B_SIG'), text.replace('0x02', 'BAD'), text.replace('A_SITE', 'A_OTHER')):
            with self.subTest(text=broken), self.assertRaises(ValueError):
                signature_spans(broken, 'PSU_TEST_', 1)
        with self.assertRaises(ValueError):
            signature_spans(text, 'PSU_TEST_', 2)


if __name__ == '__main__':
    unittest.main()
