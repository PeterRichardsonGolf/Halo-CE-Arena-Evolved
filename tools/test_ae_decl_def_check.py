"""tools/ae_decl_def_check.py catches a prototype in a header that its definition does not match, on scratch
sources (negative controls), and the tree has no mismatch outside its baseline."""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import ae_decl_def_check  # noqa: E402


def mismatches(tmp_path, header, source):
    (tmp_path / "x.h").write_text(header)
    (tmp_path / "x.c").write_text(source)
    root = ae_decl_def_check.ROOT
    ae_decl_def_check.ROOT = tmp_path
    try:
        return ae_decl_def_check.check(["x.h", "x.c"])
    finally:
        ae_decl_def_check.ROOT = root


def test_matching_declaration_passes(tmp_path):
    header = "typedef unsigned char boolean;\nboolean ready(const char *name, long count);\n"
    source = '#include "x.h"\nboolean ready(const char *label, long n)\n{\n\treturn 1;\n}\n'
    assert mismatches(tmp_path, header, source) == []


def test_changed_return_type_is_caught(tmp_path):
    header = "typedef unsigned char boolean;\nboolean ready(void);\n"
    source = "void *ready(void)\n{\n\treturn 0;\n}\n"
    assert [m[0] for m in mismatches(tmp_path, header, source)] == ["ready"]


def test_dropped_parameter_is_caught(tmp_path):
    header = "int add(int a, int b, int c);\n"
    source = "int add(int a, int b)\n{\n\treturn a + b;\n}\n"
    assert [m[0] for m in mismatches(tmp_path, header, source)] == ["add"]


def test_changed_scalar_kind_is_caught(tmp_path):
    header = "float scale(float value);\n"
    source = "float scale(int value)\n{\n\treturn (float)value;\n}\n"
    assert [m[0] for m in mismatches(tmp_path, header, source)] == ["scale"]


def test_todays_tree_has_no_new_mismatch():
    files = [f for f in ae_decl_def_check.tracked(["*.c", "*.h", "*.inc"]) if ae_decl_def_check.in_scope(f)]
    known = ae_decl_def_check.read_baseline()
    new = [m for m in ae_decl_def_check.check(files) if f"{m[0]} | {m[1]} | {m[2]}" not in known]
    assert not new, "prototype and definition differ (fix one, or --update the baseline with a reason): " + "; ".join(
        f"{m[0]} {m[1]}:{m[3]} vs {m[2]}:{m[4]}" for m in new)


def test_renamed_definition_is_not_compared(tmp_path):
    """A definition under a rename header's #define is another function: no mismatch with the real prototype;
    an #undef ends the rename (negative control: without the header the two are compared)."""
    names = "#define ready copy_ready\n"
    header = "typedef unsigned char boolean;\nboolean ready(void);\n"
    renamed = '#include "x_names.h"\nvoid *ready(void)\n{\n\treturn 0;\n}\n'
    undone = '#include "x_names.h"\n#undef ready\nvoid *ready(void)\n{\n\treturn 0;\n}\n'
    (tmp_path / "x_names.h").write_text(names)
    (tmp_path / "x.h").write_text(header)
    root = ae_decl_def_check.ROOT
    ae_decl_def_check.ROOT = tmp_path
    try:
        (tmp_path / "x.c").write_text(renamed)
        assert ae_decl_def_check.check(["x_names.h", "x.h", "x.c"]) == []
        (tmp_path / "x.c").write_text(undone)
        assert [m[0] for m in ae_decl_def_check.check(["x_names.h", "x.h", "x.c"])] == ["ready"]
    finally:
        ae_decl_def_check.ROOT = root
