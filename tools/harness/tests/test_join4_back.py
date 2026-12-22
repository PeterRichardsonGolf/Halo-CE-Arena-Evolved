import sys
from pathlib import Path

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from harness import build, enum_with, function, read, run


def join4(case):
    source = read('port/linux/game/menu_functions.c')
    generated = (('states.inc', enum_with(source, '_join4_away')), ('back.inc', function(source, 'join4_owner') + '\n' + function(source, 'join4_back')))
    status, output = run(build('join4_back', generated), case)
    assert status == 0, output


def test_joining_controller_can_back_out_of_its_quarter():
    join4('back')


@pytest.mark.xfail(strict=True, reason="GAP: join4_back (port/linux/game/menu_functions.c:26112) has no rule for a lone "
                   "gamepad in slot two to leave for player one")
def test_lone_gamepad_can_leave():
    join4('lone-pad')
