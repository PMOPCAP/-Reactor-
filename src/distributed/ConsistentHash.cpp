#include "distributed/ConsistentHash.h"
#include <iostream>
#include <functional>
#include <algorithm>

namespace distributed {

ConsistentHash::ConsistentHash(size_t virtualNodes, HashFunc hashFunc)
    : virtualNodes_(virtualNodes),
      hashFunc_(hashFunc ? hashFunc : [](const std::string& key) {
          size_t hash = 0;
          for (char c : key) {
              hash = hash * 31 + c;
          }
          return hash;
      }) {
}

void ConsistentHash::addNode(const std::string& node) {
    if (nodes_.find(node) != nodes_.end()) {
        return;
    }
    
    nodes_[node] = true;
    std::vector<size_t> hashes;
    
    for (size_t i = 0; i < virtualNodes_; ++i) {
        std::string virtualNode = node + "#" + std::to_string(i);
        size_t hash = getHash(virtualNode);
        hashRing_[hash] = node;
        hashes.push_back(hash);
        sortedHashes_.push_back(hash);
    }
    
    nodeVirtualHashes_[node] = hashes;
    std::sort(sortedHashes_.begin(), sortedHashes_.end());
}

void ConsistentHash::removeNode(const std::string& node) {
    if (nodes_.find(node) == nodes_.end()) {
        return;
    }
    
    nodes_.erase(node);
    auto it = nodeVirtualHashes_.find(node);
    if (it != nodeVirtualHashes_.end()) {
        for (size_t hash : it->second) {
            hashRing_.erase(hash);
            auto hashIt = std::find(sortedHashes_.begin(), sortedHashes_.end(), hash);
            if (hashIt != sortedHashes_.end()) {
                sortedHashes_.erase(hashIt);
            }
        }
        nodeVirtualHashes_.erase(it);
    }
}

std::string ConsistentHash::getNode(const std::string& key) {
    if (hashRing_.empty()) {
        return "";
    }
    
    size_t hash = getHash(key);
    auto it = std::lower_bound(sortedHashes_.begin(), sortedHashes_.end(), hash);
    if (it == sortedHashes_.end()) {
        it = sortedHashes_.begin();
    }
    
    return hashRing_[*it];
}

size_t ConsistentHash::getHash(const std::string& key) const {
    return hashFunc_(key);
}

} // namespace distributed