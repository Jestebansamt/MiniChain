#include "infrastructure/OpenSslSha256.hpp"

#include "infrastructure/OpenSslSupport.hpp"

namespace minichain {

struct OpenSslSha256::Impl {
    openssl::MdPtr md;
    openssl::MdCtxPtr ctx;
};

OpenSslSha256::OpenSslSha256() : impl_(std::make_unique<Impl>()) {
    impl_->md.reset(EVP_MD_fetch(nullptr, "SHA256", nullptr));
    impl_->ctx.reset(EVP_MD_CTX_new());
    if (!impl_->md || !impl_->ctx) {
        openssl::fail("no se pudo inicializar SHA-256");
    }
}

OpenSslSha256::~OpenSslSha256() = default;

Hash32 OpenSslSha256::sha256(const Bytes& data) const {
    Hash32 out{};
    unsigned int length = 0;
    EVP_MD_CTX* ctx = impl_->ctx.get();
    if (EVP_DigestInit_ex2(ctx, impl_->md.get(), nullptr) != 1 ||
        EVP_DigestUpdate(ctx, data.data(), data.size()) != 1 ||
        EVP_DigestFinal_ex(ctx, out.data(), &length) != 1 || length != out.size()) {
        openssl::fail("fallo calculando SHA-256");
    }
    return out;
}

}  // namespace minichain
