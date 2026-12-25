# The port of the flash driver, where IDF's own tests don't reach it: IDF's own way of running a Unity app.
import pytest
from pytest_embedded import Dut


@pytest.mark.esp32
@pytest.mark.generic
@pytest.mark.parametrize('config', ['default', 'verify'], indirect=True)
def test_blood_flash(dut: Dut) -> None:
    dut.run_all_single_board_cases(timeout=60)


@pytest.mark.esp32
@pytest.mark.host_test
@pytest.mark.qemu
@pytest.mark.parametrize('config', ['default', 'verify'], indirect=True)
def test_blood_flash_qemu(dut: Dut) -> None:
    dut.run_all_single_board_cases(timeout=60)
