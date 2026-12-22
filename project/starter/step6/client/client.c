#include <arpa/inet.h>
#include <errno.h>
#include <netdb.h>
#include <netinet/in.h>
#include <openssl/err.h>
#include <openssl/ssl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

#define PORT 8443
#define SERVER_HOST "server"
#define BUFFER_SIZE 4096
#define OUTPUT_FILE "received_update.bin"
#define EXTRACT_DIR "update_extracted"
#define CLIENT_CERT "client.crt"
#define CLIENT_KEY "client.key"
#define ROOT_CA_CERT "rootCA.crt"

static void initialize_openssl(void) {
    OPENSSL_init_ssl(0, NULL);
}

static SSL_CTX *create_context(void) {
    SSL_CTX *ctx = SSL_CTX_new(TLS_client_method());
    if (ctx == NULL) {
        ERR_print_errors_fp(stderr);
        exit(EXIT_FAILURE);
    }

    if (SSL_CTX_set_min_proto_version(ctx, TLS1_3_VERSION) != 1 ||
        SSL_CTX_set_max_proto_version(ctx, TLS1_3_VERSION) != 1) {
        ERR_print_errors_fp(stderr);
        SSL_CTX_free(ctx);
        exit(EXIT_FAILURE);
    }

    return ctx;
}

static void configure_context(SSL_CTX *ctx) {
    if (SSL_CTX_use_certificate_file(ctx, CLIENT_CERT, SSL_FILETYPE_PEM) <= 0 ||
        SSL_CTX_use_PrivateKey_file(ctx, CLIENT_KEY, SSL_FILETYPE_PEM) <= 0 ||
        SSL_CTX_check_private_key(ctx) != 1) {
        ERR_print_errors_fp(stderr);
        exit(EXIT_FAILURE);
    }

    if (SSL_CTX_load_verify_locations(ctx, ROOT_CA_CERT, NULL) != 1) {
        ERR_print_errors_fp(stderr);
        exit(EXIT_FAILURE);
    }

    SSL_CTX_set_verify(ctx, SSL_VERIFY_PEER, NULL);
    SSL_CTX_set_verify_depth(ctx, 2);
}

static int receive_file(SSL *ssl) {
    FILE *file = fopen(OUTPUT_FILE, "wb");
    unsigned char buffer[BUFFER_SIZE];
    int bytes;

    if (file == NULL) {
        perror("Unable to open output file");
        return -1;
    }

    while ((bytes = SSL_read(ssl, buffer, sizeof(buffer))) > 0) {
        if (fwrite(buffer, 1, (size_t)bytes, file) != (size_t)bytes) {
            perror("Unable to write received update");
            fclose(file);
            return -1;
        }
    }

    if (bytes < 0) {
        int err = SSL_get_error(ssl, bytes);
        if (err != SSL_ERROR_ZERO_RETURN) {
            ERR_print_errors_fp(stderr);
            fclose(file);
            return -1;
        }
    }

    fclose(file);
    printf("File received and saved as %s\n", OUTPUT_FILE);
    return 0;
}

static int extract_and_verify(void) {
    pid_t pid;
    int status;

    mkdir(EXTRACT_DIR, 0700);

    pid = fork();
    if (pid < 0) {
        perror("fork");
        return -1;
    }
    if (pid == 0) {
        execlp("unzip", "unzip", "-o", OUTPUT_FILE, "-d", EXTRACT_DIR, (char *)NULL);
        perror("unzip");
        _exit(127);
    }
    if (waitpid(pid, &status, 0) < 0 || !WIFEXITED(status) || WEXITSTATUS(status) != 0) {
        fprintf(stderr, "Failed to extract software update archive.\n");
        return -1;
    }

    pid = fork();
    if (pid < 0) {
        perror("fork");
        return -1;
    }
    if (pid == 0) {
        execl("./verify_update", "verify_update", EXTRACT_DIR, ROOT_CA_CERT, (char *)NULL);
        perror("verify_update");
        _exit(127);
    }
    if (waitpid(pid, &status, 0) < 0 || !WIFEXITED(status)) {
        fprintf(stderr, "Update verification failed to run.\n");
        return -1;
    }

    return WEXITSTATUS(status) == 0 ? 0 : -1;
}

int main(void) {
    SSL_CTX *ctx;
    SSL *ssl;
    int client_fd;
    struct addrinfo hints;
    struct addrinfo *result = NULL;
    char port_str[8];
    int rc;

    initialize_openssl();
    ctx = create_context();
    configure_context(ctx);

    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    snprintf(port_str, sizeof(port_str), "%d", PORT);

    rc = getaddrinfo(SERVER_HOST, port_str, &hints, &result);
    if (rc != 0) {
        fprintf(stderr, "getaddrinfo failed: %s\n", gai_strerror(rc));
        SSL_CTX_free(ctx);
        return EXIT_FAILURE;
    }

    client_fd = socket(result->ai_family, result->ai_socktype, result->ai_protocol);
    if (client_fd < 0) {
        perror("socket");
        freeaddrinfo(result);
        SSL_CTX_free(ctx);
        return EXIT_FAILURE;
    }

    printf("Connecting to server %s:%d\n", SERVER_HOST, PORT);
    if (connect(client_fd, result->ai_addr, result->ai_addrlen) != 0) {
        perror("Connection failed");
        close(client_fd);
        freeaddrinfo(result);
        SSL_CTX_free(ctx);
        return EXIT_FAILURE;
    }
    freeaddrinfo(result);

    ssl = SSL_new(ctx);
    if (ssl == NULL) {
        ERR_print_errors_fp(stderr);
        close(client_fd);
        SSL_CTX_free(ctx);
        return EXIT_FAILURE;
    }

    SSL_set_fd(ssl, client_fd);
    SSL_set_tlsext_host_name(ssl, SERVER_HOST);
    if (SSL_set1_host(ssl, SERVER_HOST) != 1) {
        ERR_print_errors_fp(stderr);
        SSL_free(ssl);
        close(client_fd);
        SSL_CTX_free(ctx);
        return EXIT_FAILURE;
    }

    if (SSL_connect(ssl) <= 0) {
        fprintf(stderr, "TLS handshake failed\n");
        ERR_print_errors_fp(stderr);
        SSL_free(ssl);
        close(client_fd);
        SSL_CTX_free(ctx);
        return EXIT_FAILURE;
    }

    if (SSL_get_verify_result(ssl) != X509_V_OK) {
        fprintf(stderr, "Server certificate verification failed: %s\n",
                X509_verify_cert_error_string(SSL_get_verify_result(ssl)));
        SSL_shutdown(ssl);
        SSL_free(ssl);
        close(client_fd);
        SSL_CTX_free(ctx);
        return EXIT_FAILURE;
    }

    printf("TLS handshake succeeded using %s\n", SSL_get_version(ssl));

    if (receive_file(ssl) != 0 || extract_and_verify() != 0) {
        SSL_shutdown(ssl);
        SSL_free(ssl);
        close(client_fd);
        SSL_CTX_free(ctx);
        return EXIT_FAILURE;
    }

    SSL_shutdown(ssl);
    SSL_free(ssl);
    close(client_fd);
    SSL_CTX_free(ctx);
    return EXIT_SUCCESS;
}
