#include "aes128_ctr.h"
#include <string.h>

static const uint8_t sbox[256] = {
    0x63,0x7c,0x77,0x7b,0xf2,0x6b,0x6f,0xc5,0x30,0x01,0x67,0x2b,0xfe,0xd7,0xab,0x76,
    0xca,0x82,0xc9,0x7d,0xfa,0x59,0x47,0xf0,0xad,0xd4,0xa2,0xaf,0x9c,0xa4,0x72,0xc0,
    0xb7,0xfd,0x93,0x26,0x36,0x3f,0xf7,0xcc,0x34,0xa5,0xe5,0xf1,0x71,0xd8,0x31,0x15,
    0x04,0xc7,0x23,0xc3,0x18,0x96,0x05,0x9a,0x07,0x12,0x80,0xe2,0xeb,0x27,0xb2,0x75,
    0x09,0x83,0x2c,0x1a,0x1b,0x6e,0x5a,0xa0,0x52,0x3b,0xd6,0xb3,0x29,0xe3,0x2f,0x84,
    0x53,0xd1,0x00,0xed,0x20,0xfc,0xb1,0x5b,0x6a,0xcb,0xbe,0x39,0x4a,0x4c,0x58,0xcf,
    0xd0,0xef,0xaa,0xfb,0x43,0x4d,0x33,0x85,0x45,0xf9,0x02,0x7f,0x50,0x3c,0x9f,0xa8,
    0x51,0xa3,0x40,0x8f,0x92,0x9d,0x38,0xf5,0xbc,0xb6,0xda,0x21,0x10,0xff,0xf3,0xd2,
    0xcd,0x0c,0x13,0xec,0x5f,0x97,0x44,0x17,0xc4,0xa7,0x7e,0x3d,0x64,0x5d,0x19,0x73,
    0x60,0x81,0x4f,0xdc,0x22,0x2a,0x90,0x88,0x46,0xee,0xb8,0x14,0xde,0x5e,0x0b,0xdb,
    0xe0,0x32,0x3a,0x0a,0x49,0x06,0x24,0x5c,0xc2,0xd3,0xac,0x62,0x91,0x95,0xe4,0x79,
    0xe7,0xc8,0x37,0x6d,0x8d,0xd5,0x4e,0xa9,0x6c,0x56,0xf4,0xea,0x65,0x7a,0xae,0x08,
    0xba,0x78,0x25,0x2e,0x1c,0xa6,0xb4,0xc6,0xe8,0xdd,0x74,0x1f,0x4b,0xbd,0x8b,0x8a,
    0x70,0x3e,0xb5,0x66,0x48,0x03,0xf6,0x0e,0x61,0x35,0x57,0xb9,0x86,0xc1,0x1d,0x9e,
    0xe1,0xf8,0x98,0x11,0x69,0xd9,0x8e,0x94,0x9b,0x1e,0x87,0xe9,0xce,0x55,0x28,0xdf,
    0x8c,0xa1,0x89,0x0d,0xbf,0xe6,0x42,0x68,0x41,0x99,0x2d,0x0f,0xb0,0x54,0xbb,0x16
};

static const uint8_t rcon[11] = {
    0x8d, 0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x40, 0x80, 0x1b, 0x36
};

static uint8_t xtime(uint8_t x)
{
    return (uint8_t)((x << 1U) ^ (((x >> 7U) & 1U) * 0x1bU));
}

static void add_round_key(uint8_t state[16], const uint8_t *rk)
{
    for (uint8_t i = 0U; i < 16U; i++) {
        state[i] ^= rk[i];
    }
}

static void sub_bytes(uint8_t state[16])
{
    for (uint8_t i = 0U; i < 16U; i++) {
        state[i] = sbox[state[i]];
    }
}

static void shift_rows(uint8_t state[16])
{
    uint8_t tmp;
    tmp = state[1];  state[1]  = state[5];  state[5]  = state[9];  state[9]  = state[13]; state[13] = tmp;
    tmp = state[2];  state[2]  = state[10]; state[10] = tmp;
    tmp = state[6];  state[6]  = state[14]; state[14] = tmp;
    tmp = state[15]; state[15] = state[11]; state[11] = state[7];  state[7]  = state[3];  state[3]  = tmp;
}

static void mix_columns(uint8_t state[16])
{
    for (uint8_t c = 0U; c < 4U; c++) {
        uint8_t *col = &state[c * 4U];
        const uint8_t a0 = col[0];
        const uint8_t a1 = col[1];
        const uint8_t a2 = col[2];
        const uint8_t a3 = col[3];
        const uint8_t t  = (uint8_t)(a0 ^ a1 ^ a2 ^ a3);

        col[0] ^= (uint8_t)(t ^ xtime((uint8_t)(a0 ^ a1)));
        col[1] ^= (uint8_t)(t ^ xtime((uint8_t)(a1 ^ a2)));
        col[2] ^= (uint8_t)(t ^ xtime((uint8_t)(a2 ^ a3)));
        col[3] ^= (uint8_t)(t ^ xtime((uint8_t)(a3 ^ a0)));
    }
}

static void aes128_encrypt_block(const uint8_t round_keys[176], const uint8_t in[16], uint8_t out[16])
{
    uint8_t state[16];
    memcpy(state, in, 16U);

    add_round_key(state, &round_keys[0]);

    for (uint8_t round = 1U; round < 10U; round++) {
        sub_bytes(state);
        shift_rows(state);
        mix_columns(state);
        add_round_key(state, &round_keys[(size_t)round * 16U]);
    }

    sub_bytes(state);
    shift_rows(state);
    add_round_key(state, &round_keys[160]);

    memcpy(out, state, 16U);
}

void AES128_CTR_Init(Aes128CtrCtx_t *ctx, const uint8_t key[16], const uint8_t iv[16])
{
    if ((ctx == NULL) || (key == NULL) || (iv == NULL)) {
        return;
    }

    memcpy(ctx->round_keys, key, 16U);
    memcpy(ctx->nonce_iv, iv, 16U);

    for (uint8_t i = 4U; i < 44U; i++) {
        uint8_t tmp[4];
        const size_t prev_off = (size_t)(i - 1U) * 4U;
        tmp[0] = ctx->round_keys[prev_off + 0U];
        tmp[1] = ctx->round_keys[prev_off + 1U];
        tmp[2] = ctx->round_keys[prev_off + 2U];
        tmp[3] = ctx->round_keys[prev_off + 3U];

        if ((i % 4U) == 0U) {
            const uint8_t rot = tmp[0];
            tmp[0] = (uint8_t)(sbox[tmp[1]] ^ rcon[i / 4U]);
            tmp[1] = sbox[tmp[2]];
            tmp[2] = sbox[tmp[3]];
            tmp[3] = sbox[rot];
        }

        const size_t dst_off = (size_t)i * 4U;
        const size_t src_off = (size_t)(i - 4U) * 4U;
        ctx->round_keys[dst_off + 0U] = (uint8_t)(ctx->round_keys[src_off + 0U] ^ tmp[0]);
        ctx->round_keys[dst_off + 1U] = (uint8_t)(ctx->round_keys[src_off + 1U] ^ tmp[1]);
        ctx->round_keys[dst_off + 2U] = (uint8_t)(ctx->round_keys[src_off + 2U] ^ tmp[2]);
        ctx->round_keys[dst_off + 3U] = (uint8_t)(ctx->round_keys[src_off + 3U] ^ tmp[3]);
    }
}

void AES128_CTR_CryptOffset(const Aes128CtrCtx_t *ctx, uint32_t stream_offset, const uint8_t *in, uint8_t *out, size_t len)
{
    if ((ctx == NULL) || (in == NULL) || (out == NULL) || (len == 0U)) {
        return;
    }

    uint32_t block_idx = stream_offset / 16UL;
    size_t   byte_in_blk = (size_t)(stream_offset % 16UL);
    uint8_t  counter[16];
    uint8_t  keystream[16];

    size_t pos = 0U;
    while (pos < len) {
        memcpy(counter, ctx->nonce_iv, 16U);

        /* Add 32-bit block counter to big-endian 128-bit IV tail */
        uint32_t carry = block_idx;
        for (int8_t b = 15; b >= 12; b--) {
            const uint32_t sum = (uint32_t)counter[(uint8_t)b] + (carry & 0xFFUL);
            counter[(uint8_t)b] = (uint8_t)(sum & 0xFFUL);
            carry = (carry >> 8U) + (sum >> 8U);
        }

        aes128_encrypt_block(ctx->round_keys, counter, keystream);

        while ((byte_in_blk < 16U) && (pos < len)) {
            out[pos] = (uint8_t)(in[pos] ^ keystream[byte_in_blk]);
            pos++;
            byte_in_blk++;
        }

        byte_in_blk = 0U;
        block_idx++;
    }
}
