# The app prints what every call answers. gcc's console and Blood's are compared by whoever runs both.
import pytest
from pytest_embedded_idf.dut import IdfDut


@pytest.mark.esp32
@pytest.mark.generic
@pytest.mark.parametrize('config', ['default', 'sets', 'embed', 'restore'], indirect=True)
def test_blood_wifi(dut: IdfDut) -> None:
    dut.expect_exact('all cases done', timeout=1800)
