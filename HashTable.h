// HashTable.h - Rubina (Module B): package lookup by id.
// Separate chaining: each bucket holds a small linked list.
#pragma once
#include "Types.h"
class HashTable {
    struct Node { string key; Package* pkg; Node* next; };
    static const int BUCKETS = 211;
    Node* table[BUCKETS];
    int hash(const string& key) const {
        long long h = 0;
        for (int i = 0; i < (int)key.size(); i++) h = (h * 31 + key[i]) % BUCKETS;
        return (int)h;
    }
public:
    HashTable() { for (int i = 0; i < BUCKETS; i++) table[i] = NULL; }
    bool insert(const string& key, Package* pkg) {
        if (search(key)) return false;              // duplicate id
        int b = hash(key);
        table[b] = new Node{key, pkg, table[b]};    // insert at chain head
        return true;
    }
    Package* search(const string& key) const {
        for (Node* cur = table[hash(key)]; cur; cur = cur->next)
            if (cur->key == key) return cur->pkg;   // compare the full id
        return NULL;
    }
    bool remove(const string& key) {
        int b = hash(key); Node* cur = table[b]; Node* prev = NULL;
        while (cur && cur->key != key) { prev = cur; cur = cur->next; }
        if (!cur) return false;
        if (prev) prev->next = cur->next; else table[b] = cur->next;
        delete cur;
        return true;
    }
};
