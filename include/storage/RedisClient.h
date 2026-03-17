#pragma once

#include <string>
#include <unordered_map>
#include <memory>

namespace storage {

class RedisClient {
public:
    RedisClient(const std::string& host, int port, const std::string& password = "");
    ~RedisClient();
    
    bool connect();
    void disconnect();
    
    bool set(const std::string& key, const std::string& value, int expireSeconds = 0);
    bool get(const std::string& key, std::string& value);
    bool del(const std::string& key);
    
    bool hset(const std::string& key, const std::string& field, const std::string& value);
    bool hget(const std::string& key, const std::string& field, std::string& value);
    bool hdel(const std::string& key, const std::string& field);
    
    bool sadd(const std::string& key, const std::string& member);
    bool srem(const std::string& key, const std::string& member);
    bool sismember(const std::string& key, const std::string& member);
    
    bool publish(const std::string& channel, const std::string& message);
    
private:
    class Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace storage