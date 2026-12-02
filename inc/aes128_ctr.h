#ifndef AES128_CTR_H
#define AES128_CTR_H

#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    uint8_t round_keys[176];
    uint8_t nonce_iv[16];
} Aes128CtrCtx_t;

void AES128_CTR_Init(Aes128CtrCtx_t *ctx, const uint8_t key[16], const uint8_t iv[16]);
void AES128_CTR_CryptOffset(const Aes128CtrCtx_t *ctx, uint32_t stream_offset, const uint8_t *in, uint8_t *out, size_t len);

#ifdef __cplusplus
}
#endif

#endif /* AES128_CTR_H */
