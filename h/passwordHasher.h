#pragma once
#include <array>
#include <cstdint>
#include <iomanip>
#include <random>
#include <sstream>
#include <string>

namespace PasswordHasher {

    inline std::uint32_t rotateRight(std::uint32_t value, int shift) {
        return (value >> shift) | (value << (32 - shift));
    }

    inline std::string sha256Hex(const std::string& data) {
        static const std::uint32_t constants[64] = {
            0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
            0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
            0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
            0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
            0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
            0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
            0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
            0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2
        };
        std::array<std::uint32_t, 8> state = {
            0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19
        };

        std::string message = data;
        const std::uint64_t bitLength = static_cast<std::uint64_t>(data.size()) * 8;
        message.push_back(static_cast<char>(0x80));
        while (message.size() % 64 != 56)
            message.push_back('\0');
        for (int shift = 56; shift >= 0; shift -= 8)
            message.push_back(static_cast<char>((bitLength >> shift) & 0xff));

        for (std::size_t offset = 0; offset < message.size(); offset += 64) {
            std::uint32_t words[64];
            for (int i = 0; i < 16; ++i) {
                const std::size_t position = offset + static_cast<std::size_t>(i) * 4;
                words[i] = (static_cast<std::uint32_t>(static_cast<unsigned char>(message[position])) << 24)
                    | (static_cast<std::uint32_t>(static_cast<unsigned char>(message[position + 1])) << 16)
                    | (static_cast<std::uint32_t>(static_cast<unsigned char>(message[position + 2])) << 8)
                    | static_cast<std::uint32_t>(static_cast<unsigned char>(message[position + 3]));
            }
            for (int i = 16; i < 64; ++i) {
                const std::uint32_t small0 = rotateRight(words[i - 15], 7) ^ rotateRight(words[i - 15], 18) ^ (words[i - 15] >> 3);
                const std::uint32_t small1 = rotateRight(words[i - 2], 17) ^ rotateRight(words[i - 2], 19) ^ (words[i - 2] >> 10);
                words[i] = words[i - 16] + small0 + words[i - 7] + small1;
            }

            std::array<std::uint32_t, 8> work = state;
            for (int i = 0; i < 64; ++i) {
                const std::uint32_t big1 = rotateRight(work[4], 6) ^ rotateRight(work[4], 11) ^ rotateRight(work[4], 25);
                const std::uint32_t choice = (work[4] & work[5]) ^ (~work[4] & work[6]);
                const std::uint32_t first = work[7] + big1 + choice + constants[i] + words[i];
                const std::uint32_t big0 = rotateRight(work[0], 2) ^ rotateRight(work[0], 13) ^ rotateRight(work[0], 22);
                const std::uint32_t majority = (work[0] & work[1]) ^ (work[0] & work[2]) ^ (work[1] & work[2]);
                const std::uint32_t second = big0 + majority;
                work[7] = work[6];
                work[6] = work[5];
                work[5] = work[4];
                work[4] = work[3] + first;
                work[3] = work[2];
                work[2] = work[1];
                work[1] = work[0];
                work[0] = first + second;
            }
            for (int i = 0; i < 8; ++i)
                state[i] += work[i];
        }

        std::ostringstream hex;
        hex << std::hex << std::setfill('0');
        for (std::uint32_t part : state)
            hex << std::setw(8) << part;
        return hex.str();
    }

    // The password hash is SHA-256 of "salt|password", the same scheme the account files already use.
    inline std::string hashPassword(const std::string& salt, const std::string& password) {
        return sha256Hex(salt + "|" + password);
    }

    // Random identifier in the 8-4-4-4-12 form, used as the per-account salt.
    inline std::string generateSalt() {
        static std::mt19937_64 generator{ std::random_device{}() };
        std::uniform_int_distribution<int> digit(0, 15);
        std::string salt;
        for (int i = 0; i < 32; ++i) {
            if (i == 8 || i == 12 || i == 16 || i == 20)
                salt.push_back('-');
            salt.push_back("0123456789abcdef"[digit(generator)]);
        }
        return salt;
    }

}
