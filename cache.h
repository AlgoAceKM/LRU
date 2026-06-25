#pragma once

#include <ctime>
#include <string>
#include <tuple>
#include <unordered_map>
#include <vector>
#include <windows.h>

using namespace std;

class SimpleMutex {
private:
    CRITICAL_SECTION section;

public:
    SimpleMutex() {
        InitializeCriticalSection(&section);
    }

    ~SimpleMutex() {
        DeleteCriticalSection(&section);
    }

    void lock() {
        EnterCriticalSection(&section);
    }

    void unlock() {
        LeaveCriticalSection(&section);
    }
};

class SimpleLock {
private:
    SimpleMutex& mutex;

public:
    SimpleLock(SimpleMutex& m) : mutex(m) {
        mutex.lock();
    }

    ~SimpleLock() {
        mutex.unlock();
    }
};

struct Node {
    string key;
    string value;
    time_t expiry;
    Node* prev;
    Node* next;

    Node(string k, string v, time_t exp = 0) {
        key = k;
        value = v;
        expiry = exp;
        prev = nullptr;
        next = nullptr;
    }

    bool isExpired() const {
        return expiry != 0 && time(nullptr) >= expiry;
    }
};

class LRUCache {
private:
    int capacity;
    unordered_map<string, Node*> cacheMap;
    Node* head;
    Node* tail;
    SimpleMutex mtx;

    void insertFront(Node* node);
    void removeNode(Node* node);

public:
    LRUCache(int cap);
    ~LRUCache();

    void set(const string& key, const string& value, int ttlSeconds = 0);
    string get(const string& key);
    bool del(const string& key);
    bool exists(const string& key);
    int size();
    void evictExpired();
    vector<tuple<string, string, time_t> > getAllEntries();
};