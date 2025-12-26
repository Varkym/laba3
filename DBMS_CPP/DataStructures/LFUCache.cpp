#include "LFUCache.h"
#include <sstream>
#include <iostream>

LFUCache::LFUCache(int cap) : capacity(cap), size(0), minFreq(0) {}

void LFUCache::updateFrequency(const std::string& key) {
    int freq = keyToValFreq[key].second;
    auto it = keyToIterator[key];

    // 1. Удаляем ключ из списка старой частоты
    freqToKeys[freq].erase(it);

    // 2. Если список старой частоты опустел и это была minFreq,
    //    увеличиваем minFreq.
    if (freqToKeys[freq].empty() && freq == minFreq) {
        minFreq++;
    }

    // 3. Увеличиваем частоту ключа
    freq++;
    keyToValFreq[key].second = freq;

    // 4. Добавляем ключ в список новой частоты (в конец, т.к. он "recently used")
    freqToKeys[freq].push_back(key);
    keyToIterator[key] = --freqToKeys[freq].end();
}

void LFUCache::evict() {
    if (freqToKeys.empty()) return;

    // 1. Находим ключ для удаления (первый в списке minFreq, т.к. он LRU)
    std::string keyToEvict = freqToKeys[minFreq].front();
    freqToKeys[minFreq].pop_front();

    // 2. Удаляем его из всех карт
    keyToValFreq.erase(keyToEvict);
    keyToIterator.erase(keyToEvict);
}

void LFUCache::internal_set(const std::string& key, const std::string& value, int freq) {
    keyToValFreq[key] = {value, freq};
    freqToKeys[freq].push_back(key);
    keyToIterator[key] = --freqToKeys[freq].end();
    // При десериализации важно правильно установить minFreq
    if (minFreq == 0 || freq < minFreq) {
        minFreq = freq;
    }
    size++;
}

std::string LFUCache::get(const std::string& key) {
    if (keyToValFreq.find(key) == keyToValFreq.end()) {
        return "-1";
    }

    updateFrequency(key);
    return keyToValFreq[key].first;
}

void LFUCache::set(const std::string& key, const std::string& value) {
    if (capacity <= 0) return;

    if (keyToValFreq.find(key) != keyToValFreq.end()) {
        // Ключ уже существует, просто обновляем значение и частоту
        keyToValFreq[key].first = value;
        updateFrequency(key);
    } else {
        // Новый ключ
        if (size >= capacity) {
            // Кэш полон, нужно удалить самый редкий элемент
            evict();
            size--;
        }

        // Добавляем новый элемент с частотой 1
        keyToValFreq[key] = {value, 1};
        freqToKeys[1].push_back(key);
        keyToIterator[key] = --freqToKeys[1].end();
        minFreq = 1; // Сбрасываем minFreq на 1 для нового элемента
        size++;
    }
}

std::string LFUCache::serialize() const {
    std::stringstream ss;
    // 1. Сохраняем ёмкость
    ss << capacity;
    // 2. Сохраняем все тройки (ключ, значение, частота)
    for (const auto& pair : keyToValFreq) {
        const std::string& key = pair.first;
        const std::string& val = pair.second.first;
        int freq = pair.second.second;
        ss << " " << key << " " << val << " " << freq;
    }
    return ss.str();
}

void LFUCache::deserialize(const std::string& str) {
    // 1. Очищаем текущее состояние
    keyToValFreq.clear();
    freqToKeys.clear();
    keyToIterator.clear();
    size = 0;
    minFreq = 0;
    capacity = 0;

    if (str.empty()) return;

    std::stringstream ss(str);

    // 2. Загружаем ёмкость
    ss >> capacity;
    if (capacity <= 0) return;

    // 3. Загружаем тройки (ключ, значение, частота)
    std::string key, val;
    int freq;
    while (ss >> key >> val >> freq) {
        internal_set(key, val, freq);
    }
}

void LFUCache::serializeBinary(std::ostream& out) const {
    out.write(reinterpret_cast<const char*>(&capacity), sizeof(capacity));
    
    size_t count = keyToValFreq.size();
    out.write(reinterpret_cast<const char*>(&count), sizeof(count));

    for (const auto& pair : keyToValFreq) {
        const std::string& key = pair.first;
        const std::string& val = pair.second.first;
        int freq = pair.second.second;

        size_t keyLen = key.size();
        out.write(reinterpret_cast<const char*>(&keyLen), sizeof(keyLen));
        out.write(key.c_str(), keyLen);

        size_t valLen = val.size();
        out.write(reinterpret_cast<const char*>(&valLen), sizeof(valLen));
        out.write(val.c_str(), valLen);

        out.write(reinterpret_cast<const char*>(&freq), sizeof(freq));
    }
}

void LFUCache::deserializeBinary(std::istream& in) {
    keyToValFreq.clear();
    freqToKeys.clear();
    keyToIterator.clear();
    size = 0;
    minFreq = 0;
    capacity = 0;

    in.read(reinterpret_cast<char*>(&capacity), sizeof(capacity));
    
    size_t count;
    in.read(reinterpret_cast<char*>(&count), sizeof(count));

    for (size_t i = 0; i < count; ++i) {
        size_t keyLen;
        in.read(reinterpret_cast<char*>(&keyLen), sizeof(keyLen));
        std::string key(keyLen, '\0');
        in.read(&key[0], keyLen);

        size_t valLen;
        in.read(reinterpret_cast<char*>(&valLen), sizeof(valLen));
        std::string val(valLen, '\0');
        in.read(&val[0], valLen);

        int freq;
        in.read(reinterpret_cast<char*>(&freq), sizeof(freq));

        internal_set(key, val, freq);
    }
}