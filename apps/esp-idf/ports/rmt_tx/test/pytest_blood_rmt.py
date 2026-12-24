# The ports of the RMT driver, where IDF's own tests don't reach them: IDF's own way of running a Unity app.
import pytest
from pytest_embedded import Dut


@pytest.mark.esp32
@pytest.mark.generic
@pytest.mark.parametrize('config', ['size', 'perf'], indirect=True)
def test_blood_rmt(dut: Dut) -> None:
    dut.run_all_single_board_cases()


# QEMU has no transmitter, but the encoders need none.
@pytest.mark.esp32
@pytest.mark.host_test
@pytest.mark.qemu
@pytest.mark.parametrize('config', ['size', 'perf'], indirect=True)
def test_blood_rmt_qemu(dut: Dut) -> None:
    dut.run_all_single_board_cases(group='encoder')
