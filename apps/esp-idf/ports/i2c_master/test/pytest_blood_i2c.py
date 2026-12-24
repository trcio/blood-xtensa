# The ports of the I2C driver, where IDF's own tests don't reach them: IDF's own way of running a Unity app.
import pytest
from pytest_embedded import Dut


@pytest.mark.esp32
@pytest.mark.generic
@pytest.mark.parametrize('config', ['size', 'iram', 'slave_v2'], indirect=True)
def test_blood_i2c(dut: Dut) -> None:
    dut.run_all_single_board_cases()
