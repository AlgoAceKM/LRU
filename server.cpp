#include <iostream>
#include <string>
#include <vector>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>

#include "cache.h"
#include "parser.h"

using namespace std;

LRUCache sharedCache(1000);

struct ClientData {
    SOCKET socket;
};

string runCommand(const vector<string>& tokens) {
    if (tokens.empty()) {
        return "ERR empty command\n";
    }

    string cmd = tokens[0];

    if (cmd == "SET" && (tokens.size() == 3 || tokens.size() == 5)) {
        int ttl = 0;

        if (tokens.size() == 5) {
            if (tokens[3] != "EXPIRE") {
                return "ERR wrong SET format\n";
            }

            ttl = stoi(tokens[4]);
        }

        sharedCache.set(tokens[1], tokens[2], ttl);
        return "OK\n";
    }

    if (cmd == "GET" && tokens.size() == 2) {
        string value = sharedCache.get(tokens[1]);
        if (value.empty()) {
            return "(nil)\n";
        }
        return value + "\n";
    }

    if (cmd == "DELETE" && tokens.size() == 2) {
        if (sharedCache.del(tokens[1])) {
            return "Deleted\n";
        }
        return "Key not found\n";
    }

    if (cmd == "EXISTS" && tokens.size() == 2) {
        return sharedCache.exists(tokens[1]) ? "1\n" : "0\n";
    }

    if (cmd == "SIZE" && tokens.size() == 1) {
        return to_string(sharedCache.size()) + "\n";
    }

    return "ERR unknown command\n";
}

void trimNewLine(string& line) {
    while (!line.empty() && (line.back() == '\n' || line.back() == '\r')) {
        line.pop_back();
    }
}

DWORD WINAPI handleClient(LPVOID rawData) {
    ClientData* data = (ClientData*)rawData;
    SOCKET clientSocket = data->socket;
    delete data;

    char buffer[4096];

    while (true) {
        int bytesRead = recv(clientSocket, buffer, sizeof(buffer) - 1, 0);

        if (bytesRead <= 0) {
            break;
        }

        buffer[bytesRead] = '\0';
        string line(buffer);
        trimNewLine(line);

        vector<string> tokens = parseCommand(line);

        if (!tokens.empty() && tokens[0] == "QUIT") {
            string response = "Bye\n";
            send(clientSocket, response.c_str(), response.size(), 0);
            break;
        }

        string response = runCommand(tokens);
        send(clientSocket, response.c_str(), response.size(), 0);
    }

    closesocket(clientSocket);
    return 0;
}

int main() {
    WSADATA wsaData;
    int started = WSAStartup(MAKEWORD(2, 2), &wsaData);

    if (started != 0) {
        cout << "WSAStartup failed." << endl;
        return 1;
    }

    SOCKET serverSocket = socket(AF_INET, SOCK_STREAM, 0);

    if (serverSocket == INVALID_SOCKET) {
        cout << "Could not create server socket." << endl;
        WSACleanup();
        return 1;
    }

    sockaddr_in address;
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(6379);

    if (bind(serverSocket, (sockaddr*)&address, sizeof(address)) == SOCKET_ERROR) {
        cout << "Could not bind to port 6379." << endl;
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    if (listen(serverSocket, 10) == SOCKET_ERROR) {
        cout << "Could not listen on port 6379." << endl;
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    cout << "Cache server listening on port 6379..." << endl;

    while (true) {
        SOCKET clientSocket = accept(serverSocket, NULL, NULL);

        if (clientSocket == INVALID_SOCKET) {
            continue;
        }

        ClientData* data = new ClientData;
        data->socket = clientSocket;

        HANDLE threadHandle = CreateThread(NULL, 0, handleClient, data, 0, NULL);

        if (threadHandle == NULL) {
            closesocket(clientSocket);
            delete data;
        } else {
            CloseHandle(threadHandle);
        }
    }

    closesocket(serverSocket);
    WSACleanup();
    return 0;
}