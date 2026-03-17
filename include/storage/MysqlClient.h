#pragma once

#include <string>
#include <unordered_map>
#include <memory>
#include <vector>

namespace storage {

class MysqlClient {
public:
    struct ResultRow {
        std::unordered_map<std::string, std::string> fields;
    };
    
    MysqlClient(const std::string& host, int port, const std::string& user, const std::string& password, const std::string& database);
    ~MysqlClient();
    
    bool connect();
    void disconnect();
    
    bool execute(const std::string& sql);
    bool query(const std::string& sql, std::vector<ResultRow>& results);
    
    bool beginTransaction();
    bool commit();
    bool rollback();
    
private:
    class Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace storage