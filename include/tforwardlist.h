#pragma once
#include <cstddef>
#include <iterator>
#include <memory>
#include <new>
#include <stdexcept>
#include <utility>

template<typename T>
class TForwardList {
private:
    struct Node {
        T data;
        Node* next;

        template<typename... Args>
        Node(Node* next_, Args&&... args) : data(std::forward<Args>(args)...), next(next_) {}
    };

    Node* first;
    size_t n;

    //выделяем память сразу под ноду вместе с элементом
    template<typename... Args>
    static Node* create_node(Node* next, Args&&... args) {
        void* raw = ::operator new(sizeof(Node), std::align_val_t{ alignof(Node) });
        try {
            return ::new (raw) Node(next, std::forward<Args>(args)...);
        }
        catch (...) {
            ::operator delete(raw, std::align_val_t{ alignof(Node) });
            throw;
        }
    }

    static void destroy_node(Node* node) noexcept {
        node->~Node(); //вызывает и деструктор T
        ::operator delete(node, std::align_val_t{ alignof(Node) });
    }

public:
    class const_iterator;

    class iterator {
    private:
        friend class TForwardList;
        friend class const_iterator;
        Node* current;

        explicit iterator(Node* node) : current(node) {}

    public:
        using iterator_category = std::forward_iterator_tag; //для std
        using value_type = T;
        using difference_type = std::ptrdiff_t;
        using pointer = T*;
        using reference = T&;

        iterator() : current(nullptr) {}

        T& operator*() const { return current->data; }
        T* operator->() const { return std::addressof(current->data); }

        iterator& operator++() {
            current = current->next;
            return *this;
        }

        iterator operator++(int) {
            iterator tmp = *this;
            ++(*this);
            return tmp;
        }

        friend bool operator==(iterator a, iterator b) { return a.current == b.current; }
        friend bool operator!=(iterator a, iterator b) { return !(a == b); }
    };

    class const_iterator {
    private:
        friend class TForwardList;
        const Node* current;

        explicit const_iterator(const Node* node) : current(node) {}

    public:
        using iterator_category = std::forward_iterator_tag;
        using value_type = T;
        using difference_type = std::ptrdiff_t;
        using pointer = const T*;
        using reference = const T&;

        const_iterator() : current(nullptr) {}
        const_iterator(iterator it) : current(it.current) {}

        const T& operator*() const { return current->data; }
        const T* operator->() const { return std::addressof(current->data); }

        const_iterator& operator++() {
            current = current->next;
            return *this;
        }

        const_iterator operator++(int) {
            const_iterator tmp = *this;
            ++(*this);
            return tmp;
        }

        friend bool operator==(const_iterator a, const_iterator b) { return a.current == b.current; }
        friend bool operator!=(const_iterator a, const_iterator b) { return !(a == b); }
    };

    TForwardList() : first(nullptr), n(0) {}
    TForwardList(const TForwardList& list) : first(nullptr), n(0) {
        Node* last = nullptr; //чтобы сохранить порядок
        const Node* current = list.first;
        try {
            while (current != nullptr) {
                Node* newNode = create_node(nullptr, current->data);
                if (last == nullptr) first = newNode;
                else last->next = newNode;

                last = newNode;
                n += 1;
                current = current->next;
            }
        }
        catch (...) {
            clear();
            throw;
        }
    }
    TForwardList(TForwardList&& list) noexcept : first(list.first), n(list.n) {
        list.first = nullptr;
        list.n = 0;
    }
    ~TForwardList() { clear(); }

    TForwardList& operator=(const TForwardList& list) {
        if (this == &list) return *this;

        TForwardList<T> tmp(list);
        *this = std::move(tmp);

        return *this;
    }

    TForwardList& operator=(TForwardList&& list) noexcept {
        if (this == &list) return *this;

        clear();

        first = list.first;
        n = list.n;

        list.first = nullptr;
        list.n = 0;

        return *this;
    }

    template<typename... Args>
    T& emplace_front(Args&&... args) {
        Node* newNode = create_node(first, std::forward<Args>(args)...);
        first = newNode;
        n += 1;

        return first->data;
    }

    void push_front(const T& a) {
        emplace_front(a);
    }

    void push_front(T&& a) {
        emplace_front(std::move(a));
    }

    void pop_front() {
        if (n == 0) return;

        Node* tmp = first;
        first = first->next;
        destroy_node(tmp);
        n -= 1;
    }

    T& front() {
        if (n == 0) throw std::out_of_range("n = 0");
        return first->data;
    }

    const T& front() const {
        if (n == 0) throw std::out_of_range("n = 0");
        return first->data;
    }

    iterator begin() { return iterator(first); }
    iterator end() { return iterator(nullptr); }
    const_iterator begin() const { return const_iterator(first); }
    const_iterator end() const { return const_iterator(nullptr); }
    
    template<typename... Args>
    iterator emplace_after(iterator pos, Args&&... args) {
        if (pos == end()) throw std::out_of_range("pos = end()");

        Node* newNode = create_node(pos.current->next, std::forward<Args>(args)...);
        pos.current->next = newNode;
        n += 1;

        return iterator(newNode);
    }

    iterator insert_after(iterator pos, const T& a) {
        return emplace_after(pos, a);
    }

    iterator insert_after(iterator pos, T&& a) {
        return emplace_after(pos, std::move(a));
    }

    iterator erase_after(iterator pos) {
        if (pos == end() || pos.current->next == nullptr) return end();

        Node* tmp = pos.current->next;
        pos.current->next = tmp->next;
        destroy_node(tmp);
        n -= 1;

        return iterator(pos.current->next);
    }

    void reverse() noexcept {
        Node* prev = nullptr;
        Node* current = first;
        while (current != nullptr) {
            Node* next = current->next;
            current->next = prev;
            prev = current;
            current = next;
        }
        first = prev;
    }

    bool empty() const { return n == 0; }

    size_t size() const { return n; }

    void clear() {
        while (!empty()) pop_front();
    }
};
