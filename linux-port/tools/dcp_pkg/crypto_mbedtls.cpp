// crypto.h on Mbed TLS (mbedcrypto), which CMake fetches and builds with the rest of the tree: no OpenSSL needed, and the
// library follows the build's macOS deployment target. Same contract as crypto_openssl.cpp, which it replaces on macOS.
#include "crypto.h"

#include <mbedtls/aes.h>
#include <mbedtls/bignum.h>
#include <mbedtls/md.h>
#include <mbedtls/sha1.h>
#include <mbedtls/sha256.h>

#include <cstring>

namespace osl::crypto {
namespace {

struct BigNumber {
    mbedtls_mpi value;
    BigNumber() { mbedtls_mpi_init(&value); }
    ~BigNumber() { mbedtls_mpi_free(&value); }
    BigNumber(const BigNumber&) = delete;
    BigNumber& operator=(const BigNumber&) = delete;
};

} // namespace

bool Sha1(const uint8_t* data, size_t size, uint8_t (&digest)[20]) { return mbedtls_sha1(data, size, digest) == 0; }

bool Sha256(const uint8_t* data, size_t size, uint8_t (&digest)[32]) {
    return mbedtls_sha256(data, size, digest, 0) == 0;
}

bool HmacSha256(const uint8_t* key, size_t key_size, const uint8_t* data, size_t size, uint8_t (&digest)[32]) {
    const mbedtls_md_info_t* sha256 = mbedtls_md_info_from_type(MBEDTLS_MD_SHA256);
    return sha256 && mbedtls_md_hmac(sha256, key, key_size, data, size, digest) == 0;
}

struct Sha256Stream::Impl {
    mbedtls_sha256_context context;
    bool ok = false;
};

Sha256Stream::Sha256Stream() : impl_(new Impl) {
    mbedtls_sha256_init(&impl_->context);
    impl_->ok = mbedtls_sha256_starts(&impl_->context, 0) == 0;
}

Sha256Stream::~Sha256Stream() { mbedtls_sha256_free(&impl_->context); }

bool Sha256Stream::Update(const void* data, size_t size) {
    return impl_->ok && mbedtls_sha256_update(&impl_->context, static_cast<const unsigned char*>(data), size) == 0;
}

bool Sha256Stream::Finish(uint8_t (&digest)[32]) {
    return impl_->ok && mbedtls_sha256_finish(&impl_->context, digest) == 0;
}

struct AesKey::Impl {
    AesMode mode = AesMode::kEcb;
    uint8_t key[16] = {};
    bool ready = false;

    bool Run(bool encrypt, uint8_t* data, size_t size, uint8_t* iv) const {
        if (!ready || size % 16 || size > 0x7FFFFFF0u || (mode == AesMode::kCbc && !iv)) {
            return false;
        }
        mbedtls_aes_context context;
        mbedtls_aes_init(&context);
        const int direction = encrypt ? MBEDTLS_AES_ENCRYPT : MBEDTLS_AES_DECRYPT;
        bool ok = (encrypt ? mbedtls_aes_setkey_enc(&context, key, 128) : mbedtls_aes_setkey_dec(&context, key, 128)) == 0;
        if (ok && mode == AesMode::kCbc) {
            ok = mbedtls_aes_crypt_cbc(&context, direction, size, iv, data, data) == 0;
        }
        for (size_t at = 0; ok && mode == AesMode::kEcb && at < size; at += 16) {
            ok = mbedtls_aes_crypt_ecb(&context, direction, data + at, data + at) == 0;
        }
        mbedtls_aes_free(&context);
        return ok;
    }
};

AesKey::AesKey() : impl_(new Impl) {}

AesKey::~AesKey() = default;

bool AesKey::Init(AesMode mode, const uint8_t* key) {
    impl_->mode = mode;
    std::memcpy(impl_->key, key, sizeof(impl_->key));
    impl_->ready = true;
    return true;
}

bool AesKey::Encrypt(uint8_t* data, size_t size, uint8_t* iv) { return impl_->Run(true, data, size, iv); }

bool AesKey::Decrypt(uint8_t* data, size_t size, uint8_t* iv) { return impl_->Run(false, data, size, iv); }

bool RsaDecryptPkcs1(const uint8_t* modulus, const uint8_t* prime1, const uint8_t* prime2, const uint8_t* cipher,
                     std::vector<uint8_t>& message) {
    BigNumber n, p, q, c, d, phi, p1, q1, e, plain;
    uint8_t block[256];
    const bool ok = mbedtls_mpi_read_binary(&n.value, modulus, 256) == 0 &&
                    mbedtls_mpi_read_binary(&p.value, prime1, 128) == 0 &&
                    mbedtls_mpi_read_binary(&q.value, prime2, 128) == 0 &&
                    mbedtls_mpi_read_binary(&c.value, cipher, 256) == 0 && mbedtls_mpi_lset(&e.value, 65537) == 0 &&
                    mbedtls_mpi_sub_int(&p1.value, &p.value, 1) == 0 && mbedtls_mpi_sub_int(&q1.value, &q.value, 1) == 0 &&
                    mbedtls_mpi_mul_mpi(&phi.value, &p1.value, &q1.value) == 0 &&
                    mbedtls_mpi_inv_mod(&d.value, &e.value, &phi.value) == 0 &&
                    mbedtls_mpi_exp_mod(&plain.value, &c.value, &d.value, &n.value, nullptr) == 0 &&
                    mbedtls_mpi_write_binary(&plain.value, block, sizeof(block)) == 0;
    if (!ok || block[0] != 0x00 || block[1] != 0x02) {
        return false;
    }
    size_t at = 2;
    while (at < sizeof(block) && block[at] != 0) {
        ++at;
    }
    if (at < 10 || at >= sizeof(block)) {
        return false;
    }
    message.assign(block + at + 1, block + sizeof(block));
    return true;
}

} // namespace osl::crypto
