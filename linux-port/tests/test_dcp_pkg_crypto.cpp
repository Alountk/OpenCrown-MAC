// dcp_pkg's crypto (tools/dcp_pkg/crypto.h) against published vectors: FIPS 180-2 "abc" (SHA-1, SHA-256), RFC 4231
// case 1 (HMAC-SHA256), FIPS-197 C.1 (AES-128 ECB), SP 800-38A F.2.1/F.2.2 (AES-128 CBC), and a 2048-bit RSA key
// made for this test with OpenSSL (PKCS#1 v1.5). Also the refusals the unpacker relies on. No files, no network.
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "../tools/dcp_pkg/crypto.h"

using namespace osl::crypto;

static int g_fail = 0;
#define CHECK(c) do { if (!(c)) { std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); ++g_fail; } } while (0)

static std::vector<uint8_t> H(const char* hex) {
    std::vector<uint8_t> out;
    for (size_t i = 0; hex[i] && hex[i + 1]; i += 2) {
        unsigned v = 0;
        std::sscanf(hex + i, "%2x", &v);
        out.push_back(uint8_t(v));
    }
    return out;
}

static bool Eq(const uint8_t* got, size_t size, const char* want) {
    const std::vector<uint8_t> w = H(want);
    return w.size() == size && std::memcmp(got, w.data(), size) == 0;
}

static const char kModulus[] =
    "f84a01b298979f8a30ac93c4749fdc7bd31b97f5fe595fc4cd286e175f3adab9df449e75c84cf0d0fa0ced948449a375f7990e951a129d81"
    "610ce7206d5b0db28da2f75bfd8c58f4d102b52c94c4330988f187306fe02d9a48c230f4f1d4484f4b62980afa27e0fd589a6a4114205144"
    "1db913418ff8c4827b8ddc5d68071e39cf4eab6c0bcb422846939489c0ddc74dabcacc688ed1fd39f50db5abbbe1aeb6647ae8d36925b01e"
    "630bbc421f1a79e85dcf6482a58fc5d833c78fb64ae6b36f5be0420a33892f25b9618a92fb9c8da57b811452a4d6db571bf537419ed41d15"
    "5f27b44ef9ca807a299e6b1f8eccc25d683acd1f536a537b36c0036653081073";
static const char kPrime1[] =
    "feb10d36d01e1d6a9f701632f27c96e21ebdc110db9850cfbcf7067064cd02a5980b97498bfbac333eb67b3727cac051f51298771cdaabec"
    "3d591e53c147d25ff8cc095783976a48fea8643b8c5ea763217e0b99f0d365820aa897d754a117952e29279dfaa24d0035da63e2e422a102"
    "a46299114cf213197e0a166f7c3f3dd5";
static const char kPrime2[] =
    "f99088f4099c1ffd7395d8296a39efb67ccda356274aa4a80e11976663ad0974cb9effd6c068f0d1122788dc530cc2964ef1d975afc7eec6"
    "2fb0d58fb5716b0c1d5c8a924089d46e4e2b208c66a2d358c6fbcb01433809af04a2fd10a1850b25bf4ccd6072063225b1cc8c052515f854"
    "de5ad0b18c7195ef0fa8341a15e09127";
static const char kCipher[] =
    "87cad76006c5c0aad65736736063a3c83373068ef95fa8e31241cc0f0775e4df8d876bb89100aaf3e38146a4b808bc94a5ac619adbe5a38a"
    "9e174e5b72d8370b80143cc721ab4e0f7f4f2c67e866b598db9a2c6527e3fba647c1aa577aff027cc166197a0dd02c67ecd7e2bd86d23a29"
    "ea9b0d12bdc1881e52d080558f69fe205648cc11484d9c1b5a8954c35b6ad5d0d0350537a0c5ffae9b640b02cab9df00450ac44b9d57fd1d"
    "7a24ff0eed6d8b27138daebb1c9260a1b044fc1f8720abc9053d1c9c05fdd90e26d0309d07f62df7bd488ed279d4b27af45d93320b30c60b"
    "26320c64b63b60ca9cda855f221258d0dbc1966267b427ae7c81f949c065ffc8";

int main() {
    const uint8_t abc[] = {'a', 'b', 'c'};

    uint8_t sha1[20];
    CHECK(Sha1(abc, 3, sha1) && Eq(sha1, 20, "a9993e364706816aba3e25717850c26c9cd0d89d"));

    uint8_t sha256[32];
    CHECK(Sha256(abc, 3, sha256) && Eq(sha256, 32, "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"));

    {
        Sha256Stream stream;
        uint8_t digest[32];
        CHECK(stream.Update(abc, 1) && stream.Update(abc + 1, 2) && stream.Finish(digest) &&
              Eq(digest, 32, "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"));
    }

    {
        const std::vector<uint8_t> key(20, 0x0b);
        const char data[] = "Hi There";
        uint8_t mac[32];
        CHECK(HmacSha256(key.data(), key.size(), reinterpret_cast<const uint8_t*>(data), 8, mac) &&
              Eq(mac, 32, "b0344c61d8db38535ca8afceaf0bf12b881dc200c9833da726e9376c2e32cff7"));
    }

    {
        AesKey ecb;
        std::vector<uint8_t> block = H("00112233445566778899aabbccddeeff");
        CHECK(ecb.Init(AesMode::kEcb, H("000102030405060708090a0b0c0d0e0f").data()));
        CHECK(ecb.Encrypt(block.data(), 16) && Eq(block.data(), 16, "69c4e0d86a7b0430d8cdb78070b4c55a"));
        CHECK(ecb.Decrypt(block.data(), 16) && Eq(block.data(), 16, "00112233445566778899aabbccddeeff"));
        CHECK(!ecb.Encrypt(block.data(), 15));  // not a whole block
    }

    {
        const char plain[] = "6bc1bee22e409f96e93d7e117393172aae2d8a571e03ac9c9eb76fac45af8e51";
        const char cipher[] = "7649abac8119b246cee98e9b12e9197d5086cb9b507219ee95db113a917678b2";
        AesKey cbc;
        std::vector<uint8_t> data = H(plain), iv = H("000102030405060708090a0b0c0d0e0f");
        CHECK(cbc.Init(AesMode::kCbc, H("2b7e151628aed2a6abf7158809cf4f3c").data()));
        CHECK(cbc.Encrypt(data.data(), 32, iv.data()) && Eq(data.data(), 32, cipher));
        iv = H("000102030405060708090a0b0c0d0e0f");
        CHECK(cbc.Decrypt(data.data(), 32, iv.data()) && Eq(data.data(), 32, plain));
        CHECK(!cbc.Decrypt(data.data(), 32));  // CBC needs an IV
    }

    {
        AesKey none;
        uint8_t block[16] = {};
        CHECK(!none.Encrypt(block, 16));  // no key yet
    }

    {
        std::vector<uint8_t> message;
        const std::vector<uint8_t> n = H(kModulus), p = H(kPrime1), q = H(kPrime2);
        std::vector<uint8_t> c = H(kCipher);
        CHECK(n.size() == 256 && p.size() == 128 && q.size() == 128 && c.size() == 256);
        CHECK(RsaDecryptPkcs1(n.data(), p.data(), q.data(), c.data(), message) &&
              std::string(message.begin(), message.end()) == "OpenCrown dcp_pkg test");
        c[255] ^= 1;  // no longer decrypts to a PKCS#1 v1.5 block
        CHECK(!RsaDecryptPkcs1(n.data(), p.data(), q.data(), c.data(), message));
    }

    if (g_fail) {
        std::printf("%d failure(s)\n", g_fail);
        return 1;
    }
    std::printf("dcp_pkg crypto: all passed\n");
    return 0;
}
