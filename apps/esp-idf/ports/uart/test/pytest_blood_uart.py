# The port of the UART driver, where IDF's own tests don't reach it: IDF's own way of running a Unity app.
import pytest
from pytest_embedded import Dut


@pytest.mark.esp32
@pytest.mark.generic
@pytest.mark.parametrize('config', ['size', 'perf_iram'], indirect=True)
def test_blood_uart(dut: Dut) -> None:
    dut.run_all_single_board_cases()


# QEMU sends at once and has no line, so only what needs neither.
@pytest.mark.esp32
@pytest.mark.host_test
@pytest.mark.qemu
@pytest.mark.parametrize('config', ['size', 'perf_iram'], indirect=True)
def test_blood_uart_qemu(dut: Dut) -> None:
    dut.run_all_single_board_cases(group='settings')
