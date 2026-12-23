# Blood's runtime on ESP-IDF, on the chip: IDF's own way of running a Unity app.
import pytest
from pytest_embedded import Dut


@pytest.mark.esp32
@pytest.mark.generic
@pytest.mark.parametrize('config', ['default'], indirect=True)
def test_blood_runtime(dut: Dut) -> None:
    dut.run_all_single_board_cases(group='blood', timeout=120)


@pytest.mark.esp32
@pytest.mark.generic
@pytest.mark.parametrize('config', ['default'], indirect=True)
@pytest.mark.parametrize('case, text', [
    ('trap: index out of bounds', r'blood trap: bounds_check'),
    ('trap: overflow', r'blood trap: integer_overflow'),
    ('trap: division by zero', r'blood trap: division_by_zero'),
])
def test_blood_traps(dut: Dut, case: str, text: str) -> None:
    dut.expect_exact('Press ENTER to see the list of tests')
    dut.write(f'"{case}"')
    dut.expect(text)
    dut.expect_exact('Backtrace:')
    dut.expect_exact('Rebooting...')
    dut.expect_exact('Press ENTER to see the list of tests')
