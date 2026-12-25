# Calls in reach of a call8 and out of it: IDF's own way of running a Unity app.
import pytest
from pytest_embedded import Dut


@pytest.mark.esp32
@pytest.mark.generic
@pytest.mark.parametrize('config', ['default'], indirect=True)
def test_blood_calls(dut: Dut) -> None:
    dut.run_all_single_board_cases(group='calls', timeout=120)
