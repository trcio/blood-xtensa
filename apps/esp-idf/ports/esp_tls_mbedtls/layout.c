/* What esp_tls_mbedtls.blood takes from C, checked by the compiler that builds IDF. mbedTLS's structures change with its options, so their
 * places are symbols, as in ports/esp_tls/tls_layout.h. */
#include "../esp_tls/config_layout.h"
#include "../esp_tls/tls_layout.h"
#include "esp_tls_mbedtls.h"

#define ROOM(type, field) offsetof(type, MBEDTLS_PRIVATE(field))
IS(offsetof(struct esp_tls, ssl), 0); IS(offsetof(struct esp_tls, clientcert), offsetof(struct esp_tls, servercert));
IS(offsetof(struct esp_tls, clientkey), offsetof(struct esp_tls, serverkey));
IS(sizeof(((mbedtls_ssl_context *)0)->MBEDTLS_PRIVATE(state)), 4); IS(sizeof(((mbedtls_ssl_context *)0)->MBEDTLS_PRIVATE(tls_version)), 4);
IS(sizeof(((mbedtls_ssl_config *)0)->MBEDTLS_PRIVATE(min_tls_version)), 4); IS(sizeof(((mbedtls_ssl_config *)0)->MBEDTLS_PRIVATE(max_tls_version)), 4);
__attribute__((used)) static void numbers(void)
{
    NUMBER(blood_tls_entropy, offsetof(struct esp_tls, entropy));
    NUMBER(blood_tls_random, offsetof(struct esp_tls, ctr_drbg));
    NUMBER(blood_tls_conf, offsetof(struct esp_tls, conf));
    NUMBER(blood_tls_ca, offsetof(struct esp_tls, cacert));
    NUMBER(blood_tls_ca_used, offsetof(struct esp_tls, cacert_ptr));
    NUMBER(blood_tls_cert, offsetof(struct esp_tls, clientcert));
    NUMBER(blood_tls_key, offsetof(struct esp_tls, clientkey));
    NUMBER(blood_tls_ssl_state, ROOM(mbedtls_ssl_context, state));
    NUMBER(blood_tls_ssl_version, ROOM(mbedtls_ssl_context, tls_version));
    NUMBER(blood_tls_conf_least_version, ROOM(mbedtls_ssl_config, min_tls_version));
    NUMBER(blood_tls_conf_most_version, ROOM(mbedtls_ssl_config, max_tls_version));
    NUMBER(blood_tls_conf_user, ROOM(mbedtls_ssl_config, user_data));
    NUMBER(blood_tls_cert_bytes, sizeof(mbedtls_x509_crt));
    NUMBER(blood_tls_record_most, MBEDTLS_SSL_OUT_CONTENT_LEN);
#ifdef CONFIG_ESP_TLS_CLIENT_SESSION_TICKETS
    NUMBER(blood_tls_session_bytes, sizeof(esp_tls_client_session_t));
#endif
#ifdef CONFIG_ESP_TLS_SERVER_CERT_SELECT_HOOK
    NUMBER(blood_tls_conf_select, ROOM(mbedtls_ssl_config, f_cert_cb));
#endif
#ifdef CONFIG_ESP_TLS_SERVER_SESSION_TICKETS
    NUMBER(blood_tls_ticket_entropy, offsetof(esp_tls_server_session_ticket_ctx_t, entropy));
    NUMBER(blood_tls_ticket_random, offsetof(esp_tls_server_session_ticket_ctx_t, ctr_drbg));
    NUMBER(blood_tls_ticket_keys, offsetof(esp_tls_server_session_ticket_ctx_t, ticket_ctx));
#endif
}

#ifdef CONFIG_ESP_TLS_SERVER_SESSION_TICKETS
#define S_TICKETS 4
AT(esp_tls_cfg_server_t, ticket_ctx, 40);
#else
#define S_TICKETS 0
#endif
AT(esp_tls_cfg_server_t, alpn_protos, 0); AT(esp_tls_cfg_server_t, cacert_buf, 4); AT(esp_tls_cfg_server_t, cacert_bytes, 8);
AT(esp_tls_cfg_server_t, servercert_buf, 12); AT(esp_tls_cfg_server_t, servercert_bytes, 16); AT(esp_tls_cfg_server_t, serverkey_buf, 20);
AT(esp_tls_cfg_server_t, serverkey_bytes, 24); AT(esp_tls_cfg_server_t, serverkey_password, 28);
AT(esp_tls_cfg_server_t, serverkey_password_len, 32); AT(esp_tls_cfg_server_t, use_ecdsa_peripheral, 36);
AT(esp_tls_cfg_server_t, use_secure_element, 38); AT(esp_tls_cfg_server_t, userdata, 40 + S_TICKETS);
#ifdef CONFIG_ESP_TLS_SERVER_CERT_SELECT_HOOK
AT(esp_tls_cfg_server_t, cert_select_cb, 44 + S_TICKETS);
#endif
AT(psk_hint_key_t, key, 0); AT(psk_hint_key_t, key_size, 4); AT(psk_hint_key_t, hint, 8);
IS(sizeof(esp_tls_server_params_t), 4);
IS(ESP_TLS_VER_ANY, 0); IS(ESP_TLS_VER_TLS_1_2, 1); IS(ESP_TLS_VER_TLS_1_3, 2);
IS(MBEDTLS_SSL_VERSION_TLS1_2, 0x303); IS(MBEDTLS_SSL_VERSION_TLS1_3, 0x304);
IS(MBEDTLS_SSL_VERIFY_NONE, 0); IS(MBEDTLS_SSL_VERIFY_OPTIONAL, 1); IS(MBEDTLS_SSL_VERIFY_REQUIRED, 2);
IS(MBEDTLS_SSL_IS_CLIENT, 0); IS(MBEDTLS_SSL_IS_SERVER, 1); IS(MBEDTLS_SSL_TRANSPORT_STREAM, 0); IS(MBEDTLS_SSL_PRESET_DEFAULT, 0);
IS(MBEDTLS_SSL_RENEGOTIATION_ENABLED, 1); IS(MBEDTLS_SSL_SESSION_TICKETS_ENABLED, 1); IS(MBEDTLS_CIPHER_AES_256_GCM, 16);
IS(ESP_TLS_ERR_SSL_WANT_WRITE, -0x6880); IS(MBEDTLS_ERR_SSL_PEER_CLOSE_NOTIFY, -0x7880); IS(MBEDTLS_ERR_SSL_RECEIVED_NEW_SESSION_TICKET, -0x7B00);
IS(MBEDTLS_SSL_TLS1_3_NEW_SESSION_TICKET, 28);
IS(ESP_ERR_MBEDTLS_CERT_PARTLY_OK, 0x8010); IS(ESP_ERR_MBEDTLS_CTR_DRBG_SEED_FAILED, 0x8011); IS(ESP_ERR_MBEDTLS_SSL_SET_HOSTNAME_FAILED, 0x8012);
IS(ESP_ERR_MBEDTLS_SSL_CONFIG_DEFAULTS_FAILED, 0x8013); IS(ESP_ERR_MBEDTLS_SSL_CONF_ALPN_PROTOCOLS_FAILED, 0x8014);
IS(ESP_ERR_MBEDTLS_X509_CRT_PARSE_FAILED, 0x8015); IS(ESP_ERR_MBEDTLS_SSL_CONF_OWN_CERT_FAILED, 0x8016); IS(ESP_ERR_MBEDTLS_SSL_SETUP_FAILED, 0x8017);
IS(ESP_ERR_MBEDTLS_SSL_WRITE_FAILED, 0x8018); IS(ESP_ERR_MBEDTLS_PK_PARSE_KEY_FAILED, 0x8019); IS(ESP_ERR_MBEDTLS_SSL_HANDSHAKE_FAILED, 0x801A);
IS(ESP_ERR_MBEDTLS_SSL_CONF_PSK_FAILED, 0x801B); IS(ESP_ERR_MBEDTLS_SSL_TICKET_SETUP_FAILED, 0x801C);
