# Blood functions with C's `...` and va_list, on the chip: IDF's own way of running a Unity app.
import pytest
from pytest_embedded import Dut


@pytest.mark.esp32
@pytest.mark.generic
@pytest.mark.parametrize('config', ['default'], indirect=True)
def test_blood_valist(dut: Dut) -> None:
    dut.run_all_single_board_cases(group='blood', timeout=120)
