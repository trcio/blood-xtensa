# The ports of esp_hw_support's, esp_system's and esp_mm's small files, where IDF's own tests don't reach them: IDF's own way of
# running a Unity app. The cases marked [board] need hardware QEMU lacks.
import pytest
from pytest_embedded import Dut


@pytest.mark.esp32
@pytest.mark.generic
@pytest.mark.parametrize('config', ['default', 'options', 'single'], indirect=True)
def test_blood_chip(dut: Dut) -> None:
    dut.run_all_single_board_cases(timeout=120)
