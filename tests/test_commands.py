from contextlib import redirect_stderr, redirect_stdout
import io
import json
from pathlib import Path
import tempfile
import unittest

from qdcg.cli import main


class CommandTests(unittest.TestCase):
    def _run_cli(self, argv: list[str]) -> tuple[int, str, str]:
        stdout = io.StringIO()
        stderr = io.StringIO()
        with redirect_stdout(stdout), redirect_stderr(stderr):
            code = main(argv)
        return code, stdout.getvalue(), stderr.getvalue()

    def test_missing_command_exits_with_code_2(self) -> None:
        with self.assertRaises(SystemExit) as ctx:
            self._run_cli([])
        self.assertEqual(ctx.exception.code, 2)

    def test_init_creates_qdcg_dir_and_is_idempotent(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            code, out, err = self._run_cli(["init", tmp])
            self.assertEqual(code, 0)
            self.assertEqual(err, "")
            self.assertTrue((Path(tmp) / ".qdcg").is_dir())
            self.assertIn("Initialized QDCG", out)

            code2, out2, err2 = self._run_cli(["init", tmp])
            self.assertEqual(code2, 0)
            self.assertEqual(err2, "")
            self.assertIn("already initialized", out2)

    def test_init_rejects_missing_path_and_file_path(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            missing = str(Path(tmp) / "missing")
            code, _, err = self._run_cli(["init", missing])
            self.assertEqual(code, 1)
            self.assertIn("does not exist", err)

            file_path = Path(tmp) / "file.txt"
            file_path.write_text("hello", encoding="utf-8")
            code2, _, err2 = self._run_cli(["init", str(file_path)])
            self.assertEqual(code2, 1)
            self.assertIn("not a directory", err2)

    def test_init_fails_if_qdcg_is_a_file(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            (Path(tmp) / ".qdcg").write_text("conflict", encoding="utf-8")
            code, _, err = self._run_cli(["init", tmp])
            self.assertEqual(code, 1)
            self.assertIn("not a directory", err)

    def test_index_detects_full_and_incremental_modes(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            code, out, _ = self._run_cli(["index", tmp])
            self.assertEqual(code, 0)
            self.assertIn("full index target", out)

            qdcg_dir = Path(tmp) / ".qdcg"
            qdcg_dir.mkdir()
            (qdcg_dir / "manifest.json").write_text("{}", encoding="utf-8")

            code2, out2, _ = self._run_cli(["index", tmp])
            self.assertEqual(code2, 0)
            self.assertIn("incremental index target", out2)

            code3, out3, _ = self._run_cli(["index", tmp, "--full"])
            self.assertEqual(code3, 0)
            self.assertIn("full index target", out3)

    def test_index_rejects_invalid_path(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            missing = str(Path(tmp) / "nope")
            code, _, err = self._run_cli(["index", missing])
            self.assertEqual(code, 1)
            self.assertIn("does not exist", err)

    def test_status_requires_initialization(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            code, _, err = self._run_cli(["status", tmp])
            self.assertEqual(code, 1)
            self.assertIn("not initialized", err)

    def test_status_reports_initialized_without_manifest(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            (Path(tmp) / ".qdcg").mkdir()
            code, out, err = self._run_cli(["status", tmp])
            self.assertEqual(code, 0)
            self.assertEqual(err, "")
            self.assertIn("no snapshots built yet", out)

    def test_status_reads_manifest_details(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            qdcg_dir = Path(tmp) / ".qdcg"
            qdcg_dir.mkdir()
            manifest = {
                "format_version": 1,
                "git_head": "abc123",
                "merkle_root": "deadbeef",
                "built_at": "2026-12-03T15:00:00Z",
                "snapshots": ["snapshot_deadbeef.qdcg"],
            }
            (qdcg_dir / "manifest.json").write_text(
                json.dumps(manifest), encoding="utf-8"
            )

            code, out, err = self._run_cli(["status", tmp])
            self.assertEqual(code, 0)
            self.assertEqual(err, "")
            self.assertIn("snapshot_deadbeef.qdcg", out)
            self.assertIn("abc123", out)
            self.assertIn("Retained snapshots: 1", out)

    def test_status_rejects_corrupt_manifest(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            qdcg_dir = Path(tmp) / ".qdcg"
            qdcg_dir.mkdir()
            (qdcg_dir / "manifest.json").write_text("{bad json", encoding="utf-8")

            code, _, err = self._run_cli(["status", tmp])
            self.assertEqual(code, 1)
            self.assertIn("Failed to read manifest", err)

    def test_query_validation_and_manifest_check(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            code, _, err = self._run_cli(["query", "   ", "--repo", tmp])
            self.assertEqual(code, 2)
            self.assertIn("cannot be empty", err)

            code2, _, err2 = self._run_cli(["query", "find_def main", "--repo", tmp])
            self.assertEqual(code2, 1)
            self.assertIn("No index found", err2)

            qdcg_dir = Path(tmp) / ".qdcg"
            qdcg_dir.mkdir()
            (qdcg_dir / "manifest.json").write_text("{}", encoding="utf-8")

            code3, out3, err3 = self._run_cli(
                ["query", "find_def main", "--repo", tmp]
            )
            self.assertEqual(code3, 0)
            self.assertEqual(err3, "")
            self.assertIn("Validated query 'find_def main'", out3)


if __name__ == "__main__":
    unittest.main()
