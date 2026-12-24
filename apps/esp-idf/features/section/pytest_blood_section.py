# Blood's data and functions in named linker sections: IDF's own way of running a Unity app.
import pytest
from pytest_embedded import Dut


@pytest.mark.esp32
@pytest.mark.generic
@pytest.mark.parametrize('config', ['default'], indirect=True)
def test_blood_section(dut: Dut) -> None:
    dut.run_all_single_board_cases(group='section', timeout=120)
