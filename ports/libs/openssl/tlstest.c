/* OpenSSL self-test for the NT 3.1 SDK toolchain: hashes, a cipher, random
   numbers, an EC key pair with a signature, and a complete TLS 1.3
   connection between a client and a server in this process. The two sides
   exchange their records through memory BIOs; a program that has a
   transport of its own (for example Windows Sockets 1.1) moves the same
   bytes over that transport.

   Exit code 42: all checks passed. */
#include <stdio.h>
#include <string.h>

#include <openssl/bio.h>
#include <openssl/ec.h>
#include <openssl/err.h>
#include <openssl/evp.h>
#include <openssl/rand.h>
#include <openssl/ssl.h>
#include <openssl/x509.h>

static int pass, fail;
#define CHECK(c) do { if (c) ++pass; else { ++fail; printf("FAIL line %d\n", __LINE__); ERR_print_errors_fp(stdout); } } while (0)

static void hex(const unsigned char *data, size_t length, char *out) {
    size_t i;
    for (i = 0; i < length; i++)
        sprintf(out + 2 * i, "%02x", data[i]);
}

static void test_digest(void) {
    unsigned char md[EVP_MAX_MD_SIZE];
    unsigned int length = 0;
    char text[2 * EVP_MAX_MD_SIZE + 1];

    CHECK(EVP_Digest("abc", 3, md, &length, EVP_sha256(), NULL) && length == 32);
    hex(md, length, text);
    CHECK(strcmp(text, "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad") == 0);
    CHECK(EVP_Digest("abc", 3, md, &length, EVP_sha512(), NULL) && length == 64);
    hex(md, 8, text);
    CHECK(strcmp(text, "ddaf35a193617aba") == 0); /* 64-bit arithmetic */
    CHECK(EVP_Digest("abc", 3, md, &length, EVP_sha3_256(), NULL));
    hex(md, 8, text);
    CHECK(strcmp(text, "3a985da74fe225b2") == 0);
}

static void test_cipher(void) {
    static const unsigned char key[32] = "0123456789abcdef0123456789abcdef";
    static const unsigned char iv[12] = "nonce-nonce-";
    static const char message[] = "structured exception handling";
    unsigned char sealed[64], opened[64], tag[16];
    int n = 0, total = 0;
    EVP_CIPHER_CTX *ctx = EVP_CIPHER_CTX_new();

    CHECK(EVP_EncryptInit_ex(ctx, EVP_aes_256_gcm(), NULL, key, iv));
    CHECK(EVP_EncryptUpdate(ctx, sealed, &n, (const unsigned char *)message, sizeof(message)));
    total = n;
    CHECK(EVP_EncryptFinal_ex(ctx, sealed + total, &n));
    total += n;
    CHECK(EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_GCM_GET_TAG, sizeof(tag), tag));

    CHECK(EVP_DecryptInit_ex(ctx, EVP_aes_256_gcm(), NULL, key, iv));
    CHECK(EVP_DecryptUpdate(ctx, opened, &n, sealed, total));
    CHECK(EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_GCM_SET_TAG, sizeof(tag), tag));
    CHECK(EVP_DecryptFinal_ex(ctx, opened + n, &total) > 0);
    CHECK(memcmp(opened, message, sizeof(message)) == 0);

    /* A changed tag must fail. */
    tag[0] ^= 1;
    CHECK(EVP_DecryptInit_ex(ctx, EVP_aes_256_gcm(), NULL, key, iv));
    CHECK(EVP_DecryptUpdate(ctx, opened, &n, sealed, sizeof(message)));
    CHECK(EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_GCM_SET_TAG, sizeof(tag), tag));
    CHECK(EVP_DecryptFinal_ex(ctx, opened + n, &total) <= 0);
    ERR_clear_error();
    EVP_CIPHER_CTX_free(ctx);
}

static void test_random(void) {
    unsigned char a[32], b[32];
    char text[65];

    CHECK(RAND_bytes(a, sizeof(a)) == 1);
    CHECK(RAND_bytes(b, sizeof(b)) == 1);
    CHECK(memcmp(a, b, sizeof(a)) != 0);
    hex(a, sizeof(a), text);
    printf("random: %s\n", text);
}

static EVP_PKEY *make_key(void) {
    return EVP_EC_gen("P-256");
}

static void test_signature(EVP_PKEY *key) {
    static const unsigned char message[] = "Windows NT 3.51";
    unsigned char signature[128];
    size_t length = sizeof(signature);
    EVP_MD_CTX *ctx = EVP_MD_CTX_new();

    CHECK(EVP_DigestSignInit(ctx, NULL, EVP_sha256(), NULL, key));
    CHECK(EVP_DigestSign(ctx, signature, &length, message, sizeof(message)));
    EVP_MD_CTX_reset(ctx);
    CHECK(EVP_DigestVerifyInit(ctx, NULL, EVP_sha256(), NULL, key));
    CHECK(EVP_DigestVerify(ctx, signature, length, message, sizeof(message)) == 1);
    signature[length / 2] ^= 4;
    EVP_MD_CTX_reset(ctx);
    CHECK(EVP_DigestVerifyInit(ctx, NULL, EVP_sha256(), NULL, key));
    CHECK(EVP_DigestVerify(ctx, signature, length, message, sizeof(message)) != 1);
    ERR_clear_error();
    EVP_MD_CTX_free(ctx);
}

static X509 *make_certificate(EVP_PKEY *key) {
    X509 *cert = X509_new();
    X509_NAME *name;

    X509_set_version(cert, 2);
    ASN1_INTEGER_set(X509_get_serialNumber(cert), 1);
    X509_gmtime_adj(X509_getm_notBefore(cert), -3600);
    X509_gmtime_adj(X509_getm_notAfter(cert), 365L * 24 * 3600);
    X509_set_pubkey(cert, key);
    name = X509_get_subject_name(cert);
    X509_NAME_add_entry_by_txt(name, "CN", MBSTRING_ASC, (const unsigned char *)"nt31.test", -1, -1, 0);
    X509_set_issuer_name(cert, name);
    if (!X509_sign(cert, key, EVP_sha256())) {
        X509_free(cert);
        return NULL;
    }
    return cert;
}

/* Moves handshake and data records until neither side makes progress. */
static int pump(SSL *client, SSL *server, int *clientDone, int *serverDone) {
    int progress = 0, r;
    if (!*clientDone) {
        r = SSL_connect(client);
        if (r == 1) { *clientDone = 1; progress = 1; }
        else if (SSL_get_error(client, r) != SSL_ERROR_WANT_READ) return -1;
    }
    if (!*serverDone) {
        r = SSL_accept(server);
        if (r == 1) { *serverDone = 1; progress = 1; }
        else if (SSL_get_error(server, r) != SSL_ERROR_WANT_READ) return -1;
    }
    return progress;
}

static void test_tls(EVP_PKEY *key, X509 *cert) {
    SSL_CTX *serverCtx = SSL_CTX_new(TLS_server_method());
    SSL_CTX *clientCtx = SSL_CTX_new(TLS_client_method());
    SSL *server, *client;
    BIO *clientToServer, *serverToClient;
    int clientDone = 0, serverDone = 0, rounds = 0, r;
    char buffer[64];

    CHECK(serverCtx != NULL && clientCtx != NULL);
    CHECK(SSL_CTX_use_certificate(serverCtx, cert) == 1);
    CHECK(SSL_CTX_use_PrivateKey(serverCtx, key) == 1);
    CHECK(SSL_CTX_set_min_proto_version(clientCtx, TLS1_3_VERSION) == 1);
    CHECK(X509_STORE_add_cert(SSL_CTX_get_cert_store(clientCtx), cert) == 1);
    SSL_CTX_set_verify(clientCtx, SSL_VERIFY_PEER, NULL);

    server = SSL_new(serverCtx);
    client = SSL_new(clientCtx);
    clientToServer = BIO_new(BIO_s_mem());
    serverToClient = BIO_new(BIO_s_mem());
    BIO_set_mem_eof_return(clientToServer, -1);
    BIO_set_mem_eof_return(serverToClient, -1);
    BIO_up_ref(clientToServer);
    BIO_up_ref(serverToClient);
    SSL_set_bio(client, serverToClient, clientToServer);
    SSL_set_bio(server, clientToServer, serverToClient);
    CHECK(SSL_set1_host(client, "nt31.test") == 1);

    while (!(clientDone && serverDone) && rounds++ < 20)
        if (pump(client, server, &clientDone, &serverDone) < 0)
            break;
    CHECK(clientDone && serverDone);
    CHECK(SSL_get_verify_result(client) == X509_V_OK);
    printf("TLS: %s, %s\n", SSL_get_version(client), SSL_get_cipher_name(client));
    CHECK(strcmp(SSL_get_version(client), "TLSv1.3") == 0);

    CHECK(SSL_write(client, "hello from 1993", 16) == 16);
    r = SSL_read(server, buffer, sizeof(buffer));
    CHECK(r == 16 && strcmp(buffer, "hello from 1993") == 0);
    CHECK(SSL_write(server, "hello back", 11) == 11);
    r = SSL_read(client, buffer, sizeof(buffer));
    CHECK(r == 11 && strcmp(buffer, "hello back") == 0);

    SSL_free(client);
    SSL_free(server);
    SSL_CTX_free(clientCtx);
    SSL_CTX_free(serverCtx);
}

int main(void) {
    EVP_PKEY *key;
    X509 *cert;

    setvbuf(stdout, NULL, _IONBF, 0);
    printf("%s\n", OpenSSL_version(OPENSSL_VERSION));
    test_digest();
    test_cipher();
    test_random();
    key = make_key();
    CHECK(key != NULL);
    if (key) {
        test_signature(key);
        cert = make_certificate(key);
        CHECK(cert != NULL);
        if (cert) {
            test_tls(key, cert);
            X509_free(cert);
        }
        EVP_PKEY_free(key);
    }
    printf("tlstest: pass %d fail %d\n", pass, fail);
    return fail == 0 && pass == 43 ? 42 : 1;
}
