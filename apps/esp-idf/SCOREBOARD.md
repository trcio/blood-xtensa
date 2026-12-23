<!-- Written by `esp-idf scoreboard` from the test runs' junit files. Don't edit it: run it again. -->
# ESP-IDF 5.4.2 on a bare ESP32: gcc's C against Blood

Every count is of cases that reported a verdict on the board. A column counts only cases that pass in the baseline, in the apps that column ran: "**9** of 10" means one that gcc's build passes did not pass there.

- Baseline: IDF's test apps built with its own gcc 14.2, 199 app builds.
- With clang: the same C built by Espressif's clang 22.1.4, 175 app builds. No Blood is involved.
- With Blood: the baseline build with every port below linked in place of its C file, 199 app builds.

## By component

| Component | Baseline passes | With clang | With Blood | C files in Blood | What Blood can't say yet (files) |
|---|---|---|---|---|---|
| app_trace | no board test | – | – | 0 of 4 | linker-collected record (ESP_SYSTEM_INIT_FN and kin) (1) |
| app_update | 14 | 14 | 14 | 0 of 2 | – |
| bootloader | no board test | – | – | 0 of 1 | – |
| bootloader_support | 5 | 5 | 5 | 0 of 25 | weak function (3), weak data (1) |
| bt | 3 | 3 | 3 | 0 of 43 | other named section (1), alloca or VLA (1) |
| console | 16 | 16 | 16 | 0 of 19 | variadic function defined (2), setjmp or longjmp (1) |
| cxx | 41 of 42 | **28** of 29 | 41 | – | – |
| driver | 78 of 80 | 69 | 78 | 0 of 15 | constructor function (10) |
| efuse | no board test | – | – | 0 of 8 | linker-collected record (ESP_SYSTEM_INIT_FN and kin) (1) |
| esp-tls | 3 | 3 | 3 | 0 of 5 | – |
| esp_adc | 34 of 37 | 34 | 34 | 0 of 9 | – |
| esp_app_format | 1 | 1 | 1 | 0 of 1 | linker-collected record (ESP_SYSTEM_INIT_FN and kin) (1), weak data (1) |
| esp_bootloader_format | 1 | 1 | 1 | 0 of 1 | weak data (1) |
| esp_coex | no board test | – | – | 0 of 5 | variadic function defined (1) |
| esp_common | 1 of 4 | 1 | 1 | 0 of 1 | – |
| esp_driver_cam | no board test | – | – | 0 of 2 | variadic function defined (1) |
| esp_driver_dac | 15 | **7** of 15 | 15 | 0 of 5 | – |
| esp_driver_gpio | 45 | **22** of 45 | 45 | 1 of 3: `gpio.c` | – |
| esp_driver_gptimer | 20 | **10** of 20 | 20 | 1 of 2: `gptimer.c` | – |
| esp_driver_i2c | 22 | 11 | 22 | 0 of 3 | alloca or VLA (1) |
| esp_driver_i2s | 25 | 12 | 25 | 0 of 4 | – |
| esp_driver_ledc | 46 | **23** of 46 | 46 | 0 of 1 | – |
| esp_driver_mcpwm | 68 | **34** of 68 | 68 | 0 of 8 | variadic function defined (1) |
| esp_driver_pcnt | 16 | **8** of 16 | 16 | 0 of 1 | – |
| esp_driver_rmt | 27 | **13** of 27 | 27 | 0 of 4 | – |
| esp_driver_sdio | no board test | – | – | 0 of 1 | – |
| esp_driver_sdm | 4 | **2** of 4 | 4 | 0 of 1 | – |
| esp_driver_sdmmc | no board test | – | – | 0 of 2 | – |
| esp_driver_sdspi | no board test | – | – | 0 of 3 | – |
| esp_driver_spi | 65 | 65 | 65 | 0 of 4 | – |
| esp_driver_uart | 29 | **10** of 12 | 29 | 0 of 2 | linker-collected record (ESP_SYSTEM_INIT_FN and kin) (1) |
| esp_eth | no board test | – | – | 0 of 12 | variadic function defined (1), alloca or VLA (1) |
| esp_event | no board test | – | – | 0 of 3 | – |
| esp_gdbstub | no board test | – | – | 0 of 4 | – |
| esp_hid | 8 | 8 | 8 | 0 of 3 | – |
| esp_http_client | 7 | 7 | 7 | 0 of 4 | variadic function defined (2) |
| esp_http_server | 4 | 4 | 4 | 0 of 7 | – |
| esp_https_ota | no board test | – | – | 0 of 1 | – |
| esp_https_server | no board test | – | – | 0 of 1 | – |
| esp_hw_support | 82 | **79** of 82 | 82 | 0 of 42 | RTC memory (RTC_*_ATTR) (3), weak function (1), weak data (1), constructor function (2) |
| esp_lcd | 8 | 8 | 8 | 0 of 10 | – |
| esp_local_ctrl | no board test | – | – | 0 of 4 | – |
| esp_mm | 6 of 8 | 6 | 6 | 0 of 5 | variadic function defined (1) |
| esp_netif | no board test | – | – | 0 of 9 | – |
| esp_partition | no board test | – | – | 0 of 2 | – |
| esp_phy | no board test | – | – | 0 of 6 | variadic function defined (1) |
| esp_pm | 24 | – | 24 | 0 of 3 | – |
| esp_psram | 0 of 2 | – | – | 0 of 4 | linker-collected record (ESP_SYSTEM_INIT_FN and kin) (1), weak function (1), constructor function (1) |
| esp_ringbuf | 35 | 35 | 35 | 1 of 1: `ringbuf.c` | – |
| esp_rom | no board test | – | – | 0 of 7 | – |
| esp_security | no board test | – | – | 0 of 2 | linker-collected record (ESP_SYSTEM_INIT_FN and kin) (1) |
| esp_system | 128 of 129 | **112** of 128 | 128 | 0 of 31 | linker-collected record (ESP_SYSTEM_INIT_FN and kin) (1), weak function (3), weak data (1), setjmp or longjmp (1), constructor function (2) |
| esp_timer | 191 | 191 | 191 | 0 of 6 | linker-collected record (ESP_SYSTEM_INIT_FN and kin) (2) |
| esp_vfs_console | no board test | – | – | 0 of 1 | linker-collected record (ESP_SYSTEM_INIT_FN and kin) (1) |
| esp_wifi | 7 | 7 | 7 | 1 of 9: `esp_adapter.c` | variadic function defined (1), constructor function (1) |
| espcoredump | 1 | 1 | 1 | 0 of 9 | – |
| fatfs | 159 | **127** of 159 | 159 | 0 of 8 | – |
| freertos | 339 of 340 | **338** of 339 | 339 | 0 of 25 | weak function (4) |
| hal | 1 | 1 | 1 | 0 of 45 | – |
| heap | 101 of 105 | **92** of 101 | 101 | 0 of 9 | linker-collected record (ESP_SYSTEM_INIT_FN and kin) (1), other named section (1), variadic function defined (1), alloca or VLA (2) |
| log | 2 | 2 | 2 | 0 of 12 | variadic function defined (1) |
| lwip | no board test | – | – | 0 of 12 | weak function (2) |
| mbedtls | 189 of 191 | 189 | 189 | 0 of 19 | – |
| newlib | 433 of 434 | **409** of 433 | 433 | 0 of 19 | linker-collected record (ESP_SYSTEM_INIT_FN and kin) (1), variadic function defined (1), weak data (1) |
| nvs_flash | 11 | 11 | 11 | 0 of 3 | constructor function (1) |
| nvs_sec_provider | no board test | – | – | 0 of 1 | – |
| perfmon | 3 | 3 | 3 | 0 of 3 | – |
| protocomm | 8 | **0** of 8 | 8 | 0 of 13 | – |
| pthread | 150 | 150 | 150 | 0 of 5 | – |
| rt | 20 | 20 | 20 | 0 of 2 | variadic function defined (1) |
| sdmmc | no board test | – | – | 0 of 7 | – |
| soc | no board test | – | – | 0 of 26 | – |
| spi_flash | 65 of 66 | **38** of 43 | 65 | 0 of 19 | alloca or VLA (1) |
| spiffs | 44 | 44 | 44 | 0 of 1 | – |
| tcp_transport | 10 of 11 | 10 | 10 | 0 of 5 | – |
| tools/test_apps/peripherals/i2c_wifi | 1 | 1 | 1 | – | – |
| tools/test_apps/phy/phy_multi_init_data_test | 2 | 2 | 2 | – | – |
| tools/test_apps/storage/fatfsgen | 0 of 8 | – | – | – | – |
| tools/test_apps/storage/partition_table_readonly | 6 | 6 | 6 | – | – |
| tools/test_apps/system/esp_intr_dump | 1 | 1 | 1 | – | – |
| tools/test_apps/system/gdbstub_runtime | 2 | **0** of 2 | **1** of 2 | – | – |
| tools/test_apps/system/longjmp_test | 1 | 1 | 1 | – | – |
| tools/test_apps/system/panic | 116 | 1 | 116 | – | – |
| tools/test_apps/system/ram_loadable_app | 2 | 2 | 2 | – | – |
| tools/test_apps/system/startup | 9 | 6 | 9 | – | – |
| tools/test_apps/system/test_watchpoint | 1 | 1 | 1 | – | – |
| tools/test_apps/system/unicore_bootloader | 2 of 4 | 2 | 2 | – | – |
| ulp | 9 | **8** of 9 | 9 | 0 of 4 | – |
| unity | no board test | – | – | 0 of 1 | – |
| vfs | no board test | – | – | 0 of 4 | linker-collected record (ESP_SYSTEM_INIT_FN and kin) (1), variadic function defined (1) |
| wear_levelling | 18 | 18 | 18 | – | – |
| wifi_provisioning | no board test | – | – | 0 of 11 | – |
| wpa_supplicant | no board test | – | – | 0 of 17 | – |
| xtensa | no board test | – | – | 0 of 3 | – |
| **All** | **2785 of 2819** | **2333** of 2559 | **2784** of 2785 | 4 | |

## The ports, one at a time

| Port | Stands for | Cases compared with gcc's | Different | Broken on purpose, cases that noticed |
|---|---|---|---|---|
| esp_adapter | `esp_wifi/esp_adapter.c` | 7 | 0 | 7 of 7; 0 of 7 |
| gpio | `esp_driver_gpio/gpio.c` | 45 | 0 | 1 of 22 |
| gptimer | `esp_driver_gptimer/gptimer.c` | 20 | 0 | 1 of 10; 7 of 10 |
| ringbuf | `esp_ringbuf/ringbuf.c` | 35 | 0 | 9 of 18 |

## QEMU only

IDF marks these cases for QEMU, eFuse tests among them. None is counted above.

| App | Cases that pass with gcc | Of those, with Blood |
|---|---|---|
| components.bootloader_support.test_apps.bootloader_support__default | 4 | 4 |
| components.console.test_apps.console__defaults | 16 | 16 |
| components.efuse.test_apps__default | 16 | 16 |
| components.esp_event.test_apps__default | 55 | 55 |
| components.esp_ringbuf.test_apps__default | 17 | 17 |
| components.esp_ringbuf.test_apps__ringbuf_flash | 16 | 16 |
| components.heap.test_apps.heap_tests__comprehensive_poisoning | 30 | 30 |
| components.heap.test_apps.heap_tests__light_poisoning | 31 | 31 |
| components.heap.test_apps.heap_tests__no_poisoning | 31 | 31 |
| components.pthread.test_apps.pthread_unity_tests__default | 75 | 75 |
| tools.test_apps.storage.std_filesystem__default | 1 | 1 |
| tools.test_apps.system.esp_intr_dump__default | 2 | 2 |

## Verdicts that differ from the baseline

With every port linked: 2

- `components.cxx.test_apps.general__exceptions_rtti/esp32.exceptions_rtti.call destructors for thread_local classes CXX`: fail with gcc, pass here
- `tools.test_apps.system.gdbstub_runtime__default/esp32.default.test_gdbstub_runtime_xtensa_stepping_bug`: pass with gcc, fail here

With clang: 227

- `components.cxx.test_apps.general__exceptions_rtti/esp32.exceptions_rtti.call destructors for thread_local classes CXX`: fail with gcc, pass here
- `components.cxx.test_apps.rtti__default/esp32.default.typeid on nullptr throws bad_typeid`: pass with gcc, fail here
- `components.esp_driver_dac.test_apps.dac__iram_safe/esp32.iram_safe.DAC_API_basic_logic_test`: pass with gcc, no verdict here
- `components.esp_driver_dac.test_apps.dac__iram_safe/esp32.iram_safe.DAC_IRAM_safe_test`: pass with gcc, no verdict here
- `components.esp_driver_dac.test_apps.dac__iram_safe/esp32.iram_safe.DAC_continuous_mode_concurrency_test`: pass with gcc, no verdict here
- `components.esp_driver_dac.test_apps.dac__iram_safe/esp32.iram_safe.DAC_cosine_wave_test`: pass with gcc, no verdict here
- `components.esp_driver_dac.test_apps.dac__iram_safe/esp32.iram_safe.DAC_dma_convert_frequency_test`: pass with gcc, no verdict here
- `components.esp_driver_dac.test_apps.dac__iram_safe/esp32.iram_safe.DAC_dma_write_test`: pass with gcc, no verdict here
- `components.esp_driver_dac.test_apps.dac__iram_safe/esp32.iram_safe.DAC_memory_leak_test`: pass with gcc, no verdict here
- `components.esp_driver_dac.test_apps.dac__iram_safe/esp32.iram_safe.DAC_set_voltage_test`: pass with gcc, no verdict here
- `components.esp_driver_gpio.test_apps.gpio__iram_safe/esp32.iram_safe.GPIO_both_rising_and_falling_edge_interrupt_test`: pass with gcc, no verdict here
- `components.esp_driver_gpio.test_apps.gpio__iram_safe/esp32.iram_safe.GPIO_config_parameters_test`: pass with gcc, no verdict here
- `components.esp_driver_gpio.test_apps.gpio__iram_safe/esp32.iram_safe.GPIO_crosscore_interrupt_test`: pass with gcc, no verdict here
- `components.esp_driver_gpio.test_apps.gpio__iram_safe/esp32.iram_safe.GPIO_deep_sleep_output_hold_test`: pass with gcc, no verdict here
- `components.esp_driver_gpio.test_apps.gpio__iram_safe/esp32.iram_safe.GPIO_enable_and_disable_interrupt_test`: pass with gcc, no verdict here
- `components.esp_driver_gpio.test_apps.gpio__iram_safe/esp32.iram_safe.GPIO_falling_edge_interrupt_test`: pass with gcc, no verdict here
- `components.esp_driver_gpio.test_apps.gpio__iram_safe/esp32.iram_safe.GPIO_get_level_from_fixed_voltage_test`: pass with gcc, no verdict here
- `components.esp_driver_gpio.test_apps.gpio__iram_safe/esp32.iram_safe.GPIO_input_high_level_trigger_cut_the_interrupt_source_exit_interrupt_test`: pass with gcc, no verdict here
- `components.esp_driver_gpio.test_apps.gpio__iram_safe/esp32.iram_safe.GPIO_interrupt_on_other_CPUs_test`: pass with gcc, no verdict here
- `components.esp_driver_gpio.test_apps.gpio__iram_safe/esp32.iram_safe.GPIO_io_pull_up/down_function`: pass with gcc, no verdict here
- `components.esp_driver_gpio.test_apps.gpio__iram_safe/esp32.iram_safe.GPIO_iram_interrupt_safe_test`: pass with gcc, no verdict here
- `components.esp_driver_gpio.test_apps.gpio__iram_safe/esp32.iram_safe.GPIO_isr_responses_to_correct_gpios_test`: pass with gcc, no verdict here
- `components.esp_driver_gpio.test_apps.gpio__iram_safe/esp32.iram_safe.GPIO_low_level_interrupt_test`: pass with gcc, no verdict here
- `components.esp_driver_gpio.test_apps.gpio__iram_safe/esp32.iram_safe.GPIO_mode_test`: pass with gcc, no verdict here
- `components.esp_driver_gpio.test_apps.gpio__iram_safe/esp32.iram_safe.GPIO_multi-level_trigger_cut_the_interrupt_source_exit_interrupt_test`: pass with gcc, no verdict here
- `components.esp_driver_gpio.test_apps.gpio__iram_safe/esp32.iram_safe.GPIO_repeatedly_call_service_and_isr_has_no_memory_leak_test`: pass with gcc, no verdict here
- `components.esp_driver_gpio.test_apps.gpio__iram_safe/esp32.iram_safe.GPIO_rising_edge_interrupt_test`: pass with gcc, no verdict here
- `components.esp_driver_gpio.test_apps.gpio__iram_safe/esp32.iram_safe.GPIO_set_output_level_get_input_level_test`: pass with gcc, no verdict here
- `components.esp_driver_gpio.test_apps.gpio__iram_safe/esp32.iram_safe.RTCIO_deep_sleep_output_hold_test`: pass with gcc, no verdict here
- `components.esp_driver_gpio.test_apps.gpio__iram_safe/esp32.iram_safe.RTCIO_input/output_test`: pass with gcc, no verdict here
- `components.esp_driver_gpio.test_apps.gpio__iram_safe/esp32.iram_safe.RTCIO_output_OD_test`: pass with gcc, no verdict here
- `components.esp_driver_gpio.test_apps.gpio__iram_safe/esp32.iram_safe.RTCIO_output_hold_test`: pass with gcc, no verdict here
- `components.esp_driver_gpio.test_apps.gpio__iram_safe/esp32.iram_safe.RTCIO_pullup/pulldown_test`: pass with gcc, no verdict here
- `components.esp_driver_gptimer.test_apps.gptimer__iram_safe/esp32.iram_safe.gptimer works with cache disabled`: pass with gcc, no verdict here
- `components.esp_driver_gptimer.test_apps.gptimer__iram_safe/esp32.iram_safe.gptimer_auto_reload_on_alarm`: pass with gcc, no verdict here
- `components.esp_driver_gptimer.test_apps.gptimer__iram_safe/esp32.iram_safe.gptimer_count_down_reload`: pass with gcc, no verdict here
- `components.esp_driver_gptimer.test_apps.gptimer__iram_safe/esp32.iram_safe.gptimer_one_shot_alarm`: pass with gcc, no verdict here
- `components.esp_driver_gptimer.test_apps.gptimer__iram_safe/esp32.iram_safe.gptimer_overflow`: pass with gcc, no verdict here
- `components.esp_driver_gptimer.test_apps.gptimer__iram_safe/esp32.iram_safe.gptimer_set_get_raw_count`: pass with gcc, no verdict here
- `components.esp_driver_gptimer.test_apps.gptimer__iram_safe/esp32.iram_safe.gptimer_stop_on_alarm`: pass with gcc, no verdict here
- `components.esp_driver_gptimer.test_apps.gptimer__iram_safe/esp32.iram_safe.gptimer_trig_alarm_with_old_count`: pass with gcc, no verdict here
- `components.esp_driver_gptimer.test_apps.gptimer__iram_safe/esp32.iram_safe.gptimer_update_alarm_dynamically`: pass with gcc, no verdict here
- `components.esp_driver_gptimer.test_apps.gptimer__iram_safe/esp32.iram_safe.gptimer_wallclock_with_various_clock_sources`: pass with gcc, no verdict here
- `components.esp_driver_ledc.test_apps.ledc__iram_safe/esp32.iram_safe.LEDC channel config basic parameter test`: pass with gcc, no verdict here
- `components.esp_driver_ledc.test_apps.ledc__iram_safe/esp32.iram_safe.LEDC channel config wrong channel`: pass with gcc, no verdict here
- `components.esp_driver_ledc.test_apps.ledc__iram_safe/esp32.iram_safe.LEDC channel config wrong gpio`: pass with gcc, no verdict here
- `components.esp_driver_ledc.test_apps.ledc__iram_safe/esp32.iram_safe.LEDC channel config wrong interrupt type`: pass with gcc, no verdict here
- `components.esp_driver_ledc.test_apps.ledc__iram_safe/esp32.iram_safe.LEDC channel config wrong speed`: pass with gcc, no verdict here
- `components.esp_driver_ledc.test_apps.ledc__iram_safe/esp32.iram_safe.LEDC continue work after software reset`: pass with gcc, no verdict here
- `components.esp_driver_ledc.test_apps.ledc__iram_safe/esp32.iram_safe.LEDC fade with step`: pass with gcc, no verdict here
- `components.esp_driver_ledc.test_apps.ledc__iram_safe/esp32.iram_safe.LEDC fade with time`: pass with gcc, no verdict here
- `components.esp_driver_ledc.test_apps.ledc__iram_safe/esp32.iram_safe.LEDC fast switching duty with fade_no_wait`: pass with gcc, no verdict here
- `components.esp_driver_ledc.test_apps.ledc__iram_safe/esp32.iram_safe.LEDC fast switching duty with fade_wait_done`: pass with gcc, no verdict here
- `components.esp_driver_ledc.test_apps.ledc__iram_safe/esp32.iram_safe.LEDC iterate over all channel and timer configs`: pass with gcc, no verdict here
- `components.esp_driver_ledc.test_apps.ledc__iram_safe/esp32.iram_safe.LEDC memory leak test`: pass with gcc, no verdict here
- `components.esp_driver_ledc.test_apps.ledc__iram_safe/esp32.iram_safe.LEDC output idle level test`: pass with gcc, no verdict here
- `components.esp_driver_ledc.test_apps.ledc__iram_safe/esp32.iram_safe.LEDC set and get duty`: pass with gcc, no verdict here
- `components.esp_driver_ledc.test_apps.ledc__iram_safe/esp32.iram_safe.LEDC set and get frequency`: pass with gcc, no verdict here
- `components.esp_driver_ledc.test_apps.ledc__iram_safe/esp32.iram_safe.LEDC timer config basic parameter test`: pass with gcc, no verdict here
- `components.esp_driver_ledc.test_apps.ledc__iram_safe/esp32.iram_safe.LEDC timer config wrong speed mode`: pass with gcc, no verdict here
- `components.esp_driver_ledc.test_apps.ledc__iram_safe/esp32.iram_safe.LEDC timer config wrong timer`: pass with gcc, no verdict here
- `components.esp_driver_ledc.test_apps.ledc__iram_safe/esp32.iram_safe.LEDC timer pause and resume`: pass with gcc, no verdict here
- `components.esp_driver_ledc.test_apps.ledc__iram_safe/esp32.iram_safe.LEDC timer select specific clock source`: pass with gcc, no verdict here
- `components.esp_driver_ledc.test_apps.ledc__iram_safe/esp32.iram_safe.LEDC wrong duty resolution`: pass with gcc, no verdict here
- `components.esp_driver_ledc.test_apps.ledc__iram_safe/esp32.iram_safe.LEDC wrong timer`: pass with gcc, no verdict here
- `components.esp_driver_ledc.test_apps.ledc__iram_safe/esp32.iram_safe.ledc can output after light sleep (LEDC power domain xpd)`: pass with gcc, no verdict here
- `components.esp_driver_mcpwm.test_apps.mcpwm__iram_safe/esp32.iram_safe.mcpwm_capture_ext_gpio`: pass with gcc, no verdict here
- `components.esp_driver_mcpwm.test_apps.mcpwm__iram_safe/esp32.iram_safe.mcpwm_capture_install_uninstall`: pass with gcc, no verdict here
- `components.esp_driver_mcpwm.test_apps.mcpwm__iram_safe/esp32.iram_safe.mcpwm_capture_iram_safe`: pass with gcc, no verdict here
- `components.esp_driver_mcpwm.test_apps.mcpwm__iram_safe/esp32.iram_safe.mcpwm_capture_software_catch`: pass with gcc, no verdict here
- `components.esp_driver_mcpwm.test_apps.mcpwm__iram_safe/esp32.iram_safe.mcpwm_capture_timer_sync_phase_lock`: pass with gcc, no verdict here
- `components.esp_driver_mcpwm.test_apps.mcpwm__iram_safe/esp32.iram_safe.mcpwm_comparator_event_callback`: pass with gcc, no verdict here
- `components.esp_driver_mcpwm.test_apps.mcpwm__iram_safe/esp32.iram_safe.mcpwm_comparator_install_uninstall`: pass with gcc, no verdict here
- `components.esp_driver_mcpwm.test_apps.mcpwm__iram_safe/esp32.iram_safe.mcpwm_comparator_iram_safe`: pass with gcc, no verdict here
- `components.esp_driver_mcpwm.test_apps.mcpwm__iram_safe/esp32.iram_safe.mcpwm_duty_empty_full`: pass with gcc, no verdict here
- `components.esp_driver_mcpwm.test_apps.mcpwm__iram_safe/esp32.iram_safe.mcpwm_fault_install_uninstall`: pass with gcc, no verdict here
- `components.esp_driver_mcpwm.test_apps.mcpwm__iram_safe/esp32.iram_safe.mcpwm_force_level_and_dead_time`: pass with gcc, no verdict here
- `components.esp_driver_mcpwm.test_apps.mcpwm__iram_safe/esp32.iram_safe.mcpwm_generator_action_on_compare_event`: pass with gcc, no verdict here
- `components.esp_driver_mcpwm.test_apps.mcpwm__iram_safe/esp32.iram_safe.mcpwm_generator_action_on_fault_trigger_event`: pass with gcc, no verdict here
- `components.esp_driver_mcpwm.test_apps.mcpwm__iram_safe/esp32.iram_safe.mcpwm_generator_action_on_gpio_sync_trigger_event`: pass with gcc, no verdict here
- `components.esp_driver_mcpwm.test_apps.mcpwm__iram_safe/esp32.iram_safe.mcpwm_generator_action_on_soft_sync_trigger_event`: pass with gcc, no verdict here
- `components.esp_driver_mcpwm.test_apps.mcpwm__iram_safe/esp32.iram_safe.mcpwm_generator_action_on_timer_event`: pass with gcc, no verdict here
- `components.esp_driver_mcpwm.test_apps.mcpwm__iram_safe/esp32.iram_safe.mcpwm_generator_action_on_timer_sync_trigger_event`: pass with gcc, no verdict here
- `components.esp_driver_mcpwm.test_apps.mcpwm__iram_safe/esp32.iram_safe.mcpwm_generator_deadtime_classical_configuration`: pass with gcc, no verdict here
- `components.esp_driver_mcpwm.test_apps.mcpwm__iram_safe/esp32.iram_safe.mcpwm_generator_force_level_hold_on`: pass with gcc, no verdict here
- `components.esp_driver_mcpwm.test_apps.mcpwm__iram_safe/esp32.iram_safe.mcpwm_generator_force_level_recovery`: pass with gcc, no verdict here
- `components.esp_driver_mcpwm.test_apps.mcpwm__iram_safe/esp32.iram_safe.mcpwm_generator_install_uninstall`: pass with gcc, no verdict here
- `components.esp_driver_mcpwm.test_apps.mcpwm__iram_safe/esp32.iram_safe.mcpwm_gpio_fault_event_callbacks`: pass with gcc, no verdict here
- `components.esp_driver_mcpwm.test_apps.mcpwm__iram_safe/esp32.iram_safe.mcpwm_gpio_sync_timer_phase_lock`: pass with gcc, no verdict here
- `components.esp_driver_mcpwm.test_apps.mcpwm__iram_safe/esp32.iram_safe.mcpwm_group_set_prescale_dynamically`: pass with gcc, no verdict here
- `components.esp_driver_mcpwm.test_apps.mcpwm__iram_safe/esp32.iram_safe.mcpwm_operator_brake_on_gpio_fault`: pass with gcc, no verdict here
- `components.esp_driver_mcpwm.test_apps.mcpwm__iram_safe/esp32.iram_safe.mcpwm_operator_brake_on_soft_fault`: pass with gcc, no verdict here
- `components.esp_driver_mcpwm.test_apps.mcpwm__iram_safe/esp32.iram_safe.mcpwm_operator_carrier`: pass with gcc, no verdict here
- `components.esp_driver_mcpwm.test_apps.mcpwm__iram_safe/esp32.iram_safe.mcpwm_operator_install_uninstall`: pass with gcc, no verdict here
- `components.esp_driver_mcpwm.test_apps.mcpwm__iram_safe/esp32.iram_safe.mcpwm_set_interrupt_priority`: pass with gcc, no verdict here
- `components.esp_driver_mcpwm.test_apps.mcpwm__iram_safe/esp32.iram_safe.mcpwm_soft_sync_timer_phase_lock`: pass with gcc, no verdict here
- `components.esp_driver_mcpwm.test_apps.mcpwm__iram_safe/esp32.iram_safe.mcpwm_sync_source_install_uninstall`: pass with gcc, no verdict here
- `components.esp_driver_mcpwm.test_apps.mcpwm__iram_safe/esp32.iram_safe.mcpwm_timer_event_callbacks`: pass with gcc, no verdict here
- `components.esp_driver_mcpwm.test_apps.mcpwm__iram_safe/esp32.iram_safe.mcpwm_timer_start_stop`: pass with gcc, no verdict here
- `components.esp_driver_mcpwm.test_apps.mcpwm__iram_safe/esp32.iram_safe.mcpwm_timer_sync_timer_phase_lock`: pass with gcc, no verdict here
- `components.esp_driver_pcnt.test_apps.pulse_cnt__iram_safe/esp32.iram_safe.pcnt overflow accumulation`: pass with gcc, no verdict here
- `components.esp_driver_pcnt.test_apps.pulse_cnt__iram_safe/esp32.iram_safe.pcnt_channel_install_uninstall`: pass with gcc, no verdict here
- `components.esp_driver_pcnt.test_apps.pulse_cnt__iram_safe/esp32.iram_safe.pcnt_iram_interrupt_safe`: pass with gcc, no verdict here
- `components.esp_driver_pcnt.test_apps.pulse_cnt__iram_safe/esp32.iram_safe.pcnt_multiple_units_pulse_count`: pass with gcc, no verdict here
- `components.esp_driver_pcnt.test_apps.pulse_cnt__iram_safe/esp32.iram_safe.pcnt_quadrature_decode_event`: pass with gcc, no verdict here
- `components.esp_driver_pcnt.test_apps.pulse_cnt__iram_safe/esp32.iram_safe.pcnt_unit_install_uninstall`: pass with gcc, no verdict here
- `components.esp_driver_pcnt.test_apps.pulse_cnt__iram_safe/esp32.iram_safe.pcnt_virtual_io`: pass with gcc, no verdict here
- `components.esp_driver_pcnt.test_apps.pulse_cnt__iram_safe/esp32.iram_safe.pcnt_zero_cross_mode`: pass with gcc, no verdict here
- `components.esp_driver_rmt.test_apps.rmt__iram_safe/esp32.iram_safe.RMT interrupt priority`: pass with gcc, no verdict here
- `components.esp_driver_rmt.test_apps.rmt__iram_safe/esp32.iram_safe.rmt bytes encoder`: pass with gcc, no verdict here
- `components.esp_driver_rmt.test_apps.rmt__iram_safe/esp32.iram_safe.rmt channel install &amp;amp; uninstall`: pass with gcc, no verdict here
- `components.esp_driver_rmt.test_apps.rmt__iram_safe/esp32.iram_safe.rmt infinite loop transaction`: pass with gcc, no verdict here
- `components.esp_driver_rmt.test_apps.rmt__iram_safe/esp32.iram_safe.rmt multiple channels transaction`: pass with gcc, no verdict here
- `components.esp_driver_rmt.test_apps.rmt__iram_safe/esp32.iram_safe.rmt ping-pong transaction`: pass with gcc, no verdict here
- `components.esp_driver_rmt.test_apps.rmt__iram_safe/esp32.iram_safe.rmt rx filter functionality`: pass with gcc, no verdict here
- `components.esp_driver_rmt.test_apps.rmt__iram_safe/esp32.iram_safe.rmt rx iram safe`: pass with gcc, no verdict here
- `components.esp_driver_rmt.test_apps.rmt__iram_safe/esp32.iram_safe.rmt rx nec with carrier`: pass with gcc, no verdict here
- `components.esp_driver_rmt.test_apps.rmt__iram_safe/esp32.iram_safe.rmt single transaction`: pass with gcc, no verdict here
- `components.esp_driver_rmt.test_apps.rmt__iram_safe/esp32.iram_safe.rmt trans_done event callback`: pass with gcc, no verdict here
- `components.esp_driver_rmt.test_apps.rmt__iram_safe/esp32.iram_safe.rmt tx gpio switch test`: pass with gcc, no verdict here
- `components.esp_driver_rmt.test_apps.rmt__iram_safe/esp32.iram_safe.rmt tx iram safe`: pass with gcc, no verdict here
- `components.esp_driver_rmt.test_apps.rmt__iram_safe/esp32.iram_safe.rmt tx nec with carrier`: pass with gcc, no verdict here
- `components.esp_driver_sdm.test_apps.sigma_delta__iram_safe/esp32.iram_safe.sdm_channel_install_uninstall`: pass with gcc, no verdict here
- `components.esp_driver_sdm.test_apps.sigma_delta__iram_safe/esp32.iram_safe.sdm_channel_set_pulse_density`: pass with gcc, no verdict here
- `components.esp_driver_uart.test_apps.uart_vfs__default/esp32.default.Can use termios for UART`: pass with gcc, fail here
- `components.esp_driver_uart.test_apps.uart_vfs__iram/esp32.iram.Can use termios for UART`: pass with gcc, fail here
- `components.esp_hw_support.test_apps.esp_hw_support_unity_tests__default/esp32.default.floating point division performance`: pass with gcc, fail here
- `components.esp_hw_support.test_apps.esp_hw_support_unity_tests__release/esp32.release.floating point division performance`: pass with gcc, fail here
- `components.esp_hw_support.test_apps.esp_hw_support_unity_tests__single_core_esp32/esp32.single_core_esp32.floating point division performance`: pass with gcc, fail here
- `components.esp_system.test_apps.esp_system_unity_tests__default/esp32.default.reset reason ESP_RST_PANIC after exception`: pass with gcc, fail here
- `components.esp_system.test_apps.esp_system_unity_tests__pd_vddsdio/esp32.pd_vddsdio.Test blocking IPC function call`: pass with gcc, no verdict here
- `components.esp_system.test_apps.esp_system_unity_tests__pd_vddsdio/esp32.pd_vddsdio.Test ipc call nonblocking`: pass with gcc, no verdict here
- `components.esp_system.test_apps.esp_system_unity_tests__pd_vddsdio/esp32.pd_vddsdio.Test ipc call nonblocking when FreeRTOS Scheduler is suspended`: pass with gcc, no verdict here
- `components.esp_system.test_apps.esp_system_unity_tests__pd_vddsdio/esp32.pd_vddsdio.Test ipc_isr blocking IPC function calls a ASM function`: pass with gcc, no verdict here
- `components.esp_system.test_apps.esp_system_unity_tests__pd_vddsdio/esp32.pd_vddsdio.Test ipc_isr blocking IPC function calls get_cycle_count_other_cpu`: pass with gcc, no verdict here
- `components.esp_system.test_apps.esp_system_unity_tests__pd_vddsdio/esp32.pd_vddsdio.Test ipc_isr blocking IPC function calls get_other_core_id`: pass with gcc, no verdict here
- `components.esp_system.test_apps.esp_system_unity_tests__pd_vddsdio/esp32.pd_vddsdio.Test ipc_isr exception in asm func leads to StoreProhibited not to Unhandled debug exception`: pass with gcc, no verdict here
- `components.esp_system.test_apps.esp_system_unity_tests__pd_vddsdio/esp32.pd_vddsdio.Test ipc_isr two tasks use IPC function calls`: pass with gcc, no verdict here
- `components.esp_system.test_apps.esp_system_unity_tests__pd_vddsdio/esp32.pd_vddsdio.Test ipc_task can not wake up blocking task early`: pass with gcc, no verdict here
- `components.esp_system.test_apps.esp_system_unity_tests__pd_vddsdio/esp32.pd_vddsdio.Test ipc_task works with the priority of the caller's task`: pass with gcc, no verdict here
- `components.esp_system.test_apps.esp_system_unity_tests__pd_vddsdio/esp32.pd_vddsdio.Test multiple ipc_calls`: pass with gcc, no verdict here
- `components.esp_system.test_apps.esp_system_unity_tests__pd_vddsdio/esp32.pd_vddsdio.enter deep sleep on APP CPU and wake up using timer`: pass with gcc, no verdict here
- `components.esp_system.test_apps.esp_system_unity_tests__pd_vddsdio/esp32.pd_vddsdio.reset reason ESP_RST_PANIC after exception`: pass with gcc, fail here
- `components.esp_system.test_apps.esp_system_unity_tests__pd_vddsdio/esp32.pd_vddsdio.reset reason ESP_RST_SW after restart from APP CPU`: pass with gcc, no verdict here
- `components.esp_system.test_apps.esp_system_unity_tests__single_core_esp32/esp32.single_core_esp32.reset reason ESP_RST_PANIC after exception`: pass with gcc, fail here
- `components.fatfs.test_apps.flash_wl__auto_fsync/esp32.auto_fsync.(WL) can opendir root directory of FS`: pass with gcc, fail here
- `components.fatfs.test_apps.flash_wl__auto_fsync/esp32.auto_fsync.(WL) readdir, stat work as expected`: pass with gcc, fail here
- `components.fatfs.test_apps.flash_wl__default/esp32.default.(WL) can opendir root directory of FS`: pass with gcc, fail here
- `components.fatfs.test_apps.flash_wl__default/esp32.default.(WL) readdir, stat work as expected`: pass with gcc, fail here
- `components.fatfs.test_apps.flash_wl__fastseek/esp32.fastseek.(WL) can opendir root directory of FS`: pass with gcc, fail here
- `components.fatfs.test_apps.flash_wl__fastseek/esp32.fastseek.(WL) readdir, stat work as expected`: pass with gcc, fail here
- `components.fatfs.test_apps.flash_wl__no_dyn_buffers/esp32.no_dyn_buffers.(WL) can opendir root directory of FS`: pass with gcc, fail here
- `components.fatfs.test_apps.flash_wl__no_dyn_buffers/esp32.no_dyn_buffers.(WL) readdir, stat work as expected`: pass with gcc, fail here
- `components.fatfs.test_apps.flash_wl__release/esp32.release.(WL) can create and open file with O_CREAT flag`: pass with gcc, no verdict here
- `components.fatfs.test_apps.flash_wl__release/esp32.release.(WL) can create and remove directories`: pass with gcc, skip here
- `components.fatfs.test_apps.flash_wl__release/esp32.release.(WL) can create and write file`: pass with gcc, no verdict here
- `components.fatfs.test_apps.flash_wl__release/esp32.release.(WL) can esp_vfs_fat_create_contiguous_file`: pass with gcc, no verdict here
- `components.fatfs.test_apps.flash_wl__release/esp32.release.(WL) can format partition`: pass with gcc, no verdict here
- `components.fatfs.test_apps.flash_wl__release/esp32.release.(WL) can format partition with config`: pass with gcc, no verdict here
- `components.fatfs.test_apps.flash_wl__release/esp32.release.(WL) can format small partition and read-write data`: pass with gcc, no verdict here
- `components.fatfs.test_apps.flash_wl__release/esp32.release.(WL) can format specified FAT when more are mounted`: pass with gcc, no verdict here
- `components.fatfs.test_apps.flash_wl__release/esp32.release.(WL) can format when the FAT is mounted already`: pass with gcc, no verdict here
- `components.fatfs.test_apps.flash_wl__release/esp32.release.(WL) can format when the FAT is mounted already with config`: pass with gcc, no verdict here
- `components.fatfs.test_apps.flash_wl__release/esp32.release.(WL) can ftruncate`: pass with gcc, no verdict here
- `components.fatfs.test_apps.flash_wl__release/esp32.release.(WL) can lseek`: pass with gcc, no verdict here
- `components.fatfs.test_apps.flash_wl__release/esp32.release.(WL) can open maximum number of files`: pass with gcc, no verdict here
- `components.fatfs.test_apps.flash_wl__release/esp32.release.(WL) can read file`: pass with gcc, no verdict here
- `components.fatfs.test_apps.flash_wl__release/esp32.release.(WL) can read file with pread`: pass with gcc, no verdict here
- `components.fatfs.test_apps.flash_wl__release/esp32.release.(WL) can truncate`: pass with gcc, no verdict here
- `components.fatfs.test_apps.flash_wl__release/esp32.release.(WL) link copies a file, rename moves a file`: pass with gcc, skip here
- `components.fatfs.test_apps.flash_wl__release/esp32.release.(WL) overwrite and append file`: pass with gcc, no verdict here
- `components.fatfs.test_apps.flash_wl__release/esp32.release.(WL) pwrite() works well`: pass with gcc, no verdict here
- `components.fatfs.test_apps.flash_wl__release/esp32.release.(WL) readdir, stat work as expected`: pass with gcc, fail here
- `components.fatfs.test_apps.flash_wl__release/esp32.release.(WL) stat returns correct mtime if DST is enabled`: pass with gcc, no verdict here
- `components.fatfs.test_apps.flash_wl__release/esp32.release.(WL) stat returns correct values`: pass with gcc, no verdict here
- `components.fatfs.test_apps.flash_wl__release/esp32.release.(WL) unlink removes a file`: pass with gcc, skip here
- `components.fatfs.test_apps.flash_wl__release/esp32.release.(WL) utime sets modification time`: pass with gcc, no verdict here
- `components.freertos.test_apps.freertos__freertos_options/esp32.freertos_options.FPU: Usage in level 1 ISR`: pass with gcc, fail here
- `components.heap.test_apps.heap_tests__comprehensive_poisoning/esp32.comprehensive_poisoning.heap walker`: pass with gcc, fail here
- `components.heap.test_apps.heap_tests__comprehensive_poisoning/esp32.comprehensive_poisoning.malloc(0) should return a NULL pointer`: pass with gcc, fail here
- `components.heap.test_apps.heap_tests__comprehensive_poisoning/esp32.comprehensive_poisoning.malloc/calloc(0) should not call failure callback`: pass with gcc, fail here
- `components.heap.test_apps.heap_tests__light_poisoning/esp32.light_poisoning.heap walker`: pass with gcc, fail here
- `components.heap.test_apps.heap_tests__light_poisoning/esp32.light_poisoning.malloc(0) should return a NULL pointer`: pass with gcc, fail here
- `components.heap.test_apps.heap_tests__light_poisoning/esp32.light_poisoning.malloc/calloc(0) should not call failure callback`: pass with gcc, fail here
- `components.heap.test_apps.heap_tests__no_poisoning/esp32.no_poisoning.heap walker`: pass with gcc, fail here
- `components.heap.test_apps.heap_tests__no_poisoning/esp32.no_poisoning.malloc(0) should return a NULL pointer`: pass with gcc, fail here
- `components.heap.test_apps.heap_tests__no_poisoning/esp32.no_poisoning.malloc/calloc(0) should not call failure callback`: pass with gcc, fail here
- `components.newlib.test_apps.newlib__default/esp32.default.stdatomic - test_complex_double_add`: pass with gcc, fail here
- `components.newlib.test_apps.newlib__default/esp32.default.stdatomic - test_complex_double_sub`: pass with gcc, fail here
- `components.newlib.test_apps.newlib__default/esp32.default.stdatomic - test_complex_float_add`: pass with gcc, fail here
- `components.newlib.test_apps.newlib__default/esp32.default.stdatomic - test_complex_float_sub`: pass with gcc, fail here
- `components.newlib.test_apps.newlib__default/esp32.default.stdatomic - test_complex_long_double_add`: pass with gcc, fail here
- `components.newlib.test_apps.newlib__default/esp32.default.stdatomic - test_complex_long_double_sub`: pass with gcc, fail here
- `components.newlib.test_apps.newlib__options/esp32.options.stdatomic - test_complex_double_add`: pass with gcc, fail here
- `components.newlib.test_apps.newlib__options/esp32.options.stdatomic - test_complex_double_sub`: pass with gcc, fail here
- `components.newlib.test_apps.newlib__options/esp32.options.stdatomic - test_complex_float_add`: pass with gcc, fail here
- `components.newlib.test_apps.newlib__options/esp32.options.stdatomic - test_complex_float_sub`: pass with gcc, fail here
- `components.newlib.test_apps.newlib__options/esp32.options.stdatomic - test_complex_long_double_add`: pass with gcc, fail here
- `components.newlib.test_apps.newlib__options/esp32.options.stdatomic - test_complex_long_double_sub`: pass with gcc, fail here
- `components.newlib.test_apps.newlib__release_esp32/esp32.release_esp32.stdatomic - test_complex_double_add`: pass with gcc, fail here
- `components.newlib.test_apps.newlib__release_esp32/esp32.release_esp32.stdatomic - test_complex_double_sub`: pass with gcc, fail here
- `components.newlib.test_apps.newlib__release_esp32/esp32.release_esp32.stdatomic - test_complex_float_add`: pass with gcc, fail here
- `components.newlib.test_apps.newlib__release_esp32/esp32.release_esp32.stdatomic - test_complex_float_sub`: pass with gcc, fail here
- `components.newlib.test_apps.newlib__release_esp32/esp32.release_esp32.stdatomic - test_complex_long_double_add`: pass with gcc, fail here
- `components.newlib.test_apps.newlib__release_esp32/esp32.release_esp32.stdatomic - test_complex_long_double_sub`: pass with gcc, fail here
- `components.newlib.test_apps.newlib__single_core_esp32/esp32.single_core_esp32.stdatomic - test_complex_double_add`: pass with gcc, fail here
- `components.newlib.test_apps.newlib__single_core_esp32/esp32.single_core_esp32.stdatomic - test_complex_double_sub`: pass with gcc, fail here
- `components.newlib.test_apps.newlib__single_core_esp32/esp32.single_core_esp32.stdatomic - test_complex_float_add`: pass with gcc, fail here
- `components.newlib.test_apps.newlib__single_core_esp32/esp32.single_core_esp32.stdatomic - test_complex_float_sub`: pass with gcc, fail here
- `components.newlib.test_apps.newlib__single_core_esp32/esp32.single_core_esp32.stdatomic - test_complex_long_double_add`: pass with gcc, fail here
- `components.newlib.test_apps.newlib__single_core_esp32/esp32.single_core_esp32.stdatomic - test_complex_long_double_sub`: pass with gcc, fail here
- `components.protocomm.test_apps__default/esp32.default.leak test`: pass with gcc, fail here
- `components.protocomm.test_apps__default/esp32.default.security 0 basic test`: pass with gcc, fail here
- `components.protocomm.test_apps__default/esp32.default.security 1 basic test`: pass with gcc, fail here
- `components.protocomm.test_apps__default/esp32.default.security 1 insecure client test`: pass with gcc, fail here
- `components.protocomm.test_apps__default/esp32.default.security 1 no encryption test`: pass with gcc, fail here
- `components.protocomm.test_apps__default/esp32.default.security 1 session overflow test`: pass with gcc, fail here
- `components.protocomm.test_apps__default/esp32.default.security 1 weak session test`: pass with gcc, fail here
- `components.protocomm.test_apps__default/esp32.default.security 1 wrong pop test`: pass with gcc, fail here
- `components.spi_flash.test_apps.flash_mmap__release/esp32.release.Can mmap unordered pages into contiguous memory`: pass with gcc, fail here
- `components.spi_flash.test_apps.mspi_test__special/esp32.special.Test esp_flash_write`: pass with gcc, no verdict here
- `components.spi_flash.test_apps.mspi_test__special/esp32.special.Test flash write large RAM buffer`: pass with gcc, no verdict here
- `components.spi_flash.test_apps.mspi_test__special/esp32.special.Test flash write large const buffer`: pass with gcc, no verdict here
- `components.spi_flash.test_apps.mspi_test__special/esp32.special.Test spi_flash_read`: pass with gcc, no verdict here
- `components.ulp.test_apps.ulp_fsm__default/esp32.default.ULP FSM interrupt signal can be handled via ISRs on the main core`: pass with gcc, fail here
- `tools.test_apps.system.gdbstub_runtime__default/esp32.default.test_gdbstub_runtime`: pass with gcc, fail here
- `tools.test_apps.system.gdbstub_runtime__default/esp32.default.test_gdbstub_runtime_xtensa_stepping_bug`: pass with gcc, fail here

## Cases that come and go

The apps where the two builds disagreed, run again several times each, half of `gdbstub_runtime`'s runs on a busy host.

| Case | Passes with gcc | Passes with Blood |
|---|---|---|
| `components.cxx.test_apps.general__exceptions_rtti/esp32.exceptions_rtti.call destructors for thread_local classes CXX` | 5 of 5 | 4 of 5 |
| `tools.test_apps.system.gdbstub_runtime__default/esp32.default.test_gdbstub_runtime_xtensa_stepping_bug` | 2 of 10 | 2 of 10 |
| `tools.test_apps.system.gdbstub_runtime__default/esp32.default.test_gdbstub_runtime` | 10 of 10 | 9 of 10 |

## Cases the baseline itself fails: 31

These are not in any denominator.

- `components.cxx.test_apps.general__exceptions_rtti/esp32.exceptions_rtti.call destructors for thread_local classes CXX`
- `components.driver.test_apps.i2s_test_apps.legacy_i2s_adc_dac__release/esp32.release.ADC_DMA_read`
- `components.driver.test_apps.i2s_test_apps.legacy_i2s_adc_dac__release/esp32.release.DAC_DMA_output`
- `components.esp_common.test_apps.esp_common__psram/esp32.psram.test_esp_attr_psram`
- `components.esp_common.test_apps.esp_common__psram_noinit/esp32.psram_noinit.test_esp_attr_psram_noinit`
- `components.esp_common.test_apps.esp_common__psram_noinit/esp32.psram_noinit.test_esp_attr_psram_noinit_multiple_stages`
- `components.esp_mm.test_apps.mm__psram_release_esp32/esp32.psram_release_esp32.test_cache_psram`
- `components.esp_mm.test_apps.mm__psram_release_esp32/esp32.psram_release_esp32.test_mmap_psram`
- `components.esp_psram.test_apps.psram__esp32_2t/esp32.esp32_2t.test_psram_esp32`
- `components.esp_psram.test_apps.psram__esp32_release/esp32.esp32_release.test_psram_esp32`
- `components.esp_system.test_apps.esp_system_unity_tests__psram/esp32.psram.test_esp_system`
- `components.freertos.test_apps.freertos__psram/esp32.psram.test_freertos`
- `components.heap.test_apps.heap_tests__heap_trace/esp32.heap_trace.test_heap_trace_dump`
- `components.heap.test_apps.heap_tests__heap_trace_hashmap/esp32.heap_trace_hashmap.test_heap_trace_dump`
- `components.heap.test_apps.heap_tests__psram/esp32.psram.test_heap`
- `components.heap.test_apps.heap_tests__psram_all_ext/esp32.psram_all_ext.test_heap`
- `components.mbedtls.test_apps__psram/esp32.psram.test_mbedtls_psram`
- `components.mbedtls.test_apps__psram_all_ext/esp32.psram_all_ext.test_mbedtls_psram`
- `components.newlib.test_apps.newlib__psram_esp32/esp32.psram_esp32.test_newlib`
- `components.spi_flash.test_apps.mspi_test__psram/esp32.psram.test_mspi_bus_psram`
- `components.tcp_transport.test_apps__psram_esp32/esp32.psram_esp32.test_tcp_transport_client`
- `tools.test_apps.storage.fatfsgen__test_read_only_partition_gen/esp32.test_read_only_partition_gen.test_examples_fatfsgen`
- `tools.test_apps.storage.fatfsgen__test_read_only_partition_gen_default_dt/esp32.test_read_only_partition_gen_default_dt.test_examples_fatfsgen`
- `tools.test_apps.storage.fatfsgen__test_read_only_partition_gen_ln/esp32.test_read_only_partition_gen_ln.test_examples_fatfsgen`
- `tools.test_apps.storage.fatfsgen__test_read_only_partition_gen_ln_default_dt/esp32.test_read_only_partition_gen_ln_default_dt.test_examples_fatfsgen`
- `tools.test_apps.storage.fatfsgen__test_read_write_partition_gen/esp32.test_read_write_partition_gen.test_examples_fatfsgen`
- `tools.test_apps.storage.fatfsgen__test_read_write_partition_gen_default_dt/esp32.test_read_write_partition_gen_default_dt.test_examples_fatfsgen`
- `tools.test_apps.storage.fatfsgen__test_read_write_partition_gen_ln/esp32.test_read_write_partition_gen_ln.test_examples_fatfsgen`
- `tools.test_apps.storage.fatfsgen__test_read_write_partition_gen_ln_default_dt/esp32.test_read_write_partition_gen_ln_default_dt.test_examples_fatfsgen`
- `tools.test_apps.system.unicore_bootloader__multicore_psram/esp32.multicore_psram.test_multicore_app_and_unicore_bootloader`
- `tools.test_apps.system.unicore_bootloader__unicore_psram/esp32.unicore_psram.test_unicore_app_and_multicore_bootloader`

## Cases one bare board can't run

None of these is counted as a pass anywhere.

| They need | pytest cases |
|---|---|
| an Ethernet PHY wired to the board | 115 |
| a second board | 25 |
| QEMU only, by IDF's own marker | 21 |
| external RAM, which this board lacks | 9 |
| an SD card | 8 |
| burning eFuses: QEMU only | 8 |
| a CAN transceiver and a USB-CAN adapter | 2 |
| a JTAG probe | 2 |
| a 32 kHz crystal | 1 |
| **All** | **191** of 541 |
