#pragma once

#include <string>
#include <utility>

namespace minichain {

// Resultado explícito de una regla de dominio: los eventos necesitan el motivo.
class ValidationResult {
public:
    static ValidationResult ok() { return ValidationResult(true, {}); }
    static ValidationResult fail(std::string reason) { return ValidationResult(false, std::move(reason)); }

    bool isOk() const { return ok_; }
    explicit operator bool() const { return ok_; }
    const std::string& reason() const { return reason_; }

private:
    ValidationResult(bool ok, std::string reason) : ok_(ok), reason_(std::move(reason)) {}
    bool ok_;
    std::string reason_;
};

}  // namespace minichain
