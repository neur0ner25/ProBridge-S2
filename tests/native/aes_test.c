#include "mbedtls/aes.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int main(void) {
    /* FIPS 197 AES-128 functional known-answer test; no pairing secrets. */
    const unsigned char key[16] = {0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15};
    const unsigned char plain[16] = {0,0x11,0x22,0x33,0x44,0x55,0x66,0x77,0x88,0x99,0xaa,0xbb,0xcc,0xdd,0xee,0xff};
    const unsigned char expected[16] = {0x69,0xc4,0xe0,0xd8,0x6a,0x7b,0x04,0x30,0xd8,0xcd,0xb7,0x80,0x70,0xb4,0xc5,0x5a};
    unsigned char actual[16];
    mbedtls_aes_context ctx;
    mbedtls_aes_init(&ctx);
    assert(mbedtls_aes_setkey_enc(&ctx, key, 128) == 0);
    assert(mbedtls_aes_crypt_ecb(&ctx, MBEDTLS_AES_ENCRYPT, plain, actual) == 0);
    assert(memcmp(actual, expected, 16) == 0);
    mbedtls_aes_free(&ctx);
    puts("PASS: AES-128-ECB known-answer test with firmware configuration");
}
