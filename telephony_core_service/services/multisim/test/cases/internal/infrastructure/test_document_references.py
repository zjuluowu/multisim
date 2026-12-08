"""Exercise the offline reference gate against valid and broken local trees."""

from contextlib import redirect_stdout
from io import StringIO
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch
from urllib.parse import quote

TEST = Path(__file__).resolve().parents[3]
sys.path.insert(0, str(TEST / "scripts"))
import check_document_references as gate


class DocumentReferences(unittest.TestCase):
    def setUp(self):
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        self.root = Path(temporary.name)
        self.destination = gate.DOCS + "guide.md"
        self.paths = {self.destination}
        self.put(self.destination, '# Guide\n## Stop & Drain\n<a id="shutdown"></a>\n## Stop & Drain\n')

    def put(self, name, source):
        path = self.root / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(source, encoding="utf-8")
        self.paths.add(name)
        return path

    def inspect(self, name, source, historical=()):
        self.put(name, source)
        rows = gate.check(self.root, self.paths, set(historical))["references"]
        return [(row["category"], row["reason"]) for row in rows if row["file"] == name]

    def test_root_link(self):
        self.assertEqual(self.inspect("AGENTS.md", f"[coding rules](/{self.destination})"), [
            ("R3", "resolved"),
        ])

    def test_removed_link(self):
        self.assertEqual(self.inspect("AGENTS.md", "[coding rules](removed.md)"), [("R2", "missing path")])

    def test_retired_path(self):
        old = gate.DOCS + "SIM_Target_Architecture_Design_v1.2.md"
        self.put(old.replace("docs/", "docs/reference_archive/architecture/"), "# Design")
        self.assertEqual(self.inspect(gate.MODULE + "card/card.h", "// Design: " + old), [
            ("R1", "retired path"),
        ])

    def test_relative_path(self):
        self.assertEqual(self.inspect(gate.DOCS + "sub/README.md", f"[guide](../{Path(self.destination).name})"), [("R3", "resolved")])
        self.assertEqual(self.inspect(gate.DOCS + "sub/README.md", "[guide](guide.md)"), [("R2", "missing path")])

    def test_generated_duplicate_and_explicit_anchors(self):
        self.assertEqual(self.inspect("README.md", f"""[heading]({self.destination}#stop--drain)
[duplicate]({self.destination}#stop--drain-1)
[explicit]({self.destination}#shutdown)
"""), [("R3", "resolved")] * 3)

    def test_missing_anchor_and_local_anchor(self):
        self.assertEqual(self.inspect(gate.DOCS + "dev.md", '# Setup\n[here](#setup) [typo](guide.md#shut-down)'), [
            ("R3", "resolved"), ("R2", "missing anchor"),
        ])

    def test_reference_style_links(self):
        self.assertEqual(self.inspect(gate.DOCS + "dev.md", '''[one][rules] and [rules][] and [rules].
[broken] [bad]

[rules]: <guide.md#shutdown> "title"
[bad]: missing.md
'''), [("R3", "resolved")] * 3 + [("R2", "missing path")])

    def test_fenced_indented_and_inline_examples(self):
        self.assertEqual(self.inspect("README.md", '''````md
```
[example](missing.md)
````
    [indented](missing.md)
`[inline](missing.md)`
<!-- [hidden](missing.md) -->
'''), [])

    def test_source_comment_and_literal_distinguished(self):
        self.assertEqual(self.inspect(gate.MODULE + "device/resource/x.cpp", '''
const char *sample = "docs/example.md";
const char *url = "https://example.com"; // See docs/guide.md.
void Run(); /* Requires docs/missing.md. */
'''), [("R3", "resolved"), ("R1", "missing path")])

    def test_markdown_in_task_index(self):
        self.assertEqual(self.inspect(gate.DOCS + "index.json", '{"notes": "Follow [rules](guide.md#gone)."}'),
                         [("R2", "missing anchor")])

    def test_yaml_configuration(self):
        self.assertEqual(self.inspect(gate.MODULE + "test/config/test.yml", 'docs: "docs/missing.md"'),
                         [("R2", "missing path")])

    def commit_fixture(self):
        subprocess.run(["git", "init", "-q", str(self.root)], check=True)
        args = ["git", "-C", str(self.root)]
        subprocess.run(args + ["add", "."], check=True)
        subprocess.run(args + ["-c", "user.name=Fixture", "-c", "user.email=fixture@example.invalid",
                               "commit", "-qm", "fixture"], check=True)
        return subprocess.check_output(args + ["rev-parse", "HEAD"], text=True).strip()

    def test_fixed_git_reference_and_main_reference(self):
        prefix = "https://github.com/zjuluowu/multisim/blob/"
        self.put("old.md", "# Original")
        pinned = self.commit_fixture()
        (self.root / "old.md").unlink()
        self.assertEqual(self.inspect("README.md", f"[base]({prefix}{pinned}/old.md)\n"
                         f"[main]({prefix}main/old.md)\n[external](https://example.com/file.md)"),
                         [("R5", "fixed Git SHA"), ("R2", "missing path")])

    def test_fake_history_reference_fails(self):
        self.commit_fixture()
        prefix = "https://github.com/zjuluowu/multisim/blob/"
        self.assertEqual(self.inspect("README.md", f"[fake]({prefix}{'0' * 40}/missing.md)"),
                         [("R2", "path or revision absent from local Git history")])

    def test_tampered_frozen_evidence_is_rejected(self):
        name = gate.MODULE + "/".join(("test", "docs", "evidence", "frozen", "README.md"))
        self.put(name, "[original](old.md)")
        pinned = self.commit_fixture()
        self.put(name, "[modified](missing.md)")
        self.assertEqual(gate.changed_historical_files(self.root, pinned, self.paths), [name])

    def test_multiline_source_comment(self):
        self.assertEqual(self.inspect(gate.MODULE + "device/resource/x.cpp", "/*\ndocs/missing.md\n*/\n"),
                         [("R1", "missing path")])

    def test_wrapped_links_and_reference_destinations(self):
        self.assertEqual(self.inspect(gate.DOCS + "dev.md", """[broken](
  missing.md
)
[ref][rules]

[rules]:
  guide.md#missing
"""), [("R2", "missing path"), ("R2", "missing anchor")])

    def test_list_navigation_is_not_an_indented_code_example(self):
        self.assertEqual(self.inspect("README.md", "- Development\n\n    [guide](missing.md)\n"),
                         [("R2", "missing path")])

    def test_standalone_configuration_document_value(self):
        self.assertEqual(self.inspect(gate.MODULE + 'test/config/test.json', '{"doc":"no-such.md"}'),
                         [("R2", "missing path")])

    def test_out_of_range_source_line_anchor(self):
        self.assertEqual(self.inspect("README.md", f"[too far]({self.destination}#L1000)"),
                         [("R2", "invalid line anchor")])

    def test_historical_evidence_is_read_only(self):
        name = gate.MODULE + "/".join(("test", "docs", "evidence", "frozen", "README.md"))
        original = "[record](old.md)\n"
        self.assertEqual(self.inspect(name, original, historical=[name]), [("R6", "recorded test evidence")])
        self.assertEqual((self.root / name).read_bytes(), original.encode())

    def test_new_file_cannot_inherit_historical_exemption(self):
        name = gate.MODULE + "/".join(("test", "docs", "evidence", "new", "README.md"))
        self.assertEqual(self.inspect(name, "[invalid](old.md)"), [("R2", "missing path")])

    def test_current_archived_design_cannot_be_whitelisted(self):
        name = gate.ARCHIVE + "architecture/current.md"
        self.assertEqual(self.inspect(name, "[invalid](old.md)", historical=[name]), [("R2", "missing path")])

    def test_chinese_paths_and_url_encoding(self):
        name = "卡会话 (说明).md"
        self.put(gate.DOCS + name, "# 会话约束\n")
        target = quote(name) + "#" + quote("会话约束")
        self.assertEqual(self.inspect(gate.DOCS + "dev.md", f"[encoded]({target})\n[raw](<{name}> )"),
                         [("R3", "resolved"), ("R3", "resolved")])

    def test_cli_returns_failure_for_deleted_link_target(self):
        self.put("AGENTS.md", f"[guide]({self.destination})")
        subprocess.run(["git", "init", "-q", str(self.root)], check=True)
        subprocess.run(["git", "-C", str(self.root), "add", "."], check=True)
        tree = subprocess.check_output(["git", "-C", str(self.root), "write-tree"], text=True).strip()
        with patch.object(gate, "REPO", self.root), patch.object(gate, "HISTORY_BASELINE", tree), \
                patch.object(sys, "argv", ["check_document_references.py"]), redirect_stdout(StringIO()):
            self.assertFalse(gate.main())
            (self.root / self.destination).unlink()
            self.assertTrue(gate.main())


if __name__ == "__main__":
    unittest.main()
