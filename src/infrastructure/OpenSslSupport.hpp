#pragma once

// Uso interno de infrastructure/: punteros RAII para recursos de OpenSSL y errores como excepción.

#include <memory>
#include <stdexcept>
#include <string>

#include <openssl/err.h>
#include <openssl/evp.h>

namespace minichain::openssl {

template <auto FreeFn>
struct FreeWith {
    template <class T>
    void operator()(T* p) const noexcept { FreeFn(p); }
};

using PkeyPtr = std::unique_ptr<EVP_PKEY, FreeWith<&EVP_PKEY_free>>;
using PkeyCtxPtr = std::unique_ptr<EVP_PKEY_CTX, FreeWith<&EVP_PKEY_CTX_free>>;
using MdPtr = std::unique_ptr<EVP_MD, FreeWith<&EVP_MD_free>>;
using MdCtxPtr = std::unique_ptr<EVP_MD_CTX, FreeWith<&EVP_MD_CTX_free>>;

[[noreturn]] inline void fail(const std::string& what) {
    char detail[256] = "sin detalle";
    if (const unsigned long code = ERR_get_error(); code != 0) {
        ERR_error_string_n(code, detail, sizeof detail);
    }
    ERR_clear_error();
    throw std::runtime_error("OpenSSL: " + what + " (" + detail + ")");
}

}  // namespace minichain::openssl
