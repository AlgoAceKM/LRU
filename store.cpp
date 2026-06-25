#include "store.h"

#include <ctime>
#include <fstream>
#include <iostream>
#include <tuple>

void PersistenceStore::saveToFile(LRUCache& cache, const string& filename) {
    ofstream file(filename.c_str());

    if (!file.is_open()) {
        cerr << "Cannot open file for writing: " << filename << endl;
        return;
    }

    vector<tuple<string, string, time_t> > entries = cache.getAllEntries();

    for (int i = 0; i < (int)entries.size(); i++) {
        string key = get<0>(entries[i]);
        string value = get<1>(entries[i]);
        time_t expiry = get<2>(entries[i]);

        file << key << ":" << value << ":" << expiry << "\n";
    }

    cout << "Cache saved." << endl;
}

void PersistenceStore::loadFromFile(LRUCache& cache, const string& filename) {
    ifstream file(filename.c_str());

    if (!file.is_open()) {
        return;
    }

    string line;
    int loaded = 0;

    while (getline(file, line)) {
        if (line.empty()) {
            continue;
        }

        size_t firstColon = line.find(':');
        size_t lastColon = line.rfind(':');

        if (firstColon == string::npos || firstColon == lastColon) {
            continue;
        }

        string key = line.substr(0, firstColon);
        string value = line.substr(firstColon + 1, lastColon - firstColon - 1);
        time_t expiry = (time_t)stoll(line.substr(lastColon + 1));

        if (expiry != 0 && time(nullptr) >= expiry) {
            continue;
        }

        int ttl = 0;
        if (expiry != 0) {
            ttl = (int)(expiry - time(nullptr));
        }

        cache.set(key, value, ttl);
        loaded++;
    }

    cout << "Loaded " << loaded << " entries from disk." << endl;
}