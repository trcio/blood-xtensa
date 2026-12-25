/* What config.blood takes from C, for each port that has a copy of it. */
#pragma once
#include <stddef.h>
#include "esp_tls.h"

#define IS(name, value) _Static_assert((name) == (value), #name)
#define AT(type, field, offset) _Static_assert(offsetof(type, field) == (offset), #type "." #field)
#ifdef CONFIG_ESP_TLS_CLIENT_SESSION_TICKETS
#define CONFIG_TICKETS 4
AT(esp_tls_cfg_t, client_session, 80);
#else
#define CONFIG_TICKETS 0
#endif
AT(esp_tls_cfg_t, alpn_protos, 0); AT(esp_tls_cfg_t, cacert_buf, 4); AT(esp_tls_cfg_t, cacert_pem_buf, 4);
AT(esp_tls_cfg_t, cacert_bytes, 8); AT(esp_tls_cfg_t, cacert_pem_bytes, 8);
AT(esp_tls_cfg_t, clientcert_buf, 12); AT(esp_tls_cfg_t, clientcert_pem_buf, 12);
AT(esp_tls_cfg_t, clientcert_bytes, 16); AT(esp_tls_cfg_t, clientcert_pem_bytes, 16);
AT(esp_tls_cfg_t, clientkey_buf, 20); AT(esp_tls_cfg_t, clientkey_pem_buf, 20);
AT(esp_tls_cfg_t, clientkey_bytes, 24); AT(esp_tls_cfg_t, clientkey_pem_bytes, 24);
AT(esp_tls_cfg_t, clientkey_password, 28); AT(esp_tls_cfg_t, clientkey_password_len, 32);
AT(esp_tls_cfg_t, use_ecdsa_peripheral, 36); AT(esp_tls_cfg_t, ecdsa_key_efuse_blk, 37);
AT(esp_tls_cfg_t, non_block, 38); AT(esp_tls_cfg_t, use_secure_element, 39);
AT(esp_tls_cfg_t, timeout_ms, 40); AT(esp_tls_cfg_t, use_global_ca_store, 44); AT(esp_tls_cfg_t, common_name, 48);
AT(esp_tls_cfg_t, skip_common_name, 52); AT(esp_tls_cfg_t, keep_alive_cfg, 56); AT(esp_tls_cfg_t, psk_hint_key, 60);
AT(esp_tls_cfg_t, crt_bundle_attach, 64); AT(esp_tls_cfg_t, ds_data, 68); AT(esp_tls_cfg_t, is_plain_tcp, 72);
AT(esp_tls_cfg_t, if_name, 76);
AT(esp_tls_cfg_t, addr_family, 80 + CONFIG_TICKETS); AT(esp_tls_cfg_t, ciphersuites_list, 84 + CONFIG_TICKETS);
AT(esp_tls_cfg_t, tls_version, 88 + CONFIG_TICKETS); IS(sizeof(esp_tls_cfg_t), 92 + CONFIG_TICKETS);
IS(ESP_TLS_ERR_SSL_WANT_READ, -0x6900); IS(ESP_TLS_ERR_SSL_TIMEOUT, -0x6800);
