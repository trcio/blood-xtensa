# The ports of pthread and newlib, where IDF's own tests don't reach them: IDF's own way of running a Unity app.
# `default` has no VFS component, so that every line printed goes through syscalls.c.
import pytest
from pytest_embedded import Dut


@pytest.mark.esp32
@pytest.mark.generic
@pytest.mark.parametrize('config', ['default', 'vfs'], indirect=True)
def test_blood_libc(dut: Dut) -> None:
    dut.run_all_single_board_cases(timeout=120)


@pytest.mark.esp32
@pytest.mark.host_test
@pytest.mark.qemu
@pytest.mark.parametrize('config', ['default', 'vfs'], indirect=True)
def test_blood_libc_qemu(dut: Dut) -> None:
    for case in dut.test_menu:
        if case.type == 'normal' and any(w in case.name for w in ('system calls', 'refuse', 'errors', 'every way', 'atomics', 'locks')):
            dut._run_normal_case(case, timeout=60)
