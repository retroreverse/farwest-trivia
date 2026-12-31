"""Source-only regression tests for the generator's readability layer."""
import re
import unittest
import polish
import records


class PolishTests(unittest.TestCase):
    def test_sdk_user_offsets_match_sdk_41_byte_record(self):
        text = polish.offsets(records.SDK_USER)
        for name, offset in {'class':0,'keys':2,'state':6,'substt':8,'pfnacc':18,
                             'flags':20,'baud':24,'crdrat':26,'cltptr':32,
                             'polrou':36,'lcstat':40}.items():
            self.assertIn('/* +0x%02X */ %s'%(offset,name),text)
        self.assertEqual(polish.offsets(text),text)

    def test_annotations_preserve_all_c_tokens(self):
        text = records.SDK_USER + records.SDK_USRACC + records.CONFIG % 'trivia_config'
        annotated = polish.offsets(text)
        significant = lambda t: [(k,t[a:b]) for k,a,b in polish.tokens(t) if k not in ('ws','comment')]
        self.assertEqual(significant(text),significant(annotated))

    def test_command_tail_structure_accepts_renamed_import_views(self):
        source = ('int far _loadds sub_2_19d5(long context)\n{\n'
                  ' int handled=1;\n (*(custom_parser_view *)parsin)();\n'
                  ' goto command_done;\ncommand_done:\n return handled;\n}')
        result = polish.structure(source, 'GAME')
        self.assertNotIn('goto',result)
        self.assertIn('do {',result)
        self.assertEqual([x[2] for x in polish.split(result) if x[0]=='func'], ['sub_2_19d5'])

    def test_renames_leave_literals_opaque(self):
        text = 'int sub_1_0000; /* sub_1_0000 */\n#define CALL sub_1_0000\nchar *text="sub_1_0000";'
        result = polish.replace_words(text,{'sub_1_0000':'runtime_initialize'})
        self.assertIn('"sub_1_0000"',result)
        self.assertIn('#define CALL runtime_initialize',result)
        self.assertNotIn('int sub_1_0000',result)


if __name__ == '__main__':
    unittest.main()
