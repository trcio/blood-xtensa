# The ports of esp_event, esp_system's services and the interrupt allocator, where IDF's own tests don't reach them: IDF's own way
# of running a Unity app.
import pytest
from pytest_embedded import Dut


@pytest.mark.esp32
@pytest.mark.generic
@pytest.mark.parametrize('config', ['default', 'plain', 'single'], indirect=True)
def test_blood_system(dut: Dut) -> None:
    dut.run_all_single_board_cases(timeout=120)


@pytest.mark.esp32
@pytest.mark.host_test
@pytest.mark.qemu
@pytest.mark.parametrize('config', ['default', 'plain', 'single'], indirect=True)
def test_blood_system_qemu(dut: Dut) -> None:
    dut.run_all_single_board_cases(timeout=120)
