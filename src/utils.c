#include "../include/gitlet.h"
#include <errno.h>
#include <stdint.h>
#ifdef _WIN32
#include <direct.h>
#endif

/* SHA1 implementation (without OpenSSL dependency) */
#define SHA1_BLOCK_SIZE 64
#define SHA1_DIGEST_LENGTH 20

typedef struct {
    uint32_t state[5];
    uint64_t count;
    uint8_t buffer[SHA1_BLOCK_SIZE];
} SHA1_CTX;

static void SHA1_Transform(uint32_t state[5], const uint8_t buffer[SHA1_BLOCK_SIZE]) {
    uint32_t a, b, c, d, e;
    uint32_t w[80];
    int i;

    for (i = 0; i < 16; i++) {
        w[i] = (uint32_t)buffer[i * 4] << 24;
        w[i] |= (uint32_t)buffer[i * 4 + 1] << 16;
        w[i] |= (uint32_t)buffer[i * 4 + 2] << 8;
        w[i] |= (uint32_t)buffer[i * 4 + 3];
    }

    for (i = 16; i < 80; i++) {
        w[i] = (w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16]);
        w[i] = (w[i] << 1) | (w[i] >> 31);
    }

    a = state[0];
    b = state[1];
    c = state[2];
    d = state[3];
    e = state[4];

    for (i = 0; i < 20; i++) {
        uint32_t f = (b & c) | ((~b) & d);
        uint32_t k = 0x5A827999;
        uint32_t temp = ((a << 5) | (a >> 27)) + f + e + k + w[i];
        e = d;
        d = c;
        c = (b << 30) | (b >> 2);
        b = a;
        a = temp;
    }

    for (i = 20; i < 40; i++) {
        uint32_t f = b ^ c ^ d;
        uint32_t k = 0x6ED9EBA1;
        uint32_t temp = ((a << 5) | (a >> 27)) + f + e + k + w[i];
        e = d;
        d = c;
        c = (b << 30) | (b >> 2);
        b = a;
        a = temp;
    }

    for (i = 40; i < 60; i++) {
        uint32_t f = (b & c) | (b & d) | (c & d);
        uint32_t k = 0x8F1BBCDC;
        uint32_t temp = ((a << 5) | (a >> 27)) + f + e + k + w[i];
        e = d;
        d = c;
        c = (b << 30) | (b >> 2);
        b = a;
        a = temp;
    }

    for (i = 60; i < 80; i++) {
        uint32_t f = b ^ c ^ d;
        uint32_t k = 0xCA62C1D6;
        uint32_t temp = ((a << 5) | (a >> 27)) + f + e + k + w[i];
        e = d;
        d = c;
        c = (b << 30) | (b >> 2);
        b = a;
        a = temp;
    }

    state[0] += a;
    state[1] += b;
    state[2] += c;
    state[3] += d;
    state[4] += e;
}

static void SHA1_Init(SHA1_CTX *context) {
    context->state[0] = 0x67452301;
    context->state[1] = 0xEFCDAB89;
    context->state[2] = 0x98BADCFE;
    context->state[3] = 0x10325476;
    context->state[4] = 0xC3D2E1F0;
    context->count = 0;
}

static void SHA1_Update(SHA1_CTX *context, const uint8_t *data, size_t len) {
    size_t i, j;

    j = (size_t)(context->count & 63);
    context->count += len;

    if ((j + len) > 63) {
        i = 64 - j;
        memcpy(&context->buffer[j], data, i);
        SHA1_Transform(context->state, context->buffer);
        for (; i + 63 < len; i += 64) {
            SHA1_Transform(context->state, &data[i]);
        }
        j = 0;
    } else {
        i = 0;
    }

    memcpy(&context->buffer[j], &data[i], len - i);
}

static void SHA1_Final(uint8_t digest[SHA1_DIGEST_LENGTH], SHA1_CTX *context) {
    uint8_t bits[8];
    uint32_t index, padLen;
    static const uint8_t PADDING[64] = {
        0x80, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
    };

    for (index = 0; index < 8; index++) {
        bits[index] = (uint8_t)(context->count >> ((7 - index) * 8));
    }

    index = (uint32_t)(context->count & 0x3F);
    padLen = (index < 56) ? (56 - index) : (120 - index);
    SHA1_Update(context, PADDING, padLen);
    SHA1_Update(context, bits, 8);

    for (index = 0; index < SHA1_DIGEST_LENGTH; index++) {
        digest[index] = (uint8_t)(context->state[index >> 2] >> ((3 - (index & 3)) * 8));
    }
}

/* SHA1 hash function */
char* gitlet_sha1(const char *data, size_t length) {
    if (!data || length == 0) {
        return NULL;
    }

    SHA1_CTX ctx;
    uint8_t digest[SHA1_DIGEST_LENGTH];

    SHA1_Init(&ctx);
    SHA1_Update(&ctx, (const uint8_t*)data, length);
    SHA1_Final(digest, &ctx);

    char *hex = malloc(SHA1_LENGTH);
    if (!hex) {
        return NULL;
    }

    for (int i = 0; i < SHA1_DIGEST_LENGTH; i++) {
        sprintf(hex + (i * 2), "%02x", digest[i]);
    }
    hex[SHA1_LENGTH - 1] = '\0';

    return hex;
}

/* Read file content */
char* gitlet_read_file(const char *path, size_t *size) {
    if (!path || !size) {
        return NULL;
    }

    FILE *file = fopen(path, "rb");
    if (!file) {
        return NULL;
    }

    fseek(file, 0, SEEK_END);
    long file_size = ftell(file);
    fseek(file, 0, SEEK_SET);

    if (file_size < 0) {
        fclose(file);
        return NULL;
    }

    char *content = malloc(file_size + 1);
    if (!content) {
        fclose(file);
        return NULL;
    }

    size_t read_size = fread(content, 1, file_size, file);
    fclose(file);

    if (read_size != (size_t)file_size) {
        free(content);
        return NULL;
    }

    content[file_size] = '\0';
    *size = file_size;

    return content;
}

/* Write content to file */
int gitlet_write_file(const char *path, const char *content, size_t size) {    
    if (!path || !content) {
        return -1;
    }

    FILE *file = fopen(path, "wb");
    if (!file) {
        return -1;
    }

    size_t written = fwrite(content, 1, size, file);
    fclose(file);

    return (written == size) ? 0 : -1;
}

/* Check if file exists */
int gitlet_file_exists(const char *path) {
    struct stat st;
    return (stat(path, &st) == 0) && !S_ISDIR(st.st_mode);
}

/* Check if path is a directory */
int gitlet_is_directory(const char *path) {
    struct stat st;
    return (stat(path, &st) == 0) && S_ISDIR(st.st_mode);
}

/* Format timestamp to readable string */
void gitlet_format_time(char *buffer, size_t size, time_t timestamp) {
    struct tm *tm_info = localtime(&timestamp);
    strftime(buffer, size, "%a %b %d %H:%M:%S %Y %z", tm_info);
}

/* Create directory recursively */
int gitlet_mkdir_p(const char *path) {
    char tmp[MAX_PATH];
    char *p = NULL;
    size_t len;

    snprintf(tmp, sizeof(tmp), "%s", path);
    len = strlen(tmp);

    if (tmp[len - 1] == '/') {
        tmp[len - 1] = 0;
    }

    for (p = tmp + 1; *p; p++) {
        if (*p == '/') {
            *p = 0;
            if (!gitlet_is_directory(tmp)) {
#ifdef _WIN32
                _mkdir(tmp);
#else
                mkdir(tmp, 0755);
#endif
            }
            *p = '/';
        }
    }

    if (!gitlet_is_directory(tmp)) {
#ifdef _WIN32
        return _mkdir(tmp);
#else
        return mkdir(tmp, 0755);
#endif
    }

    return 0;
}

/* Copy file from source to destination */
int gitlet_copy_file(const char *src, const char *dst) {
    size_t size;
    char *content = gitlet_read_file(src, &size);
    if (!content) {
        return -1;
    }

    int result = gitlet_write_file(dst, content, size);
    free(content);

    return result;
}

/* Remove file or directory recursively */
int gitlet_remove_recursive(const char *path) {
    if (!gitlet_file_exists(path) && !gitlet_is_directory(path)) {
        return 0;
    }

    if (gitlet_is_directory(path)) {
        DIR *dir = opendir(path);
        if (!dir) {
            return -1;
        }

        struct dirent *entry;
        while ((entry = readdir(dir)) != NULL) {
            if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
                continue;
            }

            char full_path[MAX_PATH];
            snprintf(full_path, sizeof(full_path), "%s/%s", path, entry->d_name);
            gitlet_remove_recursive(full_path);
        }

        closedir(dir);
#ifdef _WIN32
        _rmdir(path);
#else
        rmdir(path);
#endif
    } else {
#ifdef _WIN32
        _unlink(path);
#else
        unlink(path);
#endif
    }

    return 0;
}