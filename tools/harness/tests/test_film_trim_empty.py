"""Match films' trim (ae_match_film.c) gives the engine's free no NULL when the films folder has no film."""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from harness import CHECK_FAILED, build, function, mutated, read, run

GUARDS = (("\t\tif (names)\n\t\t\tfree(names);\n\t\tif (sizes)\n\t\t\tfree(sizes);\n\t\tif (picked)\n\t\t\tfree(picked);\n",
           "\t\tfree(names);\n\t\tfree(sizes);\n\t\tfree(picked);\n"))


def generated(fault=None):
    code = function(read("port/linux/game/ae_match_film.c"), "films_trim") + "\n"
    if fault:
        code = mutated(code, *fault)
    return (("under_test.inc", code),)


def test_empty_folder():
    status, output = run(build("film_trim_empty", generated()), "empty")
    assert status == 0, output


def test_negative_control():
    status, output = run(build("film_trim_empty", generated(GUARDS)), "empty")
    assert status == CHECK_FAILED, output
