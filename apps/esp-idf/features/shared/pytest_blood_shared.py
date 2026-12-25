# One function for C and Blood where both call an export: IDF's own way of running a Unity app.
import pytest
from pytest_embedded import Dut


@pytest.mark.esp32
@pytest.mark.generic
@pytest.mark.parametrize('config', ['default'], indirect=True)
def test_blood_shared(dut: Dut) -> None:
    dut.run_all_single_board_cases(group='shared', timeout=120)
