#include "hash_utils.h"

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#define MAX_USERNAME_LENGTH 64
#define MAX_COMMAND_LENGTH 64
#define MAX_RECORD_LENGTH 320
#define MAX_USERS 64
#define FILE_HASHED_USERS "hashed_users.txt"
#define FILE_HASHED_USERS_TMP "hashed_users.txt.tmp"
#define LOCKOUT_THRESHOLD 3
#define LOCKOUT_SECONDS 5

typedef struct {
    char username[MAX_USERNAME_LENGTH];
    char salt_hex[SALT_HEX_LENGTH + 1];
    char stored_hash[SHA256_HEX_LENGTH + 1];
    int counter;
    long lockout_until;
} UserRecord;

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
        buffer[0] = '\0';
        return 0;
    }

    trim_newline(buffer);
    buffer[buffer_size - 1] = '\0';
    return 1;
}

static int parse_record(const char *line, UserRecord *record) {
    char copy[MAX_RECORD_LENGTH];
    char *user_token;
    char *salt_token;
    char *hash_token;
    char *counter_token;
    char *lock_token;
    char *endptr;
    long counter_value;
    long lock_value;

    if (strlen(line) >= sizeof(copy)) {
        return 0;
    }
    memcpy(copy, line, strlen(line) + 1);

    user_token = strtok(copy, ":");
    salt_token = strtok(NULL, ":");
    hash_token = strtok(NULL, ":");
    counter_token = strtok(NULL, ":");
    lock_token = strtok(NULL, ":");

    if (user_token == NULL || salt_token == NULL || hash_token == NULL || counter_token == NULL) {
        return 0;
    }
    if (strlen(user_token) == 0 || strlen(user_token) >= sizeof(record->username)) {
        return 0;
    }
    if (strlen(salt_token) != SALT_HEX_LENGTH || strlen(hash_token) != SHA256_HEX_LENGTH) {
        return 0;
    }

    errno = 0;
    counter_value = strtol(counter_token, &endptr, 10);
    if (errno != 0 || endptr == counter_token || *endptr != '\0' || counter_value < 0 || counter_value > 1000) {
        return 0;
    }

    lock_value = 0;
    if (lock_token != NULL) {
        errno = 0;
        lock_value = strtol(lock_token, &endptr, 10);
        if (errno != 0 || endptr == lock_token || *endptr != '\0' || lock_value < 0) {
            return 0;
        }
    }

    memcpy(record->username, user_token, strlen(user_token) + 1);
    memcpy(record->salt_hex, salt_token, strlen(salt_token) + 1);
    memcpy(record->stored_hash, hash_token, strlen(hash_token) + 1);
    record->counter = (int)counter_value;
    record->lockout_until = lock_value;
    return 1;
}

static int load_records(FILE *file, UserRecord *records, int *count) {
    char line[MAX_RECORD_LENGTH];

    *count = 0;
    rewind(file);

    while (fgets(line, sizeof(line), file) != NULL) {
        if (*count >= MAX_USERS) {
            return 0;
        }
        trim_newline(line);
        if (line[0] == '\0') {
            continue;
        }
        if (!parse_record(line, &records[*count])) {
            continue;
        }
        (*count)++;
    }
    return 1;
}

static int save_records(const UserRecord *records, int count) {
    FILE *tmp;
    int fd;

    tmp = fopen(FILE_HASHED_USERS_TMP, "w");
    if (tmp == NULL) {
        return 0;
    }

    for (int i = 0; i < count; i++) {
        if (fprintf(tmp, "%s:%s:%s:%d:%ld\n",
                    records[i].username,
                    records[i].salt_hex,
                    records[i].stored_hash,
                    records[i].counter,
                    records[i].lockout_until) < 0) {
            fclose(tmp);
            unlink(FILE_HASHED_USERS_TMP);
            return 0;
        }
    }

    if (fflush(tmp) != 0) {
        fclose(tmp);
        unlink(FILE_HASHED_USERS_TMP);
        return 0;
    }

    fd = fileno(tmp);
    if (fd >= 0) {
        fsync(fd);
    }

    if (fclose(tmp) != 0) {
        unlink(FILE_HASHED_USERS_TMP);
        return 0;
    }

    if (chmod(FILE_HASHED_USERS_TMP, S_IRUSR | S_IWUSR) != 0) {
        unlink(FILE_HASHED_USERS_TMP);
        return 0;
    }

    if (rename(FILE_HASHED_USERS_TMP, FILE_HASHED_USERS) != 0) {
        unlink(FILE_HASHED_USERS_TMP);
        return 0;
    }

    return 1;
}

static int authenticate(const char *username, const char *password) {
    FILE *file;
    int fd;
    UserRecord records[MAX_USERS];
    int count = 0;
    int user_index = -1;
    int authenticated = 0;
    time_t now;
    unsigned char salt[SALT_LENGTH];
    char computed_hash[SHA256_HEX_LENGTH + 1];

    file = fopen(FILE_HASHED_USERS, "r+");
    if (file == NULL) {
        printf("Could not open credential store.\n");
        return 0;
    }

    fd = fileno(file);
    if (fd < 0 || flock(fd, LOCK_EX) != 0) {
        printf("Could not lock credential store.\n");
        fclose(file);
        return 0;
    }

    if (!load_records(file, records, &count)) {
        printf("Credential store is invalid.\n");
        flock(fd, LOCK_UN);
        fclose(file);
        return 0;
    }

    for (int i = 0; i < count; i++) {
        if (strcmp(records[i].username, username) == 0) {
            user_index = i;
            break;
        }
    }

    now = time(NULL);

    if (user_index < 0) {
        printf("Login failed.\n");
        flock(fd, LOCK_UN);
        fclose(file);
        return 0;
    }

    if (records[user_index].lockout_until > (long)now) {
        printf("Account locked. Try again later.\n");
        flock(fd, LOCK_UN);
        fclose(file);
        return 0;
    }

    if (records[user_index].lockout_until != 0 && records[user_index].lockout_until <= (long)now) {
        records[user_index].counter = 0;
        records[user_index].lockout_until = 0;
    }

    if (!hex_to_bytes(records[user_index].salt_hex, salt, sizeof(salt)) ||
        !hash_password(password, salt, sizeof(salt), computed_hash, sizeof(computed_hash))) {
        printf("Login failed.\n");
        flock(fd, LOCK_UN);
        fclose(file);
        return 0;
    }

    authenticated = constant_time_equal(computed_hash, records[user_index].stored_hash);
    if (authenticated) {
        records[user_index].counter = 0;
        records[user_index].lockout_until = 0;
        printf("Login successful!\n");
    } else {
        records[user_index].counter += 1;
        if (records[user_index].counter >= LOCKOUT_THRESHOLD) {
            records[user_index].lockout_until = (long)now + LOCKOUT_SECONDS;
            printf("Login failed.\n");
            printf("Account locked for %d seconds.\n", LOCKOUT_SECONDS);
        } else {
            printf("Login failed.\n");
        }
    }

    if (!save_records(records, count)) {
        printf("Could not persist login state.\n");
        authenticated = 0;
    }

    flock(fd, LOCK_UN);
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

    if (!authenticate(username, password)) {
        return 1;
    }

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
