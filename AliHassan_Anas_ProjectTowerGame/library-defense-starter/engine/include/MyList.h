// MyList.h — our own doubly linked list (Milestone 3, replaces std::list).
//
// Every item lives in its own Node. A node knows the node before it (prev)
// and the node after it (next). Because of the prev pointer, erase() only has
// to re-connect the neighbours, so it is O(1) and needs no shifting. This is
// the reason the engine uses a list for the pests: pests are removed from the
// middle all the time.
//
// The function names are the same as std::list (push_back, erase, begin, end
// ...) so Game.cpp and the SFML view work with it without any change.
// The iterator only goes forward (++), which is all the engine needs.
#pragma once

#include <cstddef>
#include <iterator>
#include <utility>

namespace lab {

template <typename T>
class List {
    struct Node {
        T value;
        Node* prev;
        Node* next;
        explicit Node(const T& v) : value(v), prev(nullptr), next(nullptr) {}
    };

public:
    // One iterator class for both cases: Iter<T> is a normal iterator,
    // Iter<const T> is the read-only one (used when the list is const).
    template <typename U>
    class Iter {
    public:
        using iterator_category = std::forward_iterator_tag;
        using value_type = T;
        using difference_type = std::ptrdiff_t;
        using pointer = U*;
        using reference = U&;

        Iter() = default;

        reference operator*() const { return node_->value; }
        pointer operator->() const { return &node_->value; }

        Iter& operator++() {          // ++it
            node_ = node_->next;
            return *this;
        }
        Iter operator++(int) {        // it++
            Iter old = *this;
            node_ = node_->next;
            return old;
        }

        bool operator==(const Iter& other) const { return node_ == other.node_; }
        bool operator!=(const Iter& other) const { return node_ != other.node_; }

    private:
        friend class List;
        explicit Iter(Node* n) : node_(n) {}
        Node* node_ = nullptr;        // nullptr means "end()"
    };

    using iterator = Iter<T>;
    using const_iterator = Iter<const T>;

    // ---- the "rule of five": the list owns memory, so it must copy/move/free it properly
    List() = default;

    List(const List& other) {
        for (const T& item : other) push_back(item);
    }

    List(List&& other) noexcept : head_(other.head_), tail_(other.tail_), size_(other.size_) {
        other.head_ = nullptr;
        other.tail_ = nullptr;
        other.size_ = 0;
    }

    // Takes the argument by value, so this one function is both the copy
    // assignment and the move assignment (copy-and-swap).
    List& operator=(List other) {
        swap(other);
        return *this;
    }

    ~List() { clear(); }

    // ---- adding
    void push_back(const T& value) {
        Node* n = new Node(value);
        n->prev = tail_;
        if (tail_ != nullptr) tail_->next = n;
        else head_ = n;               // list was empty
        tail_ = n;
        ++size_;
    }

    void push_front(const T& value) {
        Node* n = new Node(value);
        n->next = head_;
        if (head_ != nullptr) head_->prev = n;
        else tail_ = n;               // list was empty
        head_ = n;
        ++size_;
    }

    // ---- removing
    // Removes the item at pos and returns the iterator of the item after it.
    iterator erase(iterator pos) {
        Node* n = pos.node_;
        Node* after = n->next;

        if (n->prev != nullptr) n->prev->next = n->next;
        else head_ = n->next;         // n was the first node
        if (n->next != nullptr) n->next->prev = n->prev;
        else tail_ = n->prev;         // n was the last node

        delete n;
        --size_;
        return iterator(after);
    }

    void pop_front() { erase(begin()); }

    void clear() {
        while (head_ != nullptr) {
            Node* next = head_->next;
            delete head_;
            head_ = next;
        }
        tail_ = nullptr;
        size_ = 0;
    }

    // ---- looking
    T& front() { return head_->value; }
    const T& front() const { return head_->value; }
    T& back() { return tail_->value; }
    const T& back() const { return tail_->value; }

    bool empty() const { return size_ == 0; }
    std::size_t size() const { return size_; }

    iterator begin() { return iterator(head_); }
    iterator end() { return iterator(nullptr); }
    const_iterator begin() const { return const_iterator(head_); }
    const_iterator end() const { return const_iterator(nullptr); }

    void swap(List& other) {
        std::swap(head_, other.head_);
        std::swap(tail_, other.tail_);
        std::swap(size_, other.size_);
    }

private:
    Node* head_ = nullptr;
    Node* tail_ = nullptr;
    std::size_t size_ = 0;
};

}  // namespace lab
