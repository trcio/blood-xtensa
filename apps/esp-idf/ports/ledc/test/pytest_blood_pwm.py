# The LEDC and MCPWM ports, where IDF's own tests don't reach them: IDF's own way of running a Unity app.
import pytest
from pytest_embedded import Dut


@pytest.mark.esp32
@pytest.mark.generic
@pytest.mark.parametrize('config', ['default'], indirect=True)
def test_blood_pwm(dut: Dut) -> None:
    dut.run_all_single_board_cases(timeout=60)
