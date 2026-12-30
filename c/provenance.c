#include "provenance.h"
#include <inttypes.h>
#include <openssl/evp.h>
#include <string.h>

static int label(const char *p)
{
    if (!p || !*p) return 0;
    size_t n = 0;
    for (; *p; ++p) {
        if (++n > 64 || !((*p >= 'a' && *p <= 'z') || (*p >= 'A' && *p <= 'Z') ||
            (*p >= '0' && *p <= '9') || strchr("._-", *p))) return 0;
    }
    return 1;
}

static int parent_ok(const char *p)
{
    if (!p) return 0;
    if (!strcmp(p, "-")) return 1;
    for (int i = 0; i < 64; ++i)
        if (!p[i] || !strchr("0123456789abcdef", p[i])) return 0;
    return !p[64];
}

dp_status dp_stamp(FILE *source, const char *dataset, const char *step,
                   const char *parent, char out[DP_CAP])
{
    if (!out) return DP_INVALID;
    *out = 0;
    if (!source || !label(dataset) || !label(step) || !parent_ok(parent)) return DP_INVALID;
    EVP_MD_CTX *ctx = EVP_MD_CTX_new();
    if (!ctx) return DP_DIGEST;
    dp_status result = DP_DIGEST;
    uint64_t bytes = 0, rows = 0;
    unsigned char buf[32768], digest[EVP_MAX_MD_SIZE], last = '\n';
    unsigned length = 0;
    char hex[65];
    if (EVP_DigestInit_ex(ctx, EVP_sha256(), NULL) != 1) goto done;
    for (;;) {
        size_t n = fread(buf, 1, sizeof buf, source);
        if (ferror(source) || (!n && !feof(source))) { result = DP_IO; goto done; }
        if (!n) break;
        if (n > (UINT64_MAX >> 3) - bytes) { result = DP_LIMIT; goto done; }
        bytes += n;
        for (size_t i = 0; i < n; ++i) rows += buf[i] == '\n';
        last = buf[n - 1];
        if (EVP_DigestUpdate(ctx, buf, n) != 1) goto done;
    }
    if (last != '\n') ++rows;
    if (EVP_DigestFinal_ex(ctx, digest, &length) != 1 || length != 32) goto done;
    for (unsigned i = 0; i < length; ++i) {
        static const char alphabet[] = "0123456789abcdef";
        hex[2*i] = alphabet[digest[i] >> 4];
        hex[2*i+1] = alphabet[digest[i] & 15u];
    }
    hex[64] = 0;
    int nout = snprintf(out, DP_CAP, "DP1\t%s\t%s\t%s\t%" PRIu64 "\t%" PRIu64 "\t%s\n",
                        dataset, step, parent, bytes, rows, hex);
    if (nout > 0 && nout < DP_CAP) result = DP_OK;
    else { *out = 0; result = DP_LIMIT; }
done:
    EVP_MD_CTX_free(ctx);
    return result;
}
