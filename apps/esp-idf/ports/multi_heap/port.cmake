# Without poisoning the public names are the _impl functions themselves. With it, multi_heap_poisoning.c
# defines them, and calls the _impl ones.
if(CONFIG_HEAP_POISONING_DISABLED)
    set(BLOOD_MULTI_HEAP_NAMES
        WITHOUT tlsf_check_hook
        ALIASES multi_heap_malloc=multi_heap_malloc_impl
                multi_heap_aligned_alloc=multi_heap_aligned_alloc_impl
                multi_heap_aligned_free=multi_heap_free_impl
                multi_heap_free=multi_heap_free_impl
                multi_heap_realloc=multi_heap_realloc_impl
                multi_heap_get_allocated_size=multi_heap_get_allocated_size_impl
                multi_heap_register=multi_heap_register_impl
                multi_heap_get_info=multi_heap_get_info_impl
                multi_heap_free_size=multi_heap_free_size_impl
                multi_heap_minimum_free_size=multi_heap_minimum_free_size_impl
                multi_heap_get_block_address=multi_heap_get_block_address_impl)
else()
    set(BLOOD_MULTI_HEAP_NAMES WITHOUT multi_heap_aligned_alloc_offs)
endif()
blood_replace(COMPONENT heap OBJECT multi_heap SOURCES multi_heap.c PACKAGE ${CMAKE_CURRENT_LIST_DIR}
              CONFIG HEAP_POISONING_DISABLED ${BLOOD_MULTI_HEAP_NAMES})
