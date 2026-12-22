#include "hash_utils.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#define MAX_LINE_LENGTH 256
#define MAX_USERNAME_LENGTH 64
#define FILE_INPUT "users.txt"
#define FILE_OUTPUT "hashed_users.txt"

static void trim_newline(char *str) {
    size_t len;

    if (str == NULL) {
        return;
    }

    len = strlen(str);
    while (len > 0 && (str[len - 1] == '\n' || str[len - 1] == '\r')) {
        str[len - 1] = '\0';
        len--;
    }
}

static int copy_field(char *dest, size_t dest_size, const char *src) {
    size_t len;

    if (dest == NULL || src == NULL || dest_size == 0) {
        return 0;
    }

    len = strlen(src);
    if (len == 0 || len >= dest_size) {
        return 0;
    }

    memcpy(dest, src, len + 1);
    return 1;
}

int main(void) {
    FILE *input_file;
    FILE *output_file;
    char line[MAX_LINE_LENGTH];
    int line_number = 0;
    int written = 0;

    input_file = fopen(FILE_INPUT, "r");
    if (input_file == NULL) {
        fprintf(stderr, "Could not open %s for reading\n", FILE_INPUT);
        return 1;
    }

    output_file = fopen(FILE_OUTPUT, "w");
    if (output_file == NULL) {
        fprintf(stderr, "Could not open %s for writing\n", FILE_OUTPUT);
        fclose(input_file);
        return 1;
    }

    while (fgets(line, sizeof(line), input_file) != NULL) {
        char username[MAX_USERNAME_LENGTH];
        char password[MAX_PASSWORD_LENGTH + 1];
        char *separator;
        unsigned char salt[SALT_LENGTH];
        char salt_hex[SALT_HEX_LENGTH + 1];
        char hashed_password[SHA256_HEX_LENGTH + 1];

        line_number++;
        if (strchr(line, '\n') == NULL && !feof(input_file)) {
            int ch;
            fprintf(stderr, "Skipping oversized credential record on line %d\n", line_number);
            while ((ch = fgetc(input_file)) != '\n' && ch != EOF) {
            }
            continue;
        }

        trim_newline(line);
        if (line[0] == '\0') {
            continue;
        }

        separator = strchr(line, ':');
        if (separator == NULL) {
            fprintf(stderr, "Skipping malformed credential record on line %d\n", line_number);
            continue;
        }

        *separator = '\0';
        if (!copy_field(username, sizeof(username), line) ||
            !copy_field(password, sizeof(password), separator + 1)) {
            fprintf(stderr, "Skipping invalid credential record on line %d\n", line_number);
            continue;
        }

        if (!generate_salt(salt, sizeof(salt))) {
            fprintf(stderr, "Failed to generate a salt for user '%s'\n", username);
            fclose(input_file);
            fclose(output_file);
            return 1;
        }

        if (!bytes_to_hex(salt, sizeof(salt), salt_hex, sizeof(salt_hex)) ||
            !hash_password(password, salt, sizeof(salt), hashed_password, sizeof(hashed_password))) {
            fprintf(stderr, "Failed to hash credentials for user '%s'\n", username);
            fclose(input_file);
            fclose(output_file);
            return 1;
        }

        /* username:salt:hashed_password:counter:lockout_until */
        if (fprintf(output_file, "%s:%s:%s:0:0\n", username, salt_hex, hashed_password) < 0) {
            fprintf(stderr, "Failed to write hashed credentials\n");
            fclose(input_file);
            fclose(output_file);
            return 1;
        }
        written++;
    }

    fclose(input_file);
    if (fclose(output_file) != 0) {
        fprintf(stderr, "Failed to close %s\n", FILE_OUTPUT);
        return 1;
    }

    if (chmod(FILE_OUTPUT, S_IRUSR | S_IWUSR) != 0) {
        fprintf(stderr, "Failed to restrict permissions on %s\n", FILE_OUTPUT);
        return 1;
    }

    if (written == 0) {
        fprintf(stderr, "No valid users were written to %s\n", FILE_OUTPUT);
        return 1;
    }

    return 0;
}
