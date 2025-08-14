#include <iostream>
#include <fstream>
#include <thread>
#include <vector>
#include <string>
#include <cstring>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <dirent.h>
#include <sys/types.h>

#define SERVER_PORT 13000
#define BUFFER_SIZE 4096

void handleClient(int client_sock);
void sendFile(int client_sock, const std::string& file_name);
void receiveFile(int client_sock, const std::string& file_name);

uint64_t htonll(uint64_t value) {
    return ((uint64_t)htonl(value & 0xFFFFFFFF) << 32) | htonl(value >> 32);
}

uint64_t ntohll(uint64_t value) {
    return ((uint64_t)ntohl(value & 0xFFFFFFFF) << 32) | ntohl(value >> 32);
}

int main() {
    int server_sock, client_sock;
    struct sockaddr_in server_addr, client_addr;
    socklen_t client_addr_len = sizeof(client_addr);

    server_sock = socket(AF_INET, SOCK_STREAM, 0);
    int reuse = 1;
    setsockopt(server_sock, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));
    if (server_sock == -1) {
        std::cerr << "Erro ao criar o socket." << std::endl;
        return 1;
    }

    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(SERVER_PORT);

    const char* ip_address = "127.0.0.1";
    if (inet_pton(AF_INET, ip_address, &server_addr.sin_addr) <= 0) {
        std::cerr << "Erro ao definir o endereço IP do servidor." << std::endl;
        close(server_sock);
        return 1;
    }

    if (bind(server_sock, (struct sockaddr*)&server_addr, sizeof(server_addr)) == -1) {
        std::cerr << "Erro ao associar o socket." << std::endl;
        close(server_sock);
        return 1;
    }

    if (listen(server_sock, 5) == -1) {
        std::cerr << "Erro ao colocar o servidor em modo de escuta." << std::endl;
        close(server_sock);
        return 1;
    }

    std::cout << "Servidor em execução no IP " << ip_address << " e porta " << SERVER_PORT << std::endl;

    while (true) {
        client_sock = accept(server_sock, (struct sockaddr*)&client_addr, &client_addr_len);
        if (client_sock == -1) {
            std::cerr << "Erro ao aceitar conexão do cliente." << std::endl;
            continue;
        }

        std::thread client_thread(handleClient, client_sock);
        client_thread.detach();
    }

    close(server_sock);
    return 0;
}

void handleClient(int client_sock) {
    char buffer[BUFFER_SIZE];
    memset(buffer, 0, sizeof(buffer));

    int bytes_received = recv(client_sock, buffer, sizeof(buffer), 0);
    if (bytes_received <= 0) {
        std::cerr << "Erro ao receber comando do cliente." << std::endl;
        close(client_sock);
        return;
    }
    std::string command(buffer);

    if (command == "ENVIAR") {
        send(client_sock, "READY", 5, 0);

        memset(buffer, 0, sizeof(buffer));
        recv(client_sock, buffer, sizeof(buffer), 0);
        std::string file_name(buffer);

        send(client_sock, "FILENAME_RECEIVED", 17, 0);

        receiveFile(client_sock, file_name);

    } else if (command == "RECEBER") {
        send(client_sock, "READY", 5, 0);

        memset(buffer, 0, sizeof(buffer));
        recv(client_sock, buffer, sizeof(buffer), 0);
        std::string file_name(buffer);

        std::string file_path = "./uploads/" + file_name;

        std::ifstream file(file_path, std::ios::binary);
        if (!file.is_open()) {
            std::string error = "Arquivo não encontrado.";
            send(client_sock, error.c_str(), error.size(), 0);
            return;
        }

        send(client_sock, "FILENAME_RECEIVED", 17, 0);

        sendFile(client_sock, file_path);
    } else if (command == "EXIT") {
        std::cout << "Cliente desconectado." << std::endl;
    } else {
        std::cerr << "Comando desconhecido recebido do cliente." << std::endl;
    }

    close(client_sock);
}

void sendFile(int client_sock, const std::string& file_name) {
    std::ifstream file(file_name, std::ios::binary);
    const char* message = "OK\n";
    send(client_sock, message, strlen(message), 0);

    std::this_thread::sleep_for(std::chrono::milliseconds(10));

    file.seekg(0, std::ios::end);
    uint64_t file_size = file.tellg();
    file.seekg(0, std::ios::beg);

    uint64_t size_network_order = htonll(file_size);
    std::cout << "Enviando tamanho do arquivo: " << file_size << " bytes." << std::endl;
    send(client_sock, &size_network_order, sizeof(size_network_order), 0);

    char buffer[BUFFER_SIZE] = {0};
    while (file) {
        file.read(buffer, sizeof(buffer));
        send(client_sock, buffer, file.gcount(), 0);
    }

    std::cout << "Arquivo " << file_name << " enviado ao cliente." << std::endl;
    file.close();
}

void receiveFile(int client_sock, const std::string& file_name) {
    uint64_t file_size_network;
    recv(client_sock, &file_size_network, sizeof(file_size_network), 0);
    uint64_t file_size = ntohll(file_size_network);

    std::ofstream file("uploads/" + file_name, std::ios::binary);
    if (!file.is_open()) {
        std::cerr << "Erro ao abrir arquivo para escrita." << std::endl;
        return;
    }

    char buffer[BUFFER_SIZE] = {0};
    uint64_t total_received = 0;
    while (total_received < file_size) {
        int bytes_received = recv(client_sock, buffer, sizeof(buffer), 0);
        if (bytes_received <= 0) break;
        file.write(buffer, bytes_received);
        total_received += bytes_received;
    }

    std::cout << "Arquivo " << file_name << " recebido do cliente." << std::endl;
    file.close();

    std::string success = "Arquivo recebido com sucesso!";
    send(client_sock, success.c_str(), success.size(), 0);
}


