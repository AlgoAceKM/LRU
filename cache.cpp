#include "cache.h"

LRUCache::LRUCache(int cap) {
    capacity = cap;

    head = new Node("", "");
    tail = new Node("", "");

    head->next = tail;
    tail->prev = head;
}

LRUCache::~LRUCache() {
    Node* current = head;

    while (current != nullptr) {
        Node* nextNode = current->next;
        delete current;
        current = nextNode;
    }
}

void LRUCache::insertFront(Node* node) {
    node->next = head->next;
    node->prev = head;

    head->next->prev = node;
    head->next = node;
}

void LRUCache::removeNode(Node* node) {
    node->prev->next = node->next;
    node->next->prev = node->prev;
}

void LRUCache::set(const string& key, const string& value, int ttlSeconds) {
    SimpleLock lock(mtx);

    if (capacity <= 0) {
        return;
    }

    time_t expiry = 0;
    if (ttlSeconds > 0) {
        expiry = time(nullptr) + ttlSeconds;
    }

    if (cacheMap.count(key)) {
        Node* node = cacheMap[key];
        node->value = value;
        node->expiry = expiry;

        removeNode(node);
        insertFront(node);
        return;
    }

    if ((int)cacheMap.size() == capacity) {
        Node* leastUsed = tail->prev;

        removeNode(leastUsed);
        cacheMap.erase(leastUsed->key);
        delete leastUsed;
    }

    Node* newNode = new Node(key, value, expiry);
    insertFront(newNode);
    cacheMap[key] = newNode;
}

string LRUCache::get(const string& key) {
    SimpleLock lock(mtx);

    if (!cacheMap.count(key)) {
        return "";
    }

    Node* node = cacheMap[key];

    if (node->isExpired()) {
        removeNode(node);
        cacheMap.erase(key);
        delete node;
        return "";
    }

    removeNode(node);
    insertFront(node);

    return node->value;
}

bool LRUCache::del(const string& key) {
    SimpleLock lock(mtx);

    if (!cacheMap.count(key)) {
        return false;
    }

    Node* node = cacheMap[key];
    removeNode(node);
    cacheMap.erase(key);
    delete node;

    return true;
}

bool LRUCache::exists(const string& key) {
    SimpleLock lock(mtx);

    if (!cacheMap.count(key)) {
        return false;
    }

    Node* node = cacheMap[key];
    if (node->isExpired()) {
        removeNode(node);
        cacheMap.erase(key);
        delete node;
        return false;
    }

    return true;
}

int LRUCache::size() {
    SimpleLock lock(mtx);
    return (int)cacheMap.size();
}

void LRUCache::evictExpired() {
    SimpleLock lock(mtx);
    Node* current = head->next;

    while (current != tail) {
        Node* nextNode = current->next;

        if (current->isExpired()) {
            removeNode(current);
            cacheMap.erase(current->key);
            delete current;
        }

        current = nextNode;
    }
}

vector<tuple<string, string, time_t> > LRUCache::getAllEntries() {
    SimpleLock lock(mtx);
    vector<tuple<string, string, time_t> > entries;
    Node* current = head->next;

    while (current != tail) {
        if (!current->isExpired()) {
            entries.push_back(make_tuple(current->key, current->value, current->expiry));
        }
        current = current->next;
    }

    return entries;
}