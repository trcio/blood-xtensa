blood_replace(COMPONENT pthread OBJECT pthread SOURCES pthread.c PACKAGE ${CMAKE_CURRENT_LIST_DIR}
              CONFIG FREERTOS_HZ FREERTOS_NUMBER_OF_CORES FREERTOS_SMP SPIRAM PTHREAD_STACK_MIN PTHREAD_TASK_STACK_SIZE_DEFAULT
                     PTHREAD_TASK_PRIO_DEFAULT PTHREAD_DEFAULT_CORE_0 PTHREAD_DEFAULT_CORE_1
              RENAME blood_pthread_create=pthread_create blood_pthread_join=pthread_join
                     blood_pthread_detach=pthread_detach blood_sched_yield=sched_yield
                     blood_pthread_mutex_init=pthread_mutex_init blood_pthread_mutex_destroy=pthread_mutex_destroy
                     blood_pthread_mutex_lock=pthread_mutex_lock blood_pthread_mutex_unlock=pthread_mutex_unlock
                     blood_pthread_attr_init=pthread_attr_init blood_pthread_attr_destroy=pthread_attr_destroy
                     blood_pthread_attr_setstacksize=pthread_attr_setstacksize)
