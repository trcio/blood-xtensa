# The app prints what every call answers. gcc's console and Blood's are compared by whoever runs both.
import pytest
from pytest_embedded_idf.dut import IdfDut


@pytest.mark.esp32
@pytest.mark.generic
@pytest.mark.parametrize('config', ['default', 'perf', 'debug'], indirect=True)
def test_blood_tls(dut: IdfDut) -> None:
    dut.expect_exact('all cases done', timeout=1800)
