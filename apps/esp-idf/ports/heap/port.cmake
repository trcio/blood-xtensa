blood_replace(COMPONENT newlib OBJECT heap SOURCES heap.c PACKAGE ${CMAKE_CURRENT_LIST_DIR}
              RENAME blood_malloc=malloc blood_calloc=calloc blood_realloc=realloc blood_free=free
                     blood_posix_memalign=posix_memalign)
