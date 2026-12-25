# blood_replace_kernel(<name> <package dir> [BOTH_KERNELS] [CONFIG <sdkconfig option>...] [WITHOUT <export>...])
#
# blood_replace() for <name>.c of FreeRTOS-Kernel, with the module those ports share and the options it
# asks for. CONFIG_FREERTOS_SMP builds another kernel, Amazon's, from files of the same names: the port
# stays out of it unless it says BOTH_KERNELS.
include_guard(GLOBAL)
function(blood_replace_kernel name package)
    cmake_parse_arguments(arg "BOTH_KERNELS" "" "CONFIG;WITHOUT" ${ARGN})
    if(CONFIG_FREERTOS_SMP AND NOT arg_BOTH_KERNELS)
        message(STATUS "Blood: this app builds FreeRTOS-Kernel-SMP, so ${name} stays out")
        return()
    endif()
    # SystemView fills in FreeRTOS's trace hooks, which every other build leaves empty, and so do the ports.
    if(CONFIG_APPTRACE_SV_ENABLE)
        message(FATAL_ERROR "Blood: ${name} has no trace hooks for CONFIG_APPTRACE_SV_ENABLE")
    endif()
    blood_replace(COMPONENT freertos OBJECT ${name} SOURCES ${name}.c PACKAGE ${package} SHARED kernel
                  CONFIG FREERTOS_UNICORE FREERTOS_CHECK_PORT_CRITICAL_COMPLIANCE
                         FREERTOS_USE_LIST_DATA_INTEGRITY_CHECK_BYTES FREERTOS_USE_TRACE_FACILITY
                         COMPILER_OPTIMIZATION_ASSERTIONS_SILENT COMPILER_OPTIMIZATION_ASSERTIONS_DISABLE ${arg_CONFIG}
                  WITHOUT ${arg_WITHOUT})
endfunction()
