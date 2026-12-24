# IDF builds the C file only when a kind of poisoning is on. The hook is the comprehensive kind's.
if(CONFIG_HEAP_POISONING_DISABLED)
    message(STATUS "Blood: no heap poisoning in this app, so multi_heap_poisoning stays out")
else()
    set(BLOOD_POISONING_WITHOUT)
    if(NOT CONFIG_HEAP_POISONING_COMPREHENSIVE)
        set(BLOOD_POISONING_WITHOUT WITHOUT block_absorb_post_hook)
    endif()
    blood_replace(COMPONENT heap OBJECT multi_heap_poisoning SOURCES multi_heap_poisoning.c PACKAGE ${CMAKE_CURRENT_LIST_DIR}
                  CONFIG HEAP_POISONING_COMPREHENSIVE ${BLOOD_POISONING_WITHOUT})
endif()
