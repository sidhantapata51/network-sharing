// client.cpp
// Simple client to LIST, GET, PUT files
// Compile: g++ -std=c++17 client.cpp -o client

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include <cstring>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

const int PORT = 9000;

ssize_t sendAll(int sock, const char* buf, size_t len) {
    size_t sent = 0;
    while (sent < len) {
        ssize_t n = send(sock, buf + sent, len - sent, 0);
        if (n <= 0) return n;
        sent += n;
    }
    return sent;
}

ssize_t recvAll(int sock, char* buf, size_t len) {
    size_t recvd = 0;
    while (recvd < len) {
        ssize_t n = recv(sock, buf + recvd, len - recvd, 0);
        if (n <= 0) return n;
        recvd += n;
    }
    return recvd;
}

bool readResponse(int sock, std::string &out) {
    uint32_t nlen;
    if (recvAll(sock, (char*)&nlen, 4) <= 0) return false;
    uint32_t len = ntohl(nlen);
    std::vector<char> buf(len+1);
    if (len > 0) {
        if (recvAll(sock, buf.data(), len) <= 0) return false;
    }
    buf[len] = 0;
    out.assign(buf.data(), len);
    return true;
}

int main(int argc, char** argv) {
    if (argc < 3) {
        std::cerr << "Usage: " << argv[0] << " <server-ip> <command> [args]\n"
                  << "Commands:\n LIST\n GET <filename>\n PUT <localfile> <remotename>\n";
        return 1;
    }
    std::string server = argv[1];
    std::ostringstream oss;
    for (int i=2;i<argc;i++){
        if (i>2) oss << ' ';
        oss << argv[i];
    }
    std::string cmd = oss.str();

    int sock = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(PORT);
    inet_pton(AF_INET, server.c_str(), &addr.sin_addr);

    if (connect(sock, (sockaddr*)&addr, sizeof(addr)) < 0) {
        perror("connect");
        return 1;
    }

    // send command string + newline
    std::string cmdsend = cmd + "\n";
    sendAll(sock, cmdsend.c_str(), cmdsend.size());

    if (cmd.rfind("LIST",0) == 0) {
        std::string resp;
        if (readResponse(sock, resp)) {
            std::cout << resp;
        }
    } else if (cmd.rfind("GET ",0) == 0) {
        std::string resp;
        if (!readResponse(sock, resp)) { close(sock); return 1; }
        if (resp.rfind("ERR",0) == 0) {
            std::cout << resp << "\n";
        } else {
            std::string filename = cmd.substr(4);
            std::ofstream ofs(filename, std::ios::binary);
            ofs.write(resp.data(), resp.size());
            std::cout << "Saved " << filename << " (" << resp.size() << " bytes)\n";
        }
    } else if (cmd.rfind("PUT ",0) == 0) {
        std::istringstream iss(cmd);
        std::string kip, local, remote;
        iss >> kip >> local >> remote;
        std::ifstream ifs(local, std::ios::binary);
        if (!ifs) { std::cerr << "Cannot open local file\n"; close(sock); return 1; }
        ifs.seekg(0, std::ios::end);
        size_t sz = ifs.tellg();
        ifs.seekg(0, std::ios::beg);
        std::vector<char> filebuf(sz);
        ifs.read(filebuf.data(), sz);
        uint32_t nlen = htonl((uint32_t)sz);
        sendAll(sock, (char*)&nlen, 4);
        if (sz>0) sendAll(sock, filebuf.data(), filebuf.size());
        std::string resp;
        if (readResponse(sock, resp)) std::cout << resp << "\n";
    } else {
        std::cout << "Unhandled client command\n";
    }
    close(sock);
    return 0;
}

