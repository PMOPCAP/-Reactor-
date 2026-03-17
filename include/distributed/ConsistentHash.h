#pragma once

#include <string>
#include <vector>
#include <unordered_map>
#include <functional>

namespace distributed {

class ConsistentHash {
public:
    using HashFunc = std::function<size_t(const std::string&)>;
    
    explicit ConsistentHash(size_t virtualNodes = 100, HashFunc hashFunc = nullptr);
    
    void addNode(const std::string& node);
    void removeNode(const std::string& node);
    
    std::string getNode(const std::string& key);
    
    size_t nodeCount() const { return nodes_.size(); }
    
private:
    size_t getHash(const std::string& key) const;
    
    size_t virtualNodes_;
    HashFunc hashFunc_;
    std::unordered_map<size_t, std::string> hashRing_;
    std::vector<size_t> sortedHashes_;
    std::unordered_map<std::string, std::vector<size_t>> nodeVirtualHashes_;
    std::unordered_map<std::string, bool> nodes_;
};

} // namespace distributed