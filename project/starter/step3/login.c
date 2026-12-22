#include "hash_utils.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_USERNAME_LENGTH 64
#define MAX_COMMAND_LENGTH 64
#define MAX_RECORD_LENGTH 256
#define FILE_HASHED_USERS "hashed_users.txt"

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

static int read_line(const char *prompt, char *buffer, size_t buffer_size) {
    size_t len;

    if (prompt != NULL) {
        printf("%s", prompt);
        fflush(stdout);
    }

    if (fgets(buffer, (int)buffer_size, stdin) == NULL) {
        return 0;
    }

    len = strlen(buffer);
    if (len > 0 && buffer[len - 1] != '\n') {
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF) {
        }
        printf("Input is too long.\n");
        return 0;
    }

    trim_newline(buffer);
    return 1;
}

static int parse_hashed_record(char *line, char *username, size_t username_size,
                               char *salt_hex, size_t salt_hex_size,
                               char *stored_hash, size_t stored_hash_size) {
    char *user_token;
    char *salt_token;
    char *hash_token;

    user_token = strtok(line, ":");
    salt_token = strtok(NULL, ":");
    hash_token = strtok(NULL, ":");

    if (user_token == NULL || salt_token == NULL || hash_token == NULL) {
        return 0;
    }
    if (strtok(NULL, ":") != NULL) {
        return 0;
    }
    if (strlen(user_token) == 0 || strlen(user_token) >= username_size) {
        return 0;
    }
    if (strlen(salt_token) != SALT_HEX_LENGTH || strlen(salt_token) >= salt_hex_size) {
        return 0;
    }
    if (strlen(hash_token) != SHA256_HEX_LENGTH || strlen(hash_token) >= stored_hash_size) {
        return 0;
    }

    memcpy(username, user_token, strlen(user_token) + 1);
    memcpy(salt_hex, salt_token, strlen(salt_token) + 1);
    memcpy(stored_hash, hash_token, strlen(hash_token) + 1);
    return 1;
}

static int check_login(const char *username, const char *password) {
    FILE *file;
    char line[MAX_RECORD_LENGTH];
    int authenticated = 0;

    file = fopen(FILE_HASHED_USERS, "r");
    if (file == NULL) {
        printf("Could not open credential store.\n");
        return 0;
    }

    while (fgets(line, sizeof(line), file) != NULL) {
        char record_username[MAX_USERNAME_LENGTH];
        char salt_hex[SALT_HEX_LENGTH + 1];
        char stored_hash[SHA256_HEX_LENGTH + 1];
        unsigned char salt[SALT_LENGTH];
        char computed_hash[SHA256_HEX_LENGTH + 1];
        char line_copy[MAX_RECORD_LENGTH];

        trim_newline(line);
        if (line[0] == '\0') {
            continue;
        }

        memcpy(line_copy, line, strlen(line) + 1);
        if (!parse_hashed_record(line_copy, record_username, sizeof(record_username),
                                 salt_hex, sizeof(salt_hex), stored_hash, sizeof(stored_hash))) {
            continue;
        }

        if (strcmp(record_username, username) != 0) {
            continue;
        }

        if (!hex_to_bytes(salt_hex, salt, sizeof(salt)) ||
            !hash_password(password, salt, sizeof(salt), computed_hash, sizeof(computed_hash))) {
            break;
        }

        authenticated = constant_time_equal(computed_hash, stored_hash);
        break;
    }

    fclose(file);
    return authenticated;
}

int main(void) {
    char username[MAX_USERNAME_LENGTH];
    char password[MAX_PASSWORD_LENGTH + 1];
    char command[MAX_COMMAND_LENGTH];

    if (!read_line("Enter username: ", username, sizeof(username)) || username[0] == '\0') {
        printf("Login failed.\n");
        return 1;
    }

    if (!read_line("Enter password: ", password, sizeof(password)) || password[0] == '\0') {
        printf("Login failed.\n");
        return 1;
    }

    if (!check_login(username, password)) {
        printf("Login failed.\n");
        return 1;
    }

    printf("Login successful!\n");

    while (1) {
        if (!read_line("> ", command, sizeof(command))) {
            break;
        }

        if (strcmp(command, "exit") == 0) {
            break;
        }

        printf("Unknown command.\nAllowed command is exit.\n");
    }

    return 0;
}
