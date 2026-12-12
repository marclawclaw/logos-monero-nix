// Wallet2 C ABI calls that monero_c does not have; see logos_wallet2_ext.h.

#include "logos_wallet2_ext.h"

#include <cstdlib>
#include <cstring>
#include <string>
#include <utility>
#include <vector>

#include "wallet/api/wallet2_api.h"

namespace {

// Always a malloc'd copy, as monero_c's strdup'd strings: MONERO_free releases it.
const char* owned(const std::string& s) {
    char* p = static_cast<char*>(std::malloc(s.size() + 1));
    if (p) std::memcpy(p, s.c_str(), s.size() + 1);
    return p;
}

}

extern "C" const char* LOGOS_Wallet_exportSignedKeyImages(void* wallet_ptr, bool all, const char* separator, uint64_t* offset) {
    if (offset) *offset = 0;
    if (!wallet_ptr) return nullptr;
    Monero::Wallet* wallet = reinterpret_cast<Monero::Wallet*>(wallet_ptr);
    std::vector<std::pair<std::string, std::string>> ski;
    uint64_t first = 0;
    try {
        if (!wallet->exportSignedKeyImages(ski, first, all)) return nullptr;
        const std::string sep = separator ? separator : ",";
        std::string out;
        out.reserve(ski.size() * (64 + 1 + 128 + sep.size()));
        for (size_t i = 0; i < ski.size(); ++i) {
            if (i) out += sep;
            out += ski[i].first;
            out += ':';
            out += ski[i].second;
        }
        if (offset) *offset = first;
        return owned(out);
    } catch (...) {
        return nullptr;
    }
}

extern "C" void LOGOS_Wallet_setAllowMismatchedDaemonVersion(void* wallet_ptr, bool allow) {
    if (!wallet_ptr) return;
    reinterpret_cast<Monero::Wallet*>(wallet_ptr)->setAllowMismatchedDaemonVersion(allow);
}
