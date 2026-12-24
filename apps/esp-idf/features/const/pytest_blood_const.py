# `const: true` on @c_static, on the chip: IDF's own way of running a Unity app.
import pytest
from pytest_embedded import Dut

CONFIGS = ['os', 'o2']


@pytest.mark.esp32
@pytest.mark.generic
@pytest.mark.parametrize('config', CONFIGS, indirect=True)
def test_blood_const(dut: Dut) -> None:
    dut.run_all_single_board_cases(group='const', timeout=60)


@pytest.mark.esp32
@pytest.mark.generic
@pytest.mark.parametrize('config', CONFIGS, indirect=True)
@pytest.mark.parametrize('case', ["write: gcc's constant", "write: Blood's constant"])
def test_blood_const_write_faults(dut: Dut, case: str) -> None:
    dut.expect_exact('Press ENTER to see the list of tests')
    dut.write(f'"{case}"')
    dut.expect_exact('Guru Meditation Error')
    dut.expect_exact('Rebooting...')
    dut.expect_exact('Press ENTER to see the list of tests')
