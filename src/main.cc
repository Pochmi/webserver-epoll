#include "webserver.h"
#include <iostream>

int main(int argc, char* argv[]) {
    int port = 8080;
    std::string www_root = "./www";
    
    if (argc > 1) port = std::stoi(argv[1]);
    if (argc > 2) www_root = argv[2];
    
    WebServer server(port, www_root);
    server.start();
    
    return 0;
}
