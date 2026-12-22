#include <arpa/inet.h>
#include <errno.h>
#include <netinet/in.h>
#include <openssl/err.h>
#include <openssl/ssl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define PORT 8443
#define BUFFER_SIZE 4096
#define SOFTWARE_FILE "software_update.zip"
#define SERVER_CERT "server.crt"
#define SERVER_KEY "server.key"
#define ROOT_CA_CERT "rootCA.crt"

static void initialize_openssl(void) {
    OPENSSL_init_ssl(0, NULL);
}

static SSL_CTX *create_context(void) {
    SSL_CTX *ctx = SSL_CTX_new(TLS_server_method());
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
    if (SSL_CTX_use_certificate_file(ctx, SERVER_CERT, SSL_FILETYPE_PEM) <= 0 ||
        SSL_CTX_use_PrivateKey_file(ctx, SERVER_KEY, SSL_FILETYPE_PEM) <= 0 ||
        SSL_CTX_check_private_key(ctx) != 1) {
        ERR_print_errors_fp(stderr);
        exit(EXIT_FAILURE);
    }

    if (SSL_CTX_load_verify_locations(ctx, ROOT_CA_CERT, NULL) != 1) {
        ERR_print_errors_fp(stderr);
        exit(EXIT_FAILURE);
    }

    SSL_CTX_set_verify(ctx, SSL_VERIFY_PEER | SSL_VERIFY_FAIL_IF_NO_PEER_CERT, NULL);
    SSL_CTX_set_verify_depth(ctx, 2);
}

static int ssl_write_all(SSL *ssl, const unsigned char *buffer, int length) {
    int sent = 0;

    while (sent < length) {
        int n = SSL_write(ssl, buffer + sent, length - sent);
        if (n <= 0) {
            ERR_print_errors_fp(stderr);
            return -1;
        }
        sent += n;
    }
    return sent;
}

static int handle_client(SSL *ssl) {
    FILE *file = fopen(SOFTWARE_FILE, "rb");
    unsigned char buffer[BUFFER_SIZE];
    size_t bytes;

    if (file == NULL) {
        perror("Unable to open software update package");
        return -1;
    }

    while ((bytes = fread(buffer, 1, sizeof(buffer), file)) > 0) {
        if (ssl_write_all(ssl, buffer, (int)bytes) < 0) {
            fclose(file);
            return -1;
        }
    }

    if (ferror(file)) {
        perror("Unable to read software update package");
        fclose(file);
        return -1;
    }

    fclose(file);
    return 0;
}

int main(void) {
    SSL_CTX *ctx;
    int server_fd;
    struct sockaddr_in addr;
    int opt = 1;

    initialize_openssl();
    ctx = create_context();
    configure_context(ctx);

    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) {
        perror("socket");
        return EXIT_FAILURE;
    }

    if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
        perror("setsockopt");
        close(server_fd);
        return EXIT_FAILURE;
    }

    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(PORT);

    if (bind(server_fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        perror("bind");
        close(server_fd);
        return EXIT_FAILURE;
    }

    if (listen(server_fd, 8) < 0) {
        perror("listen");
        close(server_fd);
        return EXIT_FAILURE;
    }

    printf("Server listening on port %d with mutual TLS 1.3\n", PORT);
    fflush(stdout);

    while (1) {
        struct sockaddr_in client_addr;
        socklen_t len = sizeof(client_addr);
        int client_fd = accept(server_fd, (struct sockaddr *)&client_addr, &len);
        SSL *ssl;

        if (client_fd < 0) {
            perror("accept");
            continue;
        }

        ssl = SSL_new(ctx);
        if (ssl == NULL) {
            ERR_print_errors_fp(stderr);
            close(client_fd);
            continue;
        }

        SSL_set_fd(ssl, client_fd);

        if (SSL_accept(ssl) <= 0) {
            fprintf(stderr, "TLS handshake failed\n");
            ERR_print_errors_fp(stderr);
        } else {
            printf("Authenticated client connected, sending software update package...\n");
            fflush(stdout);
            if (handle_client(ssl) == 0) {
                printf("Software update sent.\n");
            } else {
                printf("Failed to send software update.\n");
            }
            fflush(stdout);
        }

        SSL_shutdown(ssl);
        SSL_free(ssl);
        close(client_fd);
        printf("Listening for new incoming connection...\n");
        fflush(stdout);
    }

    close(server_fd);
    SSL_CTX_free(ctx);
    return 0;
}
