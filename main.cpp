#include <iostream>
#include <string>
#include <vector>
#include <windows.h>

#include "cache.h"
#include "parser.h"
#include "store.h"

using namespace std;

const string SAVE_FILE = "cache.dat";
volatile bool running = true;

DWORD WINAPI cleanupExpired(LPVOID data) {
    LRUCache* cache = (LRUCache*)data;
    int secondsPassed = 0;

    while (running) {
        Sleep(1000);
        secondsPassed++;

        if (secondsPassed == 5) {
            cache->evictExpired();
            secondsPassed = 0;
        }
    }

    return 0;
}

int main() {
    LRUCache cache(100);
    PersistenceStore::loadFromFile(cache, SAVE_FILE);

    HANDLE cleanerThread = CreateThread(NULL, 0, cleanupExpired, &cache, 0, NULL);
    string line;

    cout << "Cache running with LRU capacity 100." << endl;
    cout << "Commands: SET key value [EXPIRE seconds] | GET key | DELETE key | EXISTS key | SIZE | SAVE | QUIT" << endl;

    while (true) {
        cout << "> ";
        getline(cin, line);

        if (line.empty()) {
            continue;
        }

        vector<string> tokens = parseCommand(line);
        string cmd = tokens[0];

        if (cmd == "SET" && (tokens.size() == 3 || tokens.size() == 5)) {
            int ttl = 0;

            if (tokens.size() == 5) {
                if (tokens[3] != "EXPIRE") {
                    cout << "Unknown command or wrong number of arguments." << endl;
                    continue;
                }

                ttl = stoi(tokens[4]);
            }

            cache.set(tokens[1], tokens[2], ttl);
            cout << "OK" << endl;

        } else if (cmd == "GET" && tokens.size() == 2) {
            string value = cache.get(tokens[1]);

            if (value.empty()) {
                cout << "(nil)" << endl;
            } else {
                cout << value << endl;
            }

        } else if (cmd == "DELETE" && tokens.size() == 2) {
            bool removed = cache.del(tokens[1]);
            cout << (removed ? "Deleted" : "Key not found") << endl;

        } else if (cmd == "EXISTS" && tokens.size() == 2) {
            cout << (cache.exists(tokens[1]) ? "1" : "0") << endl;

        } else if (cmd == "SIZE" && tokens.size() == 1) {
            cout << cache.size() << endl;

        } else if (cmd == "SAVE" && tokens.size() == 1) {
            PersistenceStore::saveToFile(cache, SAVE_FILE);

        } else if (cmd == "QUIT" && tokens.size() == 1) {
            PersistenceStore::saveToFile(cache, SAVE_FILE);
            break;

        } else {
            cout << "Unknown command or wrong number of arguments." << endl;
        }
    }

    running = false;

    if (cleanerThread != NULL) {
        WaitForSingleObject(cleanerThread, INFINITE);
        CloseHandle(cleanerThread);
    }

    return 0;
}