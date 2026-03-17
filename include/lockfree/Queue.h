#pragma once

#include <atomic>
#include <memory>

namespace lockfree {

template <typename T>
class Queue {
public:
    Queue();
    ~Queue();
    
    void push(const T& value);
    void push(T&& value);
    
    bool pop(T& value);
    
    bool empty() const;
    
private:
    struct Node {
        T value;
        std::atomic<Node*> next;
        
        Node(const T& v) : value(v), next(nullptr) {}
        Node(T&& v) : value(std::move(v)), next(nullptr) {}
    };
    
    std::atomic<Node*> head_;
    std::atomic<Node*> tail_;
};

} // namespace lockfree