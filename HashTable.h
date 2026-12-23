// HashTable.h - Rubina (Module B): package lookup by id.
// Separate chaining: each bucket holds a singly linked list.
#pragma once
#include "Types.h"

class HashTable {
private:
    struct Node {
        string key;
        Package* pkg;
        Node* next;
    };

    static const int BUCKETS = 211;
    Node* table[BUCKETS];

    int hash(string key) const {
        long h = 0;
        for (int i = 0; i < (int)key.length(); i++) {
            h = (h * 31 + key[i]) % BUCKETS;
        }
        return (int)h;
    }

public:
    HashTable() {
        for (int i = 0; i < BUCKETS; i++) {
            table[i] = NULL;
        }
    }

    bool insert(string key, Package* pkg) {
        if (search(key) != NULL) {
            return false; // duplicate id
        }
        int index = hash(key);
        Node* newNode = new Node;
        newNode->key = key;
        newNode->pkg = pkg;
        newNode->next = table[index]; // insert at head of chain
        table[index] = newNode;
        return true;
    }

    Package* search(string key) const {
        int index = hash(key);
        Node* cur = table[index];
        while (cur != NULL) {
            if (cur->key == key) {
                return cur->pkg;
            }
            cur = cur->next;
        }
        return NULL;
    }

    bool remove(string key) {
        int index = hash(key);
        Node* cur = table[index];
        Node* prev = NULL;

        while (cur != NULL && cur->key != key) {
            prev = cur;
            cur = cur->next;
        }
        if (cur == NULL) {
            return false;
        }
        if (prev == NULL) {
            table[index] = cur->next;
        } else {
            prev->next = cur->next;
        }
        delete cur;
        return true;
    }
};
