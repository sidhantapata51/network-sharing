// server.cpp
// Simple threaded TCP server to list, send, and receive files.
// Compile: g++ -std=c++17 server.cpp -pthread -o server

#include <arpa/inet.h>
#include <dirent.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <unistd.h>

#include <cstring>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

const int PORT = 9000;
const int BACKLOG = 8;
const std::string ROOT = "shared_files";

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

std::string list_files() {
    std::ostringstream out;
    DIR* dir = opendir(ROOT.c_str());
    if (!dir) return "ERR: cannot open shared dir\n";
    struct dirent* ent;
    while ((ent = readdir(dir)) != nullptr) {
        if (ent->d_name[0] == '.') continue;
        out << ent->d_name << '\n';
    }
    closedir(dir);
    return out.str();
}

void handle_client(int clientSock) {
    char cmdbuf[128];
    while (true) {
        // recv command up to 127 bytes
        ssize_t n = recv(clientSock, cmdbuf, sizeof(cmdbuf)-1, 0);
        if (n <= 0) break;
        cmdbuf[n] = 0;
        std::string cmd(cmdbuf);
        // trim trailing newline/carriage
        while (!cmd.empty() && (cmd.back()=='\n' || cmd.back()=='\r')) cmd.pop_back();

        if (cmd == "LIST") {
            std::string files = list_files();
            uint32_t len = htonl((uint32_t)files.size());
            sendAll(clientSock, (char*)&len, 4);
            if (!files.empty()) sendAll(clientSock, files.data(), files.size());
        } else if (cmd.rfind("GET ", 0) == 0) {
            std::string filename = cmd.substr(4);
            std::string path = ROOT + "/" + filename;
            std::ifstream ifs(path, std::ios::binary);
            if (!ifs) {
                std::string err = "ERR\n";
                uint32_t len = htonl((uint32_t)err.size());
                sendAll(clientSock, (char*)&len, 4);
                sendAll(clientSock, err.data(), err.size());
            } else {
                ifs.seekg(0, std::ios::end);
                std::streamsize sz = ifs.tellg();
                ifs.seekg(0, std::ios::beg);
                uint32_t len = htonl((uint32_t)sz);
                sendAll(clientSock, (char*)&len, 4);
                std::vector<char> buf((size_t)sz);
                ifs.read(buf.data(), sz);
                if (sz>0) sendAll(clientSock, buf.data(), buf.size());
            }
        } else if (cmd.rfind("PUT ", 0) == 0) {
            // PUT <remotename>
            std::string remotename = cmd.substr(4);
            // read 4 byte length
            uint32_t nlen;
            if (recvAll(clientSock, (char*)&nlen, 4) <= 0) break;
            uint32_t flen = ntohl(nlen);
            std::vector<char> buf(flen);
            if (recvAll(clientSock, buf.data(), flen) <= 0) break;
            std::ofstream ofs(ROOT + "/" + remotename, std::ios::binary);
            ofs.write(buf.data(), flen);
            std::string ok = "OK\n";
            uint32_t len = htonl((uint32_t)ok.size());
            sendAll(clientSock, (char*)&len, 4);
            sendAll(clientSock, ok.data(), ok.size());
        } else {
            std::string msg = "UNKNOWN\n";
            uint32_t len = htonl((uint32_t)msg.size());
            sendAll(clientSock, (char*)&len, 4);
            sendAll(clientSock, msg.data(), msg.size());
        }
    }
    close(clientSock);
}

int main() {
    mkdir(ROOT.c_str(), 0755);

    int sockfd = socket(AF_INET, SOCK_STREAM, 0);
    int opt = 1;
    setsockopt(sockfd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(PORT);

    if (bind(sockfd, (sockaddr*)&addr, sizeof(addr)) < 0) {
        perror("bind");
        return 1;
    }
    if (listen(sockfd, BACKLOG) < 0) {
        perror("listen");
        return 1;
    }
    std::cout << "Server listening on port " << PORT << " ...\n";
    while (true) {
        sockaddr_in cli{};
        socklen_t clilen = sizeof(cli);
        int newsock = accept(sockfd, (sockaddr*)&cli, &clilen);
        if (newsock < 0) continue;
        std::thread t(handle_client, newsock);
        t.detach();
    }
    close(sockfd);
    return 0;
}

