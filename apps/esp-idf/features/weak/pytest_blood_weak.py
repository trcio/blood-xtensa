# Weak exports on the chip: IDF's own way of running a Unity app.
import pytest
from pytest_embedded import Dut


@pytest.mark.esp32
@pytest.mark.generic
@pytest.mark.parametrize('config', ['default', 'perf', 'sharded'], indirect=True)
def test_blood_weak(dut: Dut) -> None:
    dut.run_all_single_board_cases(group='weak', timeout=60)
