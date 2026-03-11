#ifndef WEBSERVER_H
#define WEBSERVER_H

#include <string>
#include <vector>
#include <sys/epoll.h>

class WebServer {
public:
    WebServer(int port, const std::string& www_root = "./www");
    ~WebServer();
    
    void start();
    
private:
    int port_;
    std::string www_root_;
    int listen_fd_;
    int epoll_fd_;
    std::vector<epoll_event> events_;
    
    void handle_connection();
    void handle_request(int client_fd);
    void send_response(int client_fd, const std::string& content, 
                      const std::string& content_type = "text/html");
    void send_404(int client_fd);
    std::string get_content_type(const std::string& path);
};

#endif
