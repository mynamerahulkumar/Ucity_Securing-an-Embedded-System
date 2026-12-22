#include "hash_utils.h"

#include <openssl/crypto.h>
#include <openssl/evp.h>
#include <openssl/rand.h>
#include <stdio.h>
#include <string.h>

int bytes_to_hex(const unsigned char *bytes, size_t len, char *hex_str, size_t hex_str_size) {
    if (bytes == NULL || hex_str == NULL || hex_str_size < (len * 2 + 1)) {
        return 0;
    }

    for (size_t i = 0; i < len; i++) {
        if (snprintf(hex_str + (i * 2), 3, "%02x", bytes[i]) != 2) {
            return 0;
        }
    }
    hex_str[len * 2] = '\0';
    return 1;
}

int hex_to_bytes(const char *hex_str, unsigned char *bytes, size_t bytes_len) {
    size_t hex_len;

    if (hex_str == NULL || bytes == NULL) {
        return 0;
    }

    hex_len = strlen(hex_str);
    if (hex_len != bytes_len * 2) {
        return 0;
    }

    for (size_t i = 0; i < bytes_len; i++) {
        unsigned int value = 0;
        if (sscanf(hex_str + (i * 2), "%02x", &value) != 1) {
            return 0;
        }
        bytes[i] = (unsigned char)value;
    }
    return 1;
}

/*
 * Assignment-compatible password hashing:
 * SHA-256(salt || password), stored as lowercase hex.
 * This is stronger than plaintext storage, but it is not a production password KDF
 * such as Argon2id. The limitation is documented in the project README.
 */
int hash_password(const char *password, const unsigned char *salt, size_t salt_len,
                  char *hashed_password, size_t hashed_password_size) {
    unsigned char digest[EVP_MAX_MD_SIZE];
    unsigned int digest_len = 0;
    EVP_MD_CTX *ctx;
    size_t password_len;

    if (password == NULL || salt == NULL || hashed_password == NULL) {
        return 0;
    }
    if (hashed_password_size < SHA256_HEX_LENGTH + 1) {
        return 0;
    }

    password_len = strlen(password);
    if (password_len > MAX_PASSWORD_LENGTH) {
        return 0;
    }

    ctx = EVP_MD_CTX_new();
    if (ctx == NULL) {
        return 0;
    }

    if (EVP_DigestInit_ex(ctx, EVP_sha256(), NULL) != 1 ||
        EVP_DigestUpdate(ctx, salt, salt_len) != 1 ||
        EVP_DigestUpdate(ctx, password, password_len) != 1 ||
        EVP_DigestFinal_ex(ctx, digest, &digest_len) != 1) {
        EVP_MD_CTX_free(ctx);
        return 0;
    }

    EVP_MD_CTX_free(ctx);

    if (digest_len != 32) {
        return 0;
    }

    return bytes_to_hex(digest, digest_len, hashed_password, hashed_password_size);
}

int generate_salt(unsigned char *salt, size_t length) {
    if (salt == NULL || length == 0) {
        return 0;
    }
    return RAND_bytes(salt, (int)length) == 1;
}

int constant_time_equal(const char *a, const char *b) {
    size_t len_a;
    size_t len_b;

    if (a == NULL || b == NULL) {
        return 0;
    }

    len_a = strlen(a);
    len_b = strlen(b);
    if (len_a != len_b) {
        return 0;
    }

    return CRYPTO_memcmp(a, b, len_a) == 0;
}
