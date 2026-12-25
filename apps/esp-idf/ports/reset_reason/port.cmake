blood_replace(COMPONENT esp_system OBJECT reset_reason SOURCES reset_reason.c PACKAGE ${CMAKE_CURRENT_LIST_DIR})
# panic.c has weak stand-ins for the two functions of the hint, and ld takes whichever the archive offers it first: this one has
# to be in the image before that one is looked at.
idf_component_get_property(lib esp_system COMPONENT_LIB)
target_link_libraries(${lib} INTERFACE "-u esp_reset_reason")
