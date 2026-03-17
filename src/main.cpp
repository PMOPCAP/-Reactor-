#include "reactor/Reactor.h"
#include "network/TcpServer.h"
#include <iostream>
#include <thread>
#include <unordered_map>
#include <vector>
#include <mutex>
#include <string>
#include <sstream>
#include <fstream>
#include <algorithm>

// --- WebSocket 协议支持部分 ---

// 简单的去掩码处理（浏览器发来的数据必须经过此步骤，否则是乱码）
std::string decode_ws_frame(const std::string& frame) {
    if (frame.size() < 6) return "";
    unsigned char second_byte = (unsigned char)frame[1];
    size_t payload_len = second_byte & 0x7F;
    size_t mask_offset = 2;
    if (payload_len == 126) mask_offset = 4;
    else if (payload_len == 127) mask_offset = 10;
    
    unsigned char mask[4] = { (unsigned char)frame[mask_offset], (unsigned char)frame[mask_offset+1], 
                              (unsigned char)frame[mask_offset+2], (unsigned char)frame[mask_offset+3] };
    
    std::string payload = frame.substr(mask_offset + 4);
    for (size_t i = 0; i < payload.size(); i++) {
        payload[i] ^= mask[i % 4];
    }
    return payload;
}

// 封装发送 WebSocket 帧
void send_ws_frame(const network::TcpConnectionPtr& conn, const std::string& msg) {
    std::string frame;
    frame.push_back((char)0x81); // 文本帧标识
    if (msg.size() <= 125) {
        frame.push_back((char)msg.size());
    } else {
        frame.push_back((char)126);
        frame.push_back((char)((msg.size() >> 8) & 0xFF));
        frame.push_back((char)(msg.size() & 0xFF));
    }
    frame += msg;
    conn->send(frame);
}

// --- 你原有的业务辅助函数 ---

std::unordered_map<std::string, std::string> parseJson(const std::string& jsonString) {
    std::unordered_map<std::string, std::string> result;
    std::string s = jsonString;
    while (!s.empty() && (s.front() == '{' || s.front() == ' ')) s.erase(s.begin());
    while (!s.empty() && (s.back() == '}' || s.back() == ' ')) s.pop_back();
    size_t pos = 0;
    while (pos < s.size()) {
        size_t keyStart = s.find('"', pos);
        if (keyStart == std::string::npos) break;
        size_t keyEnd = s.find('"', keyStart + 1);
        if (keyEnd == std::string::npos) break;
        std::string key = s.substr(keyStart + 1, keyEnd - keyStart - 1);
        size_t colonPos = s.find(':', keyEnd);
        if (colonPos == std::string::npos) break;
        size_t valueStart = colonPos + 1;
        while (valueStart < s.size() && (s[valueStart] == ' ' || s[valueStart] == '"')) {
            if (s[valueStart] == '"') break;
            valueStart++;
        }
        size_t valueEnd = valueStart;
        if (valueEnd < s.size() && s[valueEnd] == '"') {
            valueEnd = s.find('"', valueEnd + 1);
            if (valueEnd == std::string::npos) valueEnd = s.size();
            std::string value = s.substr(valueStart + 1, valueEnd - valueStart - 1);
            result[key] = value;
            pos = valueEnd + 1;
        } else {
            while (valueEnd < s.size() && s[valueEnd] != ',' && s[valueEnd] != '}') valueEnd++;
            std::string value = s.substr(valueStart, valueEnd - valueStart);
            while (!value.empty() && (value.back() == ' ' || value.back() == ',')) value.pop_back();
            result[key] = value;
            pos = valueEnd + 1;
        }
    }
    return result;
}

std::string generateJson(const std::unordered_map<std::string, std::string>& data) {
    std::stringstream ss;
    ss << "{";
    bool first = true;
    for (const auto& pair : data) {
        if (!first) ss << ",";
        ss << "\"" << pair.first << "\":\"" << pair.second << "\"";
        first = false;
    }
    ss << "}";
    return ss.str();
}

std::string generateJsonWithArray(const std::string& type, const std::vector<std::string>& users) {
    std::stringstream ss;
    ss << "{\"type\":\"" << type << "\",\"users\":[";
    bool first = true;
    for (const auto& user : users) {
        if (!first) ss << ",";
        ss << "\"" << user << "\"";
        first = false;
    }
    ss << "]}";
    return ss.str();
}

std::string generateUserJoinedJson(const std::string& username, const std::vector<std::string>& users) {
    std::stringstream ss;
    ss << "{\"type\":\"userJoined\",\"username\":\"" << username << "\",\"users\":[";
    bool first = true;
    for (const auto& user : users) {
        if (!first) ss << ",";
        ss << "\"" << user << "\"";
        first = false;
    }
    ss << "]}";
    return ss.str();
}

std::string generateMessageJson(const std::string& sender, const std::string& content) {
    std::stringstream ss;
    ss << "{\"type\":\"message\",\"sender\":\"" << sender << "\",\"content\":\"" << content << "\"}";
    return ss.str();
}

// --- 业务类 (UserManager 和 SimpleUserStore 保持不变) ---
class SimpleUserStore {
public:
    explicit SimpleUserStore(const std::string& file) : file_(file) { load(); }
    bool registerUser(const std::string& u, const std::string& p, std::string& r) {
        std::lock_guard<std::mutex> lock(mutex_);
        if (users_.count(u)) { r = "用户已存在"; return false; }
        users_[u] = p; save(); return true;
    }
    bool validateUser(const std::string& u, const std::string& p, std::string& r) {
        std::lock_guard<std::mutex> lock(mutex_);
        if (users_.find(u) == users_.end() || users_[u] != p) { r = "用户名或密码错误"; return false; }
        return true;
    }
private:
    void load() { std::ifstream in(file_); std::string l; while(std::getline(in, l)) { auto p = l.find(':'); if(p!=std::string::npos) users_[l.substr(0,p)] = l.substr(p+1); } }
    void save() { std::ofstream out(file_, std::ios::trunc); for(auto& kv : users_) out << kv.first << ":" << kv.second << "\n"; }
    std::string file_; std::unordered_map<std::string, std::string> users_; std::mutex mutex_;
};

class UserManager {
public:
    void addUser(const std::string& name, const network::TcpConnectionPtr& conn) { std::lock_guard<std::mutex> lock(mutex_); users_[name] = conn; }
    void removeConnection(const network::TcpConnectionPtr& conn) { std::lock_guard<std::mutex> lock(mutex_); for(auto it=users_.begin(); it!=users_.end(); ) { if(it->second == conn) it=users_.erase(it); else ++it; } }
    std::vector<std::string> getOnlineUsers() { std::lock_guard<std::mutex> lock(mutex_); std::vector<std::string> v; for(auto& u : users_) v.push_back(u.first); return v; }
    void broadcastMessage(const std::string& msg, const std::string& exclude = "") {
        std::lock_guard<std::mutex> lock(mutex_);
        for(auto& u : users_) if(u.first != exclude) send_ws_frame(u.second, msg);
    }
private:
    std::unordered_map<std::string, network::TcpConnectionPtr> users_;
    std::mutex mutex_;
};

// --- Main 主程序 ---
int main() {
    reactor::Reactor reactor(4);
    network::TcpServer server(&reactor, "0.0.0.0", 8080);
    UserManager userManager;
    SimpleUserStore userStore("users.db");
    std::unordered_map<std::string, bool> handshaked;

    server.setConnectionCallback([&](const network::TcpConnectionPtr& conn) {
        std::cout << "=== New connection: " << conn->name() << " ===" << std::endl;
    });

    server.setMessageCallback([&](const network::TcpConnectionPtr& conn, network::Buffer* buffer) {
        std::string raw = buffer->retrieveAllAsString();
        std::cout << "=== Received (decoded): " << raw << " ===" << std::endl;
        
        if (raw.find("type") == std::string::npos) {
            std::cout << "Invalid JSON, no type field" << std::endl;
            return;
        }
        
        auto data = parseJson(raw);
        if (data.empty()) {
            std::cout << "Failed to parse JSON" << std::endl;
            return;
        }
        
        std::string type = data["type"];
        std::cout << "type = " << type << std::endl;
        
        if (type == "register" || type == "login") {
            std::cout << "Processing " << type << " request" << std::endl;
            std::string r; bool ok = (type == "register") ? userStore.registerUser(data["username"], data["password"], r) : userStore.validateUser(data["username"], data["password"], r);
            std::cout << "Auth result: ok=" << ok << ", reason=" << r << std::endl;
            std::unordered_map<std::string, std::string> res = {{"type", type + "Result"}, {"success", ok ? "true" : "false"}, {"reason", r}};
            std::string jsonStr = generateJson(res);
            std::cout << "Sending response: " << jsonStr << std::endl;
            send_ws_frame(conn, jsonStr);
            if (ok) {
                userManager.addUser(data["username"], conn);
                auto list = userManager.getOnlineUsers();
                send_ws_frame(conn, generateJsonWithArray("onlineUsers", list));
                userManager.broadcastMessage(generateUserJoinedJson(data["username"], list), data["username"]);
            }
        } else if (type == "message") {
            userManager.broadcastMessage(generateMessageJson(data["sender"], data["content"]));
        }
    });

    server.setCloseCallback([&](const network::TcpConnectionPtr& conn) {
        userManager.removeConnection(conn);
        handshaked.erase(conn->name());
    });

    server.start();
    reactor.start();
    return 0;
}