# The ports of esp_partition and app_update, where IDF's own tests don't reach them: IDF's own way of running a Unity app.
import pytest
from pytest_embedded import Dut


@pytest.mark.esp32
@pytest.mark.generic
@pytest.mark.parametrize('config', ['default', 'rollback'], indirect=True)
def test_blood_ota(dut: Dut) -> None:
    dut.run_all_single_board_cases(timeout=60)


# anti_rollback never runs on a chip, whose eFuses can't be written back.
@pytest.mark.esp32
@pytest.mark.host_test
@pytest.mark.qemu
@pytest.mark.parametrize('config', ['default', 'rollback', 'anti_rollback'], indirect=True)
def test_blood_ota_qemu(dut: Dut) -> None:
    dut.run_all_single_board_cases(timeout=60)
