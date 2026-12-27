#pragma once
// Switch 2 pairing uses only AES-128-ECB. Do not enable the TLS/X.509 stack.
#define MBEDTLS_AES_C
#define MBEDTLS_AES_ROM_TABLES
#define MBEDTLS_AES_FEWER_TABLES
#define MBEDTLS_NO_PLATFORM_ENTROPY
