#include <iostream>
#include <vector>
#include <string>
#include <cstring>
#include <algorithm>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <netinet/in.h>

struct Client {
    int fd;
    std::string buffer;
    std::string ip;
    int port;
};

void broadcast_message(const std::vector<Client>& clients, int sender_fd, const std::string& message) {
    for (const auto& client : clients) {
        if (client.fd != sender_fd) {
            send(client.fd, message.c_str(), message.size(), 0);
        }
    }
}

int main() {
    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) {
        std::cerr << "socket() failed\n";
        return 1;
    }

    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    sockaddr_in server_addr{};
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(54000);

    if (bind(server_fd, (sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        std::cerr << "bind() failed\n";
        close(server_fd);
        return 1;
    }

    if (listen(server_fd, 10) < 0) {
        std::cerr << "listen() failed\n";
        close(server_fd);
        return 1;
    }

    std::cout << "Server listening on port 54000...\n";

    std::vector<Client> clients;

    while (true) {
        fd_set read_fds;
        FD_ZERO(&read_fds);
        FD_SET(server_fd, &read_fds);

        int max_fd = server_fd;
        for (const auto& client : clients) {
            FD_SET(client.fd, &read_fds);
            if (client.fd > max_fd) {
                max_fd = client.fd;
            }
        }

        int activity = select(max_fd + 1, &read_fds, nullptr, nullptr, nullptr);
        if (activity < 0) {
            std::cerr << "select() failed\n";
            break;
        }

        if (FD_ISSET(server_fd, &read_fds)) {
            sockaddr_in client_addr{};
            socklen_t client_len = sizeof(client_addr);

            int client_fd = accept(server_fd, (sockaddr*)&client_addr, &client_len);
            if (client_fd >= 0) {
                char client_ip[INET_ADDRSTRLEN];
                inet_ntop(AF_INET, &client_addr.sin_addr, client_ip, INET_ADDRSTRLEN);
                int client_port = ntohs(client_addr.sin_port);

                clients.push_back({client_fd, "", client_ip, client_port});
                std::cout << "New client connected: " << client_ip << ":" << client_port << "\n";
            }
        }

        for (auto it = clients.begin(); it != clients.end();) {
            if (FD_ISSET(it->fd, &read_fds)) {
                char temp[1024];
                ssize_t bytes_received = recv(it->fd, temp, sizeof(temp), 0);

                if (bytes_received <= 0) {
                    std::cout << "Client disconnected: " << it->ip << ":" << it->port << "\n";
                    close(it->fd);
                    it = clients.erase(it);
                    continue;
                }

                it->buffer.append(temp, bytes_received);

                size_t pos;
                while ((pos = it->buffer.find('\n')) != std::string::npos) {
                    std::string line = it->buffer.substr(0, pos + 1);
                    it->buffer.erase(0, pos + 1);

                    std::string msg = it->ip + ":" + std::to_string(it->port) + " says: " + line;
                    std::cout << msg;
                    broadcast_message(clients, it->fd, msg);
                }
            }

            ++it;
        }
    }

    for (auto& client : clients) {
        close(client.fd);
    }
    close(server_fd);
    return 0;
}