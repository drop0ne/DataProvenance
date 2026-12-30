#ifndef PROVENANCE_HPP
#define PROVENANCE_HPP
#include <array>
#include <cstdio>
#include <cstdint>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <openssl/evp.h>

namespace provenance {
inline std::string stamp(std::FILE *source, std::string_view dataset, std::string_view step,
                         std::string_view parent = "-") {
    constexpr std::string_view hex = "0123456789abcdef";
    for (const auto label : {dataset, step}) {
        if (label.empty() || label.size() > 64 ||
            label.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789._-")
            != std::string_view::npos) throw std::invalid_argument("invalid DP1 label");
    }
    if (!source || (parent != "-" && (parent.size() != 64 ||
            parent.find_first_not_of(hex) != std::string_view::npos)))
        throw std::invalid_argument("invalid DP1 input or parent");
    std::unique_ptr<EVP_MD_CTX, decltype(&EVP_MD_CTX_free)> ctx(EVP_MD_CTX_new(), EVP_MD_CTX_free);
    if (!ctx || EVP_DigestInit_ex(ctx.get(), EVP_sha256(), nullptr) != 1)
        throw std::runtime_error("digest initialization failed");
    std::array<unsigned char, 32768> buf{};
    std::uint64_t bytes = 0, rows = 0;
    bool terminated = true;
    for (;;) {
        auto n = std::fread(buf.data(), 1, buf.size(), source);
        if (std::ferror(source) || (!n && !std::feof(source)))
            throw std::runtime_error("input failure");
        if (!n) break;
        if (n > (UINT64_MAX >> 3) - bytes) throw std::length_error("file too large");
        bytes += n;
        for (std::size_t i = 0; i < n; ++i) rows += buf[i] == '\n';
        terminated = buf[n - 1] == '\n';
        if (EVP_DigestUpdate(ctx.get(), buf.data(), n) != 1)
            throw std::runtime_error("digest update failed");
    }
    unsigned char hash[EVP_MAX_MD_SIZE];
    unsigned length;
    if (EVP_DigestFinal_ex(ctx.get(), hash, &length) != 1 || length != 32)
        throw std::runtime_error("digest completion failed");
    std::string line = "DP1\t" + std::string(dataset) + "\t" + std::string(step) + "\t"
        + std::string(parent) + "\t" + std::to_string(bytes) + "\t"
        + std::to_string(rows + !terminated) + "\t";
    for (unsigned i = 0; i < length; ++i) {
        line += hex[hash[i] >> 4];
        line += hex[hash[i] & 15u];
    }
    return line + '\n';
}
}
#endif
