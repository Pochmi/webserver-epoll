#include "webserver.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <cstring>
#include <unistd.h>
#include <fcntl.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

WebServer::WebServer(int port, const std::string& www_root) 
    : port_(port), www_root_(www_root), events_(128) {
    
    listen_fd_ = socket(AF_INET, SOCK_STREAM, 0);
    
    sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port_);
    addr.sin_addr.s_addr = INADDR_ANY;
    
    int opt = 1;
    setsockopt(listen_fd_, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    
    if (bind(listen_fd_, (sockaddr*)&addr, sizeof(addr)) < 0) {
        std::cerr << "Bind failed" << std::endl;
        exit(1);
    }
    
    if (listen(listen_fd_, 128) < 0) {
        std::cerr << "Listen failed" << std::endl;
        exit(1);
    }
    
    epoll_fd_ = epoll_create1(0);
    
    epoll_event ev;
    ev.events = EPOLLIN;
    ev.data.fd = listen_fd_;
    epoll_ctl(epoll_fd_, EPOLL_CTL_ADD, listen_fd_, &ev);
    
    std::cout << "WebServer started on port " << port_ << std::endl;
    std::cout << "Listening on all interfaces (0.0.0.0)" << std::endl;
    std::cout << "Serving files from: " << www_root_ << std::endl;
}

WebServer::~WebServer() {
    close(listen_fd_);
    close(epoll_fd_);
}

void WebServer::start() {
    while (true) {
        int nfds = epoll_wait(epoll_fd_, events_.data(), events_.size(), -1);
        
        for (int i = 0; i < nfds; i++) {
            if (events_[i].data.fd == listen_fd_) {
                handle_connection();
            } else {
                handle_request(events_[i].data.fd);
            }
        }
    }
}

void WebServer::handle_connection() {
    sockaddr_in client_addr;
    socklen_t addr_len = sizeof(client_addr);
    
    int client_fd = accept(listen_fd_, (sockaddr*)&client_addr, &addr_len);
    
    int flags = fcntl(client_fd, F_GETFL, 0);
    fcntl(client_fd, F_SETFL, flags | O_NONBLOCK);
    
    epoll_event ev;
    ev.events = EPOLLIN | EPOLLET;
    ev.data.fd = client_fd;
    epoll_ctl(epoll_fd_, EPOLL_CTL_ADD, client_fd, &ev);
    
    char ip[INET_ADDRSTRLEN];
    inet_ntop(AF_INET, &client_addr.sin_addr, ip, INET_ADDRSTRLEN);
    std::cout << "New connection from " << ip << ":" 
              << ntohs(client_addr.sin_port) << std::endl;
}

void WebServer::handle_request(int client_fd) {
    char buffer[4096];
    
    int n = read(client_fd, buffer, sizeof(buffer) - 1);
    if (n <= 0) {
        close(client_fd);
        return;
    }
    
    buffer[n] = '\0';
    std::string request(buffer);
    
    size_t pos1 = request.find(' ');
    size_t pos2 = request.find(' ', pos1 + 1);
    
    if (pos1 == std::string::npos || pos2 == std::string::npos) {
        close(client_fd);
        return;
    }
    
    std::string method = request.substr(0, pos1);
    std::string path = request.substr(pos1 + 1, pos2 - pos1 - 1);
    
    if (method != "GET") {
        send_404(client_fd);
        close(client_fd);
        return;
    }
    
    if (path == "/") {
        path = "/index.html";
    }
    
    std::string file_path = www_root_ + path;
    std::ifstream file(file_path, std::ios::binary);
    
    if (!file) {
        send_404(client_fd);
        close(client_fd);
        return;
    }
    
    std::stringstream buffer_stream;
    buffer_stream << file.rdbuf();
    std::string content = buffer_stream.str();
    
    send_response(client_fd, content, get_content_type(file_path));
    close(client_fd);
}

void WebServer::send_response(int client_fd, const std::string& content, 
                            const std::string& content_type) {
    std::stringstream response;
    response << "HTTP/1.0 200 OK\r\n"
             << "Content-Type: " << content_type << "; charset=utf-8\r\n"
             << "Content-Length: " << content.size() << "\r\n"
             << "Connection: close\r\n"
             << "\r\n"
             << content;
    
    std::string response_str = response.str();
    write(client_fd, response_str.c_str(), response_str.size());
}

void WebServer::send_404(int client_fd) {
    std::string content = "<html><body><h1>404 Not Found</h1></body></html>";
    
    std::stringstream response;
    response << "HTTP/1.0 404 Not Found\r\n"
             << "Content-Type: text/html; charset=utf-8\r\n"
             << "Content-Length: " << content.size() << "\r\n"
             << "Connection: close\r\n"
             << "\r\n"
             << content;
    
    std::string response_str = response.str();
    write(client_fd, response_str.c_str(), response_str.size());
}

std::string WebServer::get_content_type(const std::string& path) {
    size_t dot = path.find_last_of('.');
    if (dot == std::string::npos) return "text/plain";
    
    std::string ext = path.substr(dot);
    if (ext == ".html") return "text/html";
    if (ext == ".css") return "text/css";
    if (ext == ".js") return "application/javascript";
    if (ext == ".jpg" || ext == ".jpeg") return "image/jpeg";
    if (ext == ".png") return "image/png";
    if (ext == ".gif") return "image/gif";
    if (ext == ".txt") return "text/plain";
    
    return "text/plain";
}
