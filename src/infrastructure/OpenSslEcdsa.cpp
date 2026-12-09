#include "infrastructure/OpenSslEcdsa.hpp"

#include <openssl/core_names.h>
#include <openssl/ec.h>
#include <openssl/params.h>
#include <openssl/x509.h>

#include "infrastructure/OpenSslSupport.hpp"

namespace minichain {

namespace {

using openssl::PkeyCtxPtr;
using openssl::PkeyPtr;

PkeyPtr loadPrivateKey(const Bytes& der) {
    const unsigned char* cursor = der.data();
    PkeyPtr key(d2i_AutoPrivateKey(nullptr, &cursor, static_cast<long>(der.size())));
    if (!key) {
        openssl::fail("clave privada ilegible");
    }
    return key;
}

// nullptr si los bytes no son un punto válido de secp256k1: eso es un fallo de validación, no de infraestructura.
PkeyPtr loadPublicKey(const Bytes& encoded) {
    char group[] = "secp256k1";
    OSSL_PARAM params[] = {
        OSSL_PARAM_construct_utf8_string(OSSL_PKEY_PARAM_GROUP_NAME, group, 0),
        OSSL_PARAM_construct_octet_string(OSSL_PKEY_PARAM_PUB_KEY,
                                          const_cast<unsigned char*>(encoded.data()), encoded.size()),
        OSSL_PARAM_construct_end(),
    };
    PkeyCtxPtr ctx(EVP_PKEY_CTX_new_from_name(nullptr, "EC", nullptr));
    if (!ctx || EVP_PKEY_fromdata_init(ctx.get()) <= 0) {
        openssl::fail("no se pudo preparar la clave pública");
    }
    EVP_PKEY* raw = nullptr;
    if (EVP_PKEY_fromdata(ctx.get(), &raw, EVP_PKEY_PUBLIC_KEY, params) <= 0) {
        ERR_clear_error();
        return nullptr;
    }
    return PkeyPtr(raw);
}

}  // namespace

KeyPair OpenSslEcdsa::generateKeyPair() const {
    PkeyPtr key(EVP_EC_gen("secp256k1"));
    if (!key) {
        openssl::fail("no se pudo generar el par de claves");
    }
    if (EVP_PKEY_set_utf8_string_param(key.get(), OSSL_PKEY_PARAM_EC_POINT_CONVERSION_FORMAT, "compressed") <= 0) {
        openssl::fail("no se pudo fijar el formato comprimido");
    }

    std::size_t pubLength = 0;
    if (EVP_PKEY_get_octet_string_param(key.get(), OSSL_PKEY_PARAM_PUB_KEY, nullptr, 0, &pubLength) <= 0) {
        openssl::fail("no se pudo leer la clave pública");
    }
    Bytes publicKey(pubLength);
    if (EVP_PKEY_get_octet_string_param(key.get(), OSSL_PKEY_PARAM_PUB_KEY, publicKey.data(),
                                        publicKey.size(), &pubLength) <= 0) {
        openssl::fail("no se pudo leer la clave pública");
    }
    publicKey.resize(pubLength);

    const int derLength = i2d_PrivateKey(key.get(), nullptr);
    if (derLength <= 0) {
        openssl::fail("no se pudo serializar la clave privada");
    }
    Bytes privateKey(static_cast<std::size_t>(derLength));
    unsigned char* cursor = privateKey.data();
    if (i2d_PrivateKey(key.get(), &cursor) != derLength) {
        openssl::fail("no se pudo serializar la clave privada");
    }

    return KeyPair{std::move(privateKey), std::move(publicKey)};
}

Bytes OpenSslEcdsa::sign(const Bytes& privateKey, const Hash32& digest) const {
    PkeyPtr key = loadPrivateKey(privateKey);
    PkeyCtxPtr ctx(EVP_PKEY_CTX_new_from_pkey(nullptr, key.get(), nullptr));
    if (!ctx || EVP_PKEY_sign_init(ctx.get()) <= 0) {
        openssl::fail("no se pudo preparar la firma");
    }
    std::size_t length = 0;
    if (EVP_PKEY_sign(ctx.get(), nullptr, &length, digest.data(), digest.size()) <= 0) {
        openssl::fail("no se pudo firmar");
    }
    Bytes signature(length);
    if (EVP_PKEY_sign(ctx.get(), signature.data(), &length, digest.data(), digest.size()) <= 0) {
        openssl::fail("no se pudo firmar");
    }
    signature.resize(length);
    return signature;
}

bool OpenSslEcdsa::verify(const Bytes& publicKey, const Hash32& digest, const Bytes& signature) const {
    if (signature.empty()) {
        return false;
    }
    PkeyPtr key = loadPublicKey(publicKey);
    if (!key) {
        return false;
    }
    PkeyCtxPtr ctx(EVP_PKEY_CTX_new_from_pkey(nullptr, key.get(), nullptr));
    if (!ctx || EVP_PKEY_verify_init(ctx.get()) <= 0) {
        openssl::fail("no se pudo preparar la verificación");
    }
    const int result = EVP_PKEY_verify(ctx.get(), signature.data(), signature.size(), digest.data(), digest.size());
    if (result != 1) {
        ERR_clear_error();  // firma malformada o que no corresponde: fallo de validación
    }
    return result == 1;
}

}  // namespace minichain
