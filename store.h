#pragma once

#include <string>

#include "cache.h"

using namespace std;

class PersistenceStore {
public:
    static void saveToFile(LRUCache& cache, const string& filename);
    static void loadFromFile(LRUCache& cache, const string& filename);
};