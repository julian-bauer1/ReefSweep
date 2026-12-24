#pragma once
#include <stdint.h>
#include <stddef.h>
struct br_rsa_public_key { uint32_t nlen; };
namespace BearSSL {
class PublicKey {
public:
    explicit PublicKey(const char*) {}
    bool isRSA() const {return true;}
    const br_rsa_public_key* getRSA() const {
        static const br_rsa_public_key key = {256U};
        return &key;
    }
};
class HashSHA256 {};
class SigningVerifier {
public: explicit SigningVerifier(PublicKey*) {}
};
}
