#include <openssl/bio.h>
#include <openssl/err.h>
#include <openssl/evp.h>
#include <openssl/pem.h>
#include <openssl/sha.h>
#include <openssl/x509.h>
#include <openssl/x509_vfy.h>
#include <openssl/x509v3.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_PATH 512
#define MAX_CHECKSUM 128
#define BUFFER_SIZE 4096

static void fail(const char *message) {
    fprintf(stderr, "Update rejected: %s\n", message);
}

static int file_exists(const char *path) {
    FILE *file = fopen(path, "rb");
    if (file == NULL) {
        return 0;
    }
    fclose(file);
    return 1;
}

static int join_path(char *dest, size_t dest_size, const char *dir, const char *name) {
    int written = snprintf(dest, dest_size, "%s/%s", dir, name);
    return written > 0 && (size_t)written < dest_size;
}

static int load_file(const char *path, unsigned char **data, size_t *length) {
    FILE *file = fopen(path, "rb");
    long size;

    if (file == NULL) {
        return 0;
    }
    if (fseek(file, 0, SEEK_END) != 0) {
        fclose(file);
        return 0;
    }
    size = ftell(file);
    if (size < 0) {
        fclose(file);
        return 0;
    }
    rewind(file);

    *data = malloc((size_t)size + 1);
    if (*data == NULL) {
        fclose(file);
        return 0;
    }
    if (fread(*data, 1, (size_t)size, file) != (size_t)size) {
        free(*data);
        fclose(file);
        return 0;
    }
    fclose(file);
    *length = (size_t)size;
    return 1;
}

static int cert_has_code_signing(X509 *cert) {
    EXTENDED_KEY_USAGE *eku = X509_get_ext_d2i(cert, NID_ext_key_usage, NULL, NULL);
    int found = 0;

    if (eku == NULL) {
        return 0;
    }

    for (int i = 0; i < sk_ASN1_OBJECT_num(eku); i++) {
        if (OBJ_obj2nid(sk_ASN1_OBJECT_value(eku, i)) == NID_code_sign) {
            found = 1;
            break;
        }
    }

    EXTENDED_KEY_USAGE_free(eku);
    return found;
}

static int verify_certificate(const char *ca_path, const char *cert_path, X509 **update_cert) {
    FILE *ca_file;
    FILE *cert_file;
    X509 *ca_cert;
    X509 *cert;
    X509_STORE *store;
    X509_STORE_CTX *store_ctx;
    int ok = 0;

    ca_file = fopen(ca_path, "r");
    cert_file = fopen(cert_path, "r");
    if (ca_file == NULL || cert_file == NULL) {
        if (ca_file != NULL) {
            fclose(ca_file);
        }
        if (cert_file != NULL) {
            fclose(cert_file);
        }
        fail("unable to open root CA or software-update certificate");
        return 0;
    }

    ca_cert = PEM_read_X509(ca_file, NULL, NULL, NULL);
    cert = PEM_read_X509(cert_file, NULL, NULL, NULL);
    fclose(ca_file);
    fclose(cert_file);

    if (ca_cert == NULL || cert == NULL) {
        fail("unable to parse certificate files");
        X509_free(ca_cert);
        X509_free(cert);
        return 0;
    }

    if (X509_cmp_timeframe(NULL, X509_get0_notBefore(cert), X509_get0_notAfter(cert)) != 0) {
        fail("software-update certificate is expired or not yet valid");
        X509_free(ca_cert);
        X509_free(cert);
        return 0;
    }

    store = X509_STORE_new();
    store_ctx = X509_STORE_CTX_new();
    if (store == NULL || store_ctx == NULL ||
        X509_STORE_add_cert(store, ca_cert) != 1 ||
        X509_STORE_CTX_init(store_ctx, store, cert, NULL) != 1) {
        fail("unable to initialize certificate verification");
        X509_STORE_CTX_free(store_ctx);
        X509_STORE_free(store);
        X509_free(ca_cert);
        X509_free(cert);
        return 0;
    }

    if (X509_verify_cert(store_ctx) != 1) {
        fail("software-update certificate is not trusted by the root CA");
    } else if (!cert_has_code_signing(cert)) {
        fail("software-update certificate is not valid for code signing");
    } else {
        ok = 1;
        *update_cert = cert;
        cert = NULL;
    }

    X509_STORE_CTX_free(store_ctx);
    X509_STORE_free(store);
    X509_free(ca_cert);
    X509_free(cert);
    return ok;
}

static int verify_signature(X509 *cert, const char *bin_path, const char *sig_path) {
    EVP_PKEY *pubkey = X509_get_pubkey(cert);
    EVP_MD_CTX *ctx = NULL;
    unsigned char *bin = NULL;
    unsigned char *sig = NULL;
    size_t bin_len = 0;
    size_t sig_len = 0;
    int ok = 0;

    if (pubkey == NULL) {
        fail("unable to extract public key from software-update certificate");
        return 0;
    }

    if (!load_file(bin_path, &bin, &bin_len) || !load_file(sig_path, &sig, &sig_len)) {
        fail("unable to read software binary or signature");
        EVP_PKEY_free(pubkey);
        free(bin);
        free(sig);
        return 0;
    }

    ctx = EVP_MD_CTX_new();
    if (ctx == NULL ||
        EVP_DigestVerifyInit(ctx, NULL, EVP_sha256(), NULL, pubkey) != 1 ||
        EVP_DigestVerifyUpdate(ctx, bin, bin_len) != 1) {
        fail("unable to initialize signature verification");
    } else if (EVP_DigestVerifyFinal(ctx, sig, sig_len) != 1) {
        fail("digital signature verification failed");
    } else {
        ok = 1;
    }

    EVP_MD_CTX_free(ctx);
    EVP_PKEY_free(pubkey);
    free(bin);
    free(sig);
    return ok;
}

static int hex_equals(const char *a, const char *b) {
    size_t i;

    if (strlen(a) != strlen(b)) {
        return 0;
    }
    for (i = 0; a[i] != '\0'; i++) {
        char ca = a[i];
        char cb = b[i];
        if (ca >= 'A' && ca <= 'F') {
            ca = (char)(ca - 'A' + 'a');
        }
        if (cb >= 'A' && cb <= 'F') {
            cb = (char)(cb - 'A' + 'a');
        }
        if (ca != cb) {
            return 0;
        }
    }
    return 1;
}

static int verify_checksum(const char *bin_path, const char *checksum_path) {
    FILE *bin = fopen(bin_path, "rb");
    FILE *checksum_file = fopen(checksum_path, "r");
    EVP_MD_CTX *ctx;
    unsigned char buffer[BUFFER_SIZE];
    unsigned char digest[EVP_MAX_MD_SIZE];
    unsigned int digest_len = 0;
    char computed[SHA256_DIGEST_LENGTH * 2 + 1];
    char expected[MAX_CHECKSUM];
    size_t n;
    int ok = 0;

    if (bin == NULL || checksum_file == NULL) {
        if (bin != NULL) {
            fclose(bin);
        }
        if (checksum_file != NULL) {
            fclose(checksum_file);
        }
        fail("unable to open software binary or checksum file");
        return 0;
    }

    if (fgets(expected, sizeof(expected), checksum_file) == NULL) {
        fail("checksum file is empty or malformed");
        fclose(bin);
        fclose(checksum_file);
        return 0;
    }
    fclose(checksum_file);

    expected[strcspn(expected, " \t\r\n")] = '\0';
    if (strlen(expected) != SHA256_DIGEST_LENGTH * 2) {
        fail("checksum file does not contain a SHA-256 hex digest");
        fclose(bin);
        return 0;
    }

    ctx = EVP_MD_CTX_new();
    if (ctx == NULL || EVP_DigestInit_ex(ctx, EVP_sha256(), NULL) != 1) {
        fail("unable to initialize checksum calculation");
        EVP_MD_CTX_free(ctx);
        fclose(bin);
        return 0;
    }

    while ((n = fread(buffer, 1, sizeof(buffer), bin)) > 0) {
        if (EVP_DigestUpdate(ctx, buffer, n) != 1) {
            fail("checksum calculation failed");
            EVP_MD_CTX_free(ctx);
            fclose(bin);
            return 0;
        }
    }
    fclose(bin);

    if (EVP_DigestFinal_ex(ctx, digest, &digest_len) != 1 || digest_len != SHA256_DIGEST_LENGTH) {
        fail("checksum calculation failed");
        EVP_MD_CTX_free(ctx);
        return 0;
    }
    EVP_MD_CTX_free(ctx);

    for (unsigned int i = 0; i < digest_len; i++) {
        sprintf(computed + (i * 2), "%02x", digest[i]);
    }
    computed[digest_len * 2] = '\0';

    if (!hex_equals(computed, expected)) {
        fail("checksum mismatch");
        return 0;
    }

    ok = 1;
    return ok;
}

int main(int argc, char **argv) {
    const char *update_dir = (argc > 1) ? argv[1] : ".";
    const char *ca_path = (argc > 2) ? argv[2] : "rootCA.crt";
    char cert_path[MAX_PATH];
    char bin_path[MAX_PATH];
    char sig_path[MAX_PATH];
    char checksum_path[MAX_PATH];
    X509 *update_cert = NULL;

    OPENSSL_init_crypto(0, NULL);

    if (!join_path(cert_path, sizeof(cert_path), update_dir, "software_update.crt") ||
        !join_path(bin_path, sizeof(bin_path), update_dir, "software_update.bin") ||
        !join_path(sig_path, sizeof(sig_path), update_dir, "software_update.sig") ||
        !join_path(checksum_path, sizeof(checksum_path), update_dir, "checksum.txt")) {
        fail("update path is too long");
        return 1;
    }

    if (!file_exists(ca_path)) {
        fail("missing root CA certificate");
        return 1;
    }
    if (!file_exists(cert_path)) {
        fail("missing software-update certificate");
        return 1;
    }
    if (!file_exists(bin_path)) {
        fail("missing software update binary");
        return 1;
    }
    if (!file_exists(sig_path)) {
        fail("missing software update signature");
        return 1;
    }
    if (!file_exists(checksum_path)) {
        fail("missing checksum file");
        return 1;
    }

    if (!verify_certificate(ca_path, cert_path, &update_cert)) {
        return 1;
    }
    if (!verify_signature(update_cert, bin_path, sig_path)) {
        X509_free(update_cert);
        return 1;
    }
    if (!verify_checksum(bin_path, checksum_path)) {
        X509_free(update_cert);
        return 1;
    }

    X509_free(update_cert);
    printf("Update accepted: certificate, signature, and checksum verified.\n");
    return 0;
}
