#ifndef HASH_UTILS_H
#define HASH_UTILS_H

#include <stddef.h>

#define SALT_LENGTH 16
#define SALT_HEX_LENGTH (SALT_LENGTH * 2)
#define SHA256_HEX_LENGTH 64
#define MAX_PASSWORD_LENGTH 128

int bytes_to_hex(const unsigned char *bytes, size_t len, char *hex_str, size_t hex_str_size);
int hex_to_bytes(const char *hex_str, unsigned char *bytes, size_t bytes_len);
int hash_password(const char *password, const unsigned char *salt, size_t salt_len,
                  char *hashed_password, size_t hashed_password_size);
int generate_salt(unsigned char *salt, size_t length);
int constant_time_equal(const char *a, const char *b);

#endif
