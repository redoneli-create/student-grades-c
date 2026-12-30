#!/usr/bin/env python3
import os
import pathlib
import shutil
import subprocess
import unittest

ROOT = pathlib.Path(__file__).resolve().parent.parent
EXE = ROOT / ("grades.exe" if os.name == "nt" else "grades")


class GradesTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        base = ROOT / ".tmp"
        base.mkdir(exist_ok=True)
        cls.root = base / f"grades-{os.getpid()}"
        if cls.root.exists():
            shutil.rmtree(cls.root)
        cls.root.mkdir(parents=True)

    @classmethod
    def tearDownClass(cls):
        shutil.rmtree(cls.root, ignore_errors=True)

    def setUp(self):
        self.work = self.root / self._testMethodName
        if self.work.exists():
            shutil.rmtree(self.work)
        self.work.mkdir(parents=True)

    def run_cmd(self, args):
        log = self.work / "out.txt"
        with open(log, "wb") as out:
            proc = subprocess.run(
                [str(EXE)] + args,
                cwd=str(self.work),
                stdout=out,
                stderr=subprocess.STDOUT,
            )
        return proc.returncode, log.read_text(encoding="utf-8", errors="replace")

    def test_add_and_list(self):
        rc, out = self.run_cmd(["add", "2024001", "Alice", "CS", "90", "85", "88"])
        self.assertEqual(rc, 0, out)
        self.assertIn("已添加", out)

        rc, out = self.run_cmd(["list"])
        self.assertEqual(rc, 0, out)
        self.assertIn("Alice", out)
        self.assertIn("2024001", out)
        self.assertIn("263.00", out)
        self.assertIn("87.67", out)

    def test_csv_file(self):
        rc, out = self.run_cmd(["add", "2024001", "Alice", "CS", "90", "85", "88"])
        self.assertEqual(rc, 0, out)
        csv_path = self.work / "students.csv"
        self.assertTrue(csv_path.exists())
        lines = csv_path.read_text(encoding="utf-8").strip().splitlines()
        self.assertEqual(lines[0], "id,name,class,math,english,c")
        self.assertEqual(lines[1], "2024001,Alice,CS,90.00,85.00,88.00")

    def test_duplicate_id(self):
        rc, out = self.run_cmd(["add", "2024001", "Alice", "CS", "90", "85", "88"])
        self.assertEqual(rc, 0, out)
        rc, out = self.run_cmd(["add", "2024001", "Bob", "CS", "70", "70", "70"])
        self.assertNotEqual(rc, 0)
        self.assertIn("已存在", out)

    def test_invalid_score(self):
        rc, out = self.run_cmd(["add", "2024001", "Alice", "CS", "101", "85", "88"])
        self.assertNotEqual(rc, 0)
        self.assertIn("0 到 100", out)

    def test_update_delete(self):
        self.assertEqual(self.run_cmd(["add", "2024001", "Alice", "CS", "90", "85", "88"])[0], 0)
        rc, out = self.run_cmd(["update", "2024001", "99", "98", "97"])
        self.assertEqual(rc, 0, out)
        rc, out = self.run_cmd(["list"])
        self.assertIn("99.0", out)
        self.assertIn("294.00", out)

        rc, out = self.run_cmd(["delete", "2024001"])
        self.assertEqual(rc, 0, out)
        rc, out = self.run_cmd(["list"])
        self.assertIn("暂无数据", out)

    def test_search(self):
        self.run_cmd(["add", "2024001", "Alice", "CS", "90", "85", "88"])
        self.run_cmd(["add", "2024002", "Bob", "SE", "70", "75", "80"])

        rc, out = self.run_cmd(["search", "2024"])
        self.assertEqual(rc, 0, out)
        self.assertIn("Alice", out)
        self.assertIn("Bob", out)

        rc, out = self.run_cmd(["search", "Bob"])
        self.assertIn("Bob", out)
        self.assertNotIn("Alice", out)

        rc, out = self.run_cmd(["search", "nobody"])
        self.assertIn("没有找到", out)

    def test_stats(self):
        self.run_cmd(["add", "2024001", "Alice", "CS", "90", "85", "88"])
        self.run_cmd(["add", "2024002", "Bob", "CS", "50", "70", "80"])
        self.run_cmd(["add", "2024003", "Carol", "SE", "60", "60", "60"])
        rc, out = self.run_cmd(["stats"])
        self.assertEqual(rc, 0, out)
        self.assertIn("学生人数: 3", out)
        self.assertIn("全科及格: 2 人 (66.7%)", out)
        self.assertIn("最高总分: 263.00", out)
        self.assertIn("最低总分: 180.00", out)

    def test_sort(self):
        self.run_cmd(["add", "2024001", "Alice", "CS", "90", "85", "88"])
        self.run_cmd(["add", "2024002", "Bob", "SE", "50", "60", "70"])
        rc, out = self.run_cmd(["sort", "total"])
        self.assertEqual(rc, 0, out)
        self.assertLess(out.index("Alice"), out.index("Bob"))

        rc, out = self.run_cmd(["sort", "id"])
        self.assertLess(out.index("2024001"), out.index("2024002"))

    def test_menu_add(self):
        inp = self.work / "input.txt"
        inp.write_text("1\n2024001\nAlice\nCS\n90\n85\n88\n0\n", encoding="utf-8")
        log = self.work / "menu.out"
        with open(log, "wb") as out, open(inp, "rb") as fin:
            proc = subprocess.run(
                [str(EXE)],
                cwd=str(self.work),
                stdin=fin,
                stdout=out,
                stderr=subprocess.STDOUT,
            )
        self.assertEqual(proc.returncode, 0)
        text = log.read_text(encoding="utf-8", errors="replace")
        self.assertIn("已添加", text)
        rc, out = self.run_cmd(["list"])
        self.assertEqual(rc, 0, out)
        self.assertIn("Alice", out)

    def test_help(self):
        rc, out = self.run_cmd(["--help"])
        self.assertEqual(rc, 0, out)
        self.assertIn("usage:", out)

    def test_unknown_command(self):
        rc, out = self.run_cmd(["bogus"])
        self.assertNotEqual(rc, 0)
        self.assertIn("usage:", out)


if __name__ == "__main__":
    unittest.main()