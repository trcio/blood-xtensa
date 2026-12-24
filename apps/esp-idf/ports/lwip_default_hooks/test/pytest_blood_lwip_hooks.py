# The port of lwip_default_hooks.c on the chip, with its weak hooks left alone and with two replaced.
import pytest
from pytest_embedded import Dut


@pytest.mark.esp32
@pytest.mark.generic
@pytest.mark.parametrize('config', ['default', 'replaced'], indirect=True)
def test_blood_lwip_hooks(dut: Dut) -> None:
    dut.expect_unity_test_output(timeout=60)
