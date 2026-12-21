#include "auth.hpp"
#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <stdexcept>
using namespace std;

#if defined(_WIN32)
  #ifndef NOMINMAX
    #define NOMINMAX
  #endif
  #include <windows.h>
  #include <bcrypt.h>
  #pragma comment(lib, "bcrypt.lib")
#elif defined(__APPLE__)
  #include <Security/SecRandom.h>
#elif defined(__linux__)
  #include <sys/random.h>
  #include <errno.h>
#else
  #include <fstream>
#endif

namespace {

template <size_t N>
array<uint8_t, N> random_bytes() {
    array<uint8_t, N> buf{};

#if defined(_WIN32)
    const NTSTATUS status = BCryptGenRandom(
        nullptr,
        buf.data(),
        static_cast<ULONG>(buf.size()),
        BCRYPT_USE_SYSTEM_PREFERRED_RNG
    );
    if (status != 0) {
        throw runtime_error("BCryptGenRandom failed");
    }
#elif defined(__APPLE__)
    if (SecRandomCopyBytes(kSecRandomDefault, buf.size(), buf.data()) != errSecSuccess) {
        throw runtime_error("SecRandomCopyBytes failed");
    }
#elif defined(__linux__)
    size_t offset = 0;
    while (offset < buf.size()) {
        const ssize_t n = ::getrandom(buf.data() + offset, buf.size() - offset, 0);
        if (n < 0) {
            if (errno == EINTR) continue;
            throw runtime_error("getrandom failed");
        }
        offset += static_cast<size_t>(n);
    }
#else
    ifstream urandom("/dev/urandom", ios::binary);
    if (!urandom.read(reinterpret_cast<char*>(buf.data()), static_cast<streamsize>(buf.size()))) {
        throw runtime_error("Failed to read /dev/urandom");
    }
#endif

    return buf;
}

string to_hex(const uint8_t* data, size_t len) {
    static constexpr char kHex[] = "0123456789abcdef";
    string out;
    out.resize(len * 2);
    for (size_t i = 0; i < len; ++i) {
        out[2 * i]     = kHex[(data[i] >> 4) & 0x0F];
        out[2 * i + 1] = kHex[data[i] & 0x0F];
    }
    return out;
}

}

string make_auth_key() {
    constexpr size_t kKeyBytes = 32; // 256
    const auto raw = random_bytes<kKeyBytes>();
    return "ak_" + to_hex(raw.data(), raw.size());
}
