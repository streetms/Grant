#include "crypto/HmacSha256Key.h"
#include "diagnostics/FirmwareErrors.h"

namespace {

constexpr auto algorithm = PSA_ALG_TRUNCATED_MAC(PSA_ALG_HMAC(PSA_ALG_SHA_256), HmacSha256Key::tagSize);

} // namespace

HmacSha256Key::HmacSha256Key(std::span<const std::uint8_t> key) noexcept(false)
{
    if (const auto status = psa_crypto_init(); status != PSA_SUCCESS) {
        throw PsaError{status, "Initialize PSA crypto"};
    }

    auto attributes = psa_key_attributes_init();
    psa_set_key_type(&attributes, PSA_KEY_TYPE_HMAC);
    psa_set_key_algorithm(&attributes, algorithm);
    psa_set_key_usage_flags(&attributes, PSA_KEY_USAGE_SIGN_MESSAGE | PSA_KEY_USAGE_VERIFY_MESSAGE);
    const auto status = psa_import_key(&attributes, key.data(), key.size(), &keyId_);
    if (status != PSA_SUCCESS) {
        throw PsaError{status, "Import HMAC key"};
    }
}

HmacSha256Key::~HmacSha256Key() noexcept
{
    psa_destroy_key(keyId_);
}

bool HmacSha256Key::compute(std::span<const std::uint8_t> message,
                            std::span<std::uint8_t, tagSize> tag) const noexcept
{
    std::size_t written{};
    return psa_mac_compute(keyId_, algorithm, message.data(), message.size(), tag.data(), tag.size(), &written)
        == PSA_SUCCESS;
}

bool HmacSha256Key::verify(std::span<const std::uint8_t> message,
                           std::span<const std::uint8_t, tagSize> tag) const noexcept
{
    return psa_mac_verify(keyId_, algorithm, message.data(), message.size(), tag.data(), tag.size()) == PSA_SUCCESS;
}
