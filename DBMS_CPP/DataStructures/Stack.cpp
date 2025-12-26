#include "Stack.h"
#include <sstream>
#include <stdexcept>
#include <vector>
#include <algorithm> // для std::reverse
#include <iostream>
#include <type_traits>

// Определение внутренней структуры Node
template<typename T>
struct Stack<T>::Node {
    T data;
    std::unique_ptr<Node> next;
    Node(T val) : data(val), next(nullptr) {}
};

// --- Конструкторы и деструктор ---
template<typename T>
Stack<T>::Stack() : head(nullptr), count(0) {}

template<typename T>
Stack<T>::~Stack() {
    // unique_ptr automatically cleans up the chain
    while(head) {
        head = std::move(head->next);
    }
}

// --- Реализация семантики перемещения ---
template<typename T>
Stack<T>::Stack(Stack&& other) noexcept
    : head(std::move(other.head)), count(other.count) {
    other.count = 0;
}

template<typename T>
Stack<T>& Stack<T>::operator=(Stack&& other) noexcept {
    if (this != &other) {
        head = std::move(other.head);
        count = other.count;
        other.count = 0;
    }
    return *this;
}

// --- Основные методы стека ---
template<typename T>
void Stack<T>::push(const T& value) {
    auto newNode = std::make_unique<Node>(value);
    newNode->next = std::move(head);
    head = std::move(newNode);
    count++;
}

template<typename T>
T Stack<T>::pop() {
    if (empty()) {
        throw std::runtime_error("Stack is empty");
    }
    T value = head->data;
    head = std::move(head->next);
    count--;
    return value;
}

// --- ДОБАВЛЕНА РЕАЛИЗАЦИЯ PEEK ---
template<typename T>
T Stack<T>::peek() const {
    if (empty()) {
        throw std::runtime_error("Stack is empty");
    }
    return head->data;
}
// --- КОНЕЦ ---

template<typename T>
bool Stack<T>::empty() const {
    return head == nullptr;
}

// --- Сериализация и десериализация ---
template<typename T>
std::string Stack<T>::serialize() const {
    std::stringstream ss;
    Node* current = head.get();
    while (current) {
        ss << current->data << (current->next ? " " : "");
        current = current->next.get();
    }
    return ss.str();
}

template<typename T>
void Stack<T>::deserialize(const std::string& str) {
    head.reset(); // Clear the current stack
    count = 0;
    if (str.empty()) return;

    Stack<T> temp_stack;
    std::stringstream ss(str);
    T item;

    // Read all items into a temporary stack
    while (ss >> item) {
        temp_stack.push(item);
    }

    // Move from temp_stack to this, reversing the order
    // to match the original stack structure
    while (!temp_stack.empty()) {
        this->push(temp_stack.pop());
    }
}

template<typename T>
void Stack<T>::serializeBinary(std::ostream& out) const {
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
void Stack<T>::deserializeBinary(std::istream& in) {
    while(head) head = std::move(head->next);
    count = 0;

    size_t size;
    in.read(reinterpret_cast<char*>(&size), sizeof(size));
    std::vector<T> items;
    items.reserve(size);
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
        items.push_back(item);
    }
    for (auto it = items.rbegin(); it != items.rend(); ++it) {
        push(*it);
    }
}

// --- Явное инстанцирование ---
template class Stack<std::string>;

// --- ЭТА СТРОКА ИСПРАВЛЯЕТ ТВОЮ ОШИБКУ ---
template class Stack<int>;