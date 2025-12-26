#include "HashTableChaining.h"
#include <stdexcept>
#include <sstream>
#include <iostream>

size_t HashTableChaining::manualHash(const std::string& key) const {
    size_t hash = 5381;
    for (char c : key) {
        hash = ((hash << 5) + hash) + c;
    }
    return hash % capacity;
}

HashTableChaining::HashTableChaining(size_t cap) : capacity(cap) {
    table.resize(capacity);
}

void HashTableChaining::put(const std::string& key, const std::string& value) {
    size_t index = manualHash(key);
    for (auto& pair : table[index]) {
        if (pair.first == key) {
            pair.second = value;
            return;
        }
    }
    table[index].push_back({key, value});
}

std::string HashTableChaining::get(const std::string& key) const {
    size_t index = manualHash(key);
    for (const auto& pair : table[index]) {
        if (pair.first == key) {
            return pair.second;
        }
    }
    throw std::out_of_range("Key not found");
}

void HashTableChaining::remove(const std::string& key) {
    size_t index = manualHash(key);
    auto& chain = table[index];
    for (auto it = chain.begin(); it != chain.end(); ++it) {
        if (it->first == key) {
            chain.erase(it);
            return;
        }
    }
}



std::string HashTableChaining::serialize() const {
    std::stringstream ss;
    for (const auto& chain : table) {
        for (const auto& pair : chain) {
            // Формат: "key:value "
            ss << pair.first << ":" << pair.second << " ";
        }
    }
    return ss.str();
}

void HashTableChaining::deserialize(const std::string& str) {
    table.clear();
    table.resize(capacity);
    std::stringstream ss(str);
    std::string pair_str;

    while (ss >> pair_str) {
        size_t colon_pos = pair_str.find(':');
        if (colon_pos == std::string::npos) continue;
        std::string key = pair_str.substr(0, colon_pos);
        std::string value = pair_str.substr(colon_pos + 1);
        put(key, value);
    }
}

void HashTableChaining::serializeBinary(std::ostream& out) const {
    size_t totalElements = 0;
    for (const auto& chain : table) {
        totalElements += chain.size();
    }
    out.write(reinterpret_cast<const char*>(&totalElements), sizeof(totalElements));

    for (const auto& chain : table) {
        for (const auto& pair : chain) {
            size_t keyLen = pair.first.size();
            out.write(reinterpret_cast<const char*>(&keyLen), sizeof(keyLen));
            out.write(pair.first.c_str(), keyLen);

            size_t valLen = pair.second.size();
            out.write(reinterpret_cast<const char*>(&valLen), sizeof(valLen));
            out.write(pair.second.c_str(), valLen);
        }
    }
}

void HashTableChaining::deserializeBinary(std::istream& in) {
    for(auto& chain : table) chain.clear();
    
    size_t totalElements;
    in.read(reinterpret_cast<char*>(&totalElements), sizeof(totalElements));

    for (size_t i = 0; i < totalElements; ++i) {
        size_t keyLen;
        in.read(reinterpret_cast<char*>(&keyLen), sizeof(keyLen));
        std::string key(keyLen, '\0');
        in.read(&key[0], keyLen);

        size_t valLen;
        in.read(reinterpret_cast<char*>(&valLen), sizeof(valLen));
        std::string val(valLen, '\0');
        in.read(&val[0], valLen);

        put(key, val);
    }
}