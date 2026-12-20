// MyStack.h — our own stack (Milestone 3, replaces std::stack).
//
// LIFO: the last item pushed is the first one popped. It is a singly linked
// list where we only ever touch the top node, so push, pop and top are all
// O(1). The engine uses it as the undo stack for building/selling posts.
//
// Same function names as std::stack: push, pop, top, empty, size.
#pragma once

#include <cstddef>
#include <utility>

namespace lab {

template <typename T>
class Stack {
    struct Node {
        T value;
        Node* below;   // the node under this one (nullptr at the bottom)
    };

public:
    Stack() = default;

    // Copy: walk from the top to the bottom and build the same chain again.
    Stack(const Stack& other) {
        Node* last = nullptr;   // last node we created (the chain grows downwards)
        for (Node* n = other.top_; n != nullptr; n = n->below) {
            Node* copy = new Node{n->value, nullptr};
            if (last == nullptr) top_ = copy;
            else last->below = copy;
            last = copy;
        }
        size_ = other.size_;
    }

    Stack(Stack&& other) noexcept : top_(other.top_), size_(other.size_) {
        other.top_ = nullptr;
        other.size_ = 0;
    }

    // By value: works as copy assignment and move assignment (copy-and-swap).
    Stack& operator=(Stack other) {
        std::swap(top_, other.top_);
        std::swap(size_, other.size_);
        return *this;
    }

    ~Stack() {
        while (!empty()) pop();
    }

    void push(const T& value) {
        top_ = new Node{value, top_};   // new node points down to the old top
        ++size_;
    }

    // Precondition: the stack is not empty.
    void pop() {
        Node* old = top_;
        top_ = top_->below;
        delete old;
        --size_;
    }

    T& top() { return top_->value; }
    const T& top() const { return top_->value; }

    bool empty() const { return top_ == nullptr; }
    std::size_t size() const { return size_; }

private:
    Node* top_ = nullptr;
    std::size_t size_ = 0;
};

}  // namespace lab
