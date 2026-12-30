/* Test-only SHA-256 using Windows CNG; never a Switch link input. */
#pragma once
#include <windows.h>
#include <bcrypt.h>
#include <stdlib.h>

typedef struct {
    BCRYPT_ALG_HANDLE alg;
    BCRYPT_HASH_HANDLE hash;
} Sha256Context;

static void sha256ContextCreate(Sha256Context *ctx) {
    ctx->alg = NULL;
    ctx->hash = NULL;
    if (BCryptOpenAlgorithmProvider(&ctx->alg, BCRYPT_SHA256_ALGORITHM, NULL, 0) < 0 ||
            BCryptCreateHash(ctx->alg, &ctx->hash, NULL, 0, NULL, 0, 0) < 0) abort();
}
static void sha256ContextUpdate(Sha256Context *ctx, const void *p, size_t n) {
    if (BCryptHashData(ctx->hash, (PUCHAR)p, (ULONG)n, 0) < 0) abort();
}
static void sha256ContextGetHash(Sha256Context *ctx, void *out) {
    if (BCryptFinishHash(ctx->hash, (PUCHAR)out, 32, 0) < 0) abort();
    BCryptDestroyHash(ctx->hash);
    BCryptCloseAlgorithmProvider(ctx->alg, 0);
}
