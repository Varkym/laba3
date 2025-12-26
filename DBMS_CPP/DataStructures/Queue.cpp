#include "Queue.h"
#include <stdexcept>
#include <sstream>
#include <iostream>
#include <type_traits>
#include <vector>

// Определение внутреннего узла
template<typename T>
struct Queue<T>::Node {
    T data;
    std::unique_ptr<Node> next;

    Node(const T& val) : data(val), next(nullptr) {}
};

// --- Конструкторы и деструктор ---
template<typename T>
Queue<T>::Queue() : head(nullptr), tail(nullptr), count(0) {}

template<typename T>
Queue<T>::~Queue() = default;

template<typename T>
Queue<T>::Queue(Queue&& other) noexcept = default;

template<typename T>
Queue<T>& Queue<T>::operator=(Queue&& other) noexcept = default;


// --- Публичные методы ---
template<typename T>
void Queue<T>::push(const T& value) {
    auto newNode = std::make_unique<Node>(value);
    Node* newNodePtr = newNode.get();

    if (empty()) {
        head = std::move(newNode);
        tail = newNodePtr;
    } else {
        tail->next = std::move(newNode);
        tail = newNodePtr;
    }
    count++;
}

template<typename T>
T Queue<T>::pop() {
    if (empty()) {
        throw std::runtime_error("Queue is empty");
    }
    T value = head->data;
    head = std::move(head->next);
    count--;

    // Если после удаления очередь стала пустой, нужно сбросить и хвост
    if (empty()) {
        tail = nullptr;
    }

    return value;
}

template<typename T>
bool Queue<T>::empty() const {
    return head == nullptr;
}

template<typename T>
std::string Queue<T>::serialize() const {
    std::stringstream ss;
    Node* current = head.get();
    while (current) {
        ss << current->data << (current->next ? " " : "");
        current = current->next.get();
    }
    return ss.str();
}

template<typename T>
void Queue<T>::deserialize(const std::string& str) {
    head.reset();
    tail = nullptr;
    count = 0;

    if (str.empty()) return;

    std::stringstream ss(str);
    T item;

    while (ss >> item) {
        push(item);
    }
}

template<typename T>
void Queue<T>::serializeBinary(std::ostream& out) const {
    size_t size = count;
    out.write(reinterpret_cast<const char*>(&size), sizeof(size));
    for (Node* curr = head.get(); curr; curr = curr->next.get()) {
        if constexpr (std::is_same_v<T, std::string>) {
            size_t len = curr->data.size();
            out.write(reinterpret_cast<const char*>(&len), sizeof(len));
            out.write(curr->data.c_str(), len);
        } else {
            out.write(reinterpret_cast<const char*>(&curr->data), sizeof(T));
        }
    }
}

template<typename T>
void Queue<T>::deserializeBinary(std::istream& in) {
    head.reset();
    tail = nullptr;
    count = 0;

    size_t size;
    in.read(reinterpret_cast<char*>(&size), sizeof(size));
    for (size_t i = 0; i < size; ++i) {
        T item;
        if constexpr (std::is_same_v<T, std::string>) {
            size_t len;
            in.read(reinterpret_cast<char*>(&len), sizeof(len));
            std::string str(len, '\0');
            in.read(&str[0], len);
            item = str;
        } else {
            in.read(reinterpret_cast<char*>(&item), sizeof(T));
        }
        push(item);
    }
}

template class Queue<std::string>;
template class Queue<int>;
