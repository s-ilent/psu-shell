import pathlib
import tempfile
import subprocess
import unittest
from repo_hygiene import artifacts, clutter, duplicate_groups, link_errors, markdown_targets, paths

class HygieneTests(unittest.TestCase):
    def test_root(self):
        self.assertEqual(clutter({"trace.c", "README.md", "test_x.c", "tools/a.py", "old.txt"}), {"test_x.c", "old.txt"})
    def test_artifacts(self):
        self.assertEqual(artifacts({"captures/a.txt", "a/GAME.EXE", "tools/a.py", "dist/note.md",
            "graphics/research/native-shaders/decompiled/decompiled.zip", "other/decompiled.zip", "evidence/v0.46-build.txt"}),
            {"captures/a.txt", "a/GAME.EXE", "dist/note.md", "other/decompiled.zip"})
    def test_case_insensitive_local_artifacts(self):
        bad = {"tools/cache.PYC", "tools/cache.pyo", "tools/game.SCR",
               "tools/__PYCACHE__/note.txt", "DIST/note.md",
               "tools/Build/note.md", "build/compile_commands.json",
               "config/IMGUI.INI"}
        good = {"tools/build_helpers.py", "docs/reference.md",
                "evidence/v0.46-build.txt", "tools/description.scr.md",
                "graphics/research/native-shaders/decompiled/decompiled.zip"}
        self.assertEqual(artifacts(bad | good), bad)

    def test_links(self):
        text = "[a](../trace.c#L1) [b](https://example.org) [c](#section) [d](<with space.md>)\n"
        self.assertEqual(list(markdown_targets(text)), ["../trace.c", "with space.md"])
    def test_fences(self):
        text = "~~~md\n[x](bad.md)\n~~~\n[ok](good.md)\n\x60\x60\x60\n[x](no.md)\n\x60\x60\x60\n"
        self.assertEqual(list(markdown_targets(text)), ["good.md"])
    def test_encoded_link(self):
        self.assertEqual(list(markdown_targets("[a](one%20two.md?plain=1#x)")), ["one two.md"])
    def test_directories_and_case(self):
        tracked = {"docs/README.md", "tests/one.c", "trace.c"}
        text = "[a](../tests/) [b](../trace.c#L1) [c](../TRACE.C) [d](missing.md)"
        self.assertEqual(link_errors(tracked, lambda _: text),
                         {("docs/README.md", "../TRACE.C"), ("docs/README.md", "missing.md")})
    def test_history_is_not_current_guidance(self):
        self.assertEqual(link_errors({"evidence/old.md"}, lambda _: "[x](old-path)"), set())
    def test_index_duplicates_and_nul_paths(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = pathlib.Path(tmp)
            subprocess.run(["git", "init", "-q", str(root)], check=True)
            for p in ("a file", "b file", "different"):
                (root / p).write_text("same" if p.endswith("file") else "other")
            subprocess.run(["git", "-C", str(root), "add", "."], check=True)
            self.assertEqual(paths(root), {"a file", "b file", "different"})
            self.assertEqual(duplicate_groups(root), [["a file", "b file"]])

if __name__ == "__main__":
    unittest.main()
