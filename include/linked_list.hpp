#pragma once

#include <cstddef>
#include <utility>

namespace student_system {

// A small hand-written singly linked list used as the system's primary
// data container. It intentionally exposes traversal instead of STL iterators.
template <typename T>
class LinkedList {
private:
    struct Node {
        explicit Node(const T& value, Node* next_node = nullptr)
            : value(value), next(next_node) {}

        T value;
        Node* next;
    };

public:
    LinkedList() = default;

    LinkedList(const LinkedList& other) {
        copy_from(other);
    }

    LinkedList(LinkedList&& other) noexcept
        : head_(other.head_), tail_(other.tail_), size_(other.size_) {
        other.head_ = nullptr;
        other.tail_ = nullptr;
        other.size_ = 0;
    }

    LinkedList& operator=(const LinkedList& other) {
        if (this != &other) {
            LinkedList copy(other);
            swap(copy);
        }
        return *this;
    }

    LinkedList& operator=(LinkedList&& other) noexcept {
        if (this != &other) {
            clear();
            head_ = other.head_;
            tail_ = other.tail_;
            size_ = other.size_;
            other.head_ = nullptr;
            other.tail_ = nullptr;
            other.size_ = 0;
        }
        return *this;
    }

    ~LinkedList() {
        clear();
    }

    void push_back(const T& value) {
        Node* node = new Node(value);
        if (tail_ == nullptr) {
            head_ = node;
            tail_ = node;
        } else {
            tail_->next = node;
            tail_ = node;
        }
        ++size_;
    }

    template <typename Predicate>
    T* find_if(Predicate predicate) {
        for (Node* current = head_; current != nullptr; current = current->next) {
            if (predicate(current->value)) {
                return &current->value;
            }
        }
        return nullptr;
    }

    template <typename Predicate>
    const T* find_if(Predicate predicate) const {
        for (const Node* current = head_; current != nullptr; current = current->next) {
            if (predicate(current->value)) {
                return &current->value;
            }
        }
        return nullptr;
    }

    template <typename Predicate>
    bool remove_if(Predicate predicate) {
        Node* previous = nullptr;
        Node* current = head_;

        while (current != nullptr) {
            if (predicate(current->value)) {
                Node* next = current->next;
                if (previous == nullptr) {
                    head_ = next;
                } else {
                    previous->next = next;
                }
                if (current == tail_) {
                    tail_ = previous;
                }
                delete current;
                --size_;
                return true;
            }
            previous = current;
            current = current->next;
        }
        return false;
    }

    template <typename Compare>
    void sort(Compare compare) {
        if (size_ < 2) {
            return;
        }

        Node* sorted = nullptr;
        Node* current = head_;
        while (current != nullptr) {
            Node* next = current->next;
            Node** position = &sorted;
            while (*position != nullptr && !compare(current->value, (*position)->value)) {
                position = &((*position)->next);
            }
            current->next = *position;
            *position = current;
            current = next;
        }

        head_ = sorted;
        tail_ = sorted;
        while (tail_->next != nullptr) {
            tail_ = tail_->next;
        }
    }

    template <typename Function>
    void for_each(Function function) const {
        for (const Node* current = head_; current != nullptr; current = current->next) {
            function(current->value);
        }
    }

    std::size_t size() const noexcept {
        return size_;
    }

    bool empty() const noexcept {
        return size_ == 0;
    }

    void clear() noexcept {
        while (head_ != nullptr) {
            Node* next = head_->next;
            delete head_;
            head_ = next;
        }
        tail_ = nullptr;
        size_ = 0;
    }

private:
    void copy_from(const LinkedList& other) {
        other.for_each([this](const T& value) { push_back(value); });
    }

    void swap(LinkedList& other) noexcept {
        std::swap(head_, other.head_);
        std::swap(tail_, other.tail_);
        std::swap(size_, other.size_);
    }

    Node* head_ = nullptr;
    Node* tail_ = nullptr;
    std::size_t size_ = 0;
};

}  // namespace student_system
