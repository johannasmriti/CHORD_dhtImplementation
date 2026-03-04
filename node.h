#ifndef NODE_H
#define NODE_H

#include <stdint.h>
#include <map>
#include <vector>
#include <iostream>
#include <string>

#define BITLENGTH 8
#define MODULO 256

class Node;

class FingerTable {
public:
    FingerTable() : nodeId_(0) {}
    FingerTable(uint8_t nodeId);
    void set(size_t index, Node* successor);
    Node* get(size_t index);
private:
    uint8_t nodeId_;
    std::vector<Node*> fingerTable_;
};

class Node {
public:
    Node(std::string name, uint8_t id);
    void join(Node* node);
    void leave();
    std::string find(uint8_t key);
    void insert(uint8_t key, std::string value);
    void remove(uint8_t key);
    Node* find_successor(uint8_t id);
    Node* find_predecessor(uint8_t id);
    Node* closest_preceding_finger(uint8_t id);
    void init_finger_table(Node* n_prime);
    void update_others();
    void update_finger_table(Node* s, int i);
    void update_finger_table_after_leave(Node* left_node, Node* new_succ, int i);
    void prettyPrint();
    
    uint8_t getID() const { return id_; }
    std::string getName() const { return name_; }
    Node* getSuccessor();
    void setPredecessor(Node* p) { predecessor_ = p; }
    Node* getPredecessor() { return predecessor_; }
    
    void transferKeys(Node* target, uint8_t start, uint8_t end);
    void receiveKey(uint8_t key, std::string value);
    std::string localLookup(uint8_t key);
    void localInsert(uint8_t key, std::string value);
    void localRemove(uint8_t key);
    void printKeys();

private:
    std::string name_;
    uint8_t id_;
    FingerTable fingerTable_;
    Node* predecessor_;
    std::map<uint8_t, std::string> localKeys_;
};

#endif
