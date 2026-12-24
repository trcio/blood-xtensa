idf_component_get_property(lwip_dir lwip COMPONENT_DIR)
idf_component_register(SRCS "test_hooks.c" "reference.c" "replaced.c" PRIV_INCLUDE_DIRS "." "${lwip_dir}/port/hooks"
                       PRIV_REQUIRES unity lwip esp_netif WHOLE_ARCHIVE)
