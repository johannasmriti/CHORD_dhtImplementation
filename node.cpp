#include "node.h"
#include <iostream>
#include <iomanip>
#include <string>
#include <algorithm>

bool is_between(uint8_t id, uint8_t start, uint8_t end, bool start_incl, bool end_incl) {
    if (start == end) {
        if (start_incl && end_incl) return true;
        if (!start_incl && !end_incl) return id != start;
        return true; 
    }
    bool after = start_incl ? (id >= start) : (id > start);
    bool before = end_incl ? (id <= end) : (id < end);
    if (start < end) return after && before;
    else return after || before;
}

FingerTable::FingerTable(uint8_t nodeId) : nodeId_(nodeId) {
    fingerTable_.resize(BITLENGTH + 1, nullptr);
}

void FingerTable::set(size_t index, Node* successor) {
    if (index > 0 && index < fingerTable_.size()) fingerTable_[index] = successor;
}

Node* FingerTable::get(size_t index) {
    if (index > 0 && index < fingerTable_.size()) return fingerTable_[index];
    return nullptr;
}

Node::Node(std::string name, uint8_t id) : name_(name), id_(id), fingerTable_(id), predecessor_(nullptr) {}

Node* Node::getSuccessor() { return fingerTable_.get(1); }

void Node::prettyPrint() {
    std::cout << "----------Node id:" << (int)id_ << "----------" << std::endl;
    Node* succ = getSuccessor();
    std::cout << "Successor: " << (succ ? std::to_string((int)succ->getID()) : "NULL")
              << " Predecessor: " << (predecessor_ ? std::to_string((int)predecessor_->getID()) : "NULL") << std::endl;
    std::cout << "FingerTables:" << std::endl;
    for (int i = 1; i <= BITLENGTH; ++i) {
        uint8_t start = (id_ + (1 << (i - 1))) % MODULO;
        uint8_t next_start = (id_ + (1 << i)) % MODULO;
        Node* f = fingerTable_.get(i);
        std::cout << "| k = " << i << " [ " << (int)start << " , " << (int)next_start << " ) "
                  << " succ. = " << (f ? std::to_string((int)f->getID()) : "NULL") << " |" << std::endl;
    }
    std::cout << "*******************************************" << std::endl;
}

Node* Node::find_successor(uint8_t id) {
    if (id == id_) return this;
    Node* n_prime = find_predecessor(id);
    Node* succ = n_prime->getSuccessor();
    return succ ? succ : n_prime;
}

Node* Node::find_predecessor(uint8_t id) {
    Node* n_prime = this;
    while (true) {
        Node* succ = n_prime->getSuccessor();
        if (!succ || is_between(id, n_prime->getID(), succ->getID(), false, true)) break;
        Node* next = n_prime->closest_preceding_finger(id);
        if (next == n_prime || next == nullptr) break;
        n_prime = next;
    }
    return n_prime;
}

Node* Node::closest_preceding_finger(uint8_t id) {
    for (int i = BITLENGTH; i >= 1; --i) {
        Node* f = fingerTable_.get(i);
        if (f && f != this && is_between(f->getID(), id_, id, false, false)) return f;
    }
    return this;
}

void Node::join(Node* n_prime) {
    if (n_prime) {
        init_finger_table(n_prime);
        update_others();
        Node* succ = getSuccessor();
        if (succ && succ != this) succ->transferKeys(this, predecessor_->getID(), id_);
    } else {
        for (int i = 1; i <= BITLENGTH; ++i) fingerTable_.set(i, this);
        predecessor_ = this;
    }
    std::cout << "Node " << (int)id_ << " has joined." << std::endl;
}

void Node::init_finger_table(Node* n_prime) {
    uint8_t start1 = (id_ + 1) % MODULO;
    fingerTable_.set(1, n_prime->find_successor(start1));
    Node* succ = getSuccessor();
    if (succ) {
        predecessor_ = succ->getPredecessor();
        succ->setPredecessor(this);
    }
    for (int i = 1; i < BITLENGTH; ++i) {
        uint8_t start_next = (id_ + (1 << i)) % MODULO;
        Node* current_f = fingerTable_.get(i);
        if (current_f && is_between(start_next, id_, current_f->getID(), true, false)) fingerTable_.set(i + 1, current_f);
        else fingerTable_.set(i + 1, n_prime->find_successor(start_next));
    }
}

void Node::update_others() {
    for (int i = 1; i <= BITLENGTH; ++i) {
        uint8_t target = (id_ - (1 << (i - 1)) + MODULO) % MODULO;
        Node* p = find_predecessor(target);
        if (p) p->update_finger_table(this, i);
    }
}

void Node::update_finger_table(Node* s, int i) {
    uint8_t start = (id_ + (1 << (i - 1))) % MODULO;
    Node* f = fingerTable_.get(i);
    if (s != this && f && is_between(s->getID(), start, f->getID(), true, false)) {
        fingerTable_.set(i, s);
        if (predecessor_ && predecessor_ != s && predecessor_ != this) predecessor_->update_finger_table(s, i);
    }
}

void Node::leave() {
    Node* succ = getSuccessor();
    if (!succ || succ == this) return;

    std::cout << ">>> Node " << (int)id_ << " is leaving the network..." << std::endl;

    int keyCount = localKeys_.size();
    std::cout << "  (Leave) Migrating " << keyCount << " keys to successor Node " << (int)succ->getID() << "..." << std::endl;
    for (auto const& [key, val] : localKeys_) {
        std::cout << "    Key " << (int)key << " migrated." << std::endl;
        succ->receiveKey(key, val);
    }
    localKeys_.clear();

    std::cout << "  (Leave) Ring patched: Node " << (int)predecessor_->getID() << " -> Node " << (int)succ->getID() << std::endl;
    std::cout << "  (Leave) Notifying other nodes to update their finger tables..." << std::endl;
    
    for (int i = 1; i <= BITLENGTH; ++i) {
        uint8_t target = (id_ - (1 << (i - 1)) + MODULO) % MODULO;
        Node* p = find_predecessor(target);
        if (p == this) p = predecessor_;
        if (p) {
            p->update_finger_table_after_leave(this, succ, i);
        }
    }

    succ->setPredecessor(predecessor_);
}

void Node::update_finger_table_after_leave(Node* left, Node* next, int i) {
    if (fingerTable_.get(i) == left) {
        fingerTable_.set(i, next);
        std::cout << "    Updated finger table for Node " << (int)id_ << std::endl;
        if (predecessor_ && predecessor_ != left && predecessor_ != this) {
            predecessor_->update_finger_table_after_leave(left, next, i);
        }
    }
}

std::string Node::find(uint8_t key) {
    Node* final_succ = find_successor(key);
    std::string val = final_succ ? final_succ->localLookup(key) : "";
    if (val == "") val = "None";

    std::cout << "Look-up result of key " << (int)key << " from node " << (int)id_ << " with path [";
    if (final_succ && final_succ->getID() != id_) {
        std::cout << (int)id_ << "," << (int)final_succ->getID();
    } else {
        std::cout << (int)id_;
    }
    std::cout << "] value is " << val << std::endl;
    return val;
}

void Node::insert(uint8_t key, std::string value) {
    Node* succ = find_successor(key);
    if (succ) {
        succ->localInsert(key, value);
        std::cout << "Key " << (int)key << " inserted at Node " << (int)succ->getID() << std::endl;
    }
}

void Node::remove(uint8_t key) {
    Node* succ = find_successor(key);
    if (succ) {
        succ->localRemove(key);
        std::cout << "Key " << (int)key << " removed from Node " << (int)succ->getID() << std::endl;
    }
}

void Node::transferKeys(Node* target, uint8_t start, uint8_t end) {
    std::vector<uint8_t> to_remove;
    for (auto const& [key, val] : localKeys_) {
        if (is_between(key, start, end, false, true)) {
            std::cout << "migrate key " << (int)key << " from node " << (int)id_ << " to node " << (int)target->getID() << std::endl;
            target->receiveKey(key, val);
            to_remove.push_back(key);
        }
    }
    for (uint8_t k : to_remove) localKeys_.erase(k);
}

void Node::receiveKey(uint8_t key, std::string value) { localKeys_[key] = value; }
std::string Node::localLookup(uint8_t key) { return localKeys_.count(key) ? localKeys_[key] : "None"; }
void Node::localInsert(uint8_t key, std::string value) { localKeys_[key] = value; }
void Node::localRemove(uint8_t key) { localKeys_.erase(key); }

void Node::printKeys() {
    std::cout << "-----------Node id:" << (int)id_ << "-----------" << std::endl;
    std::cout << "{";
    bool first = true;
    for (auto const& [k, v] : localKeys_) {
        if (!first) std::cout << ", ";
        std::cout << (int)k << ": " << v;
        first = false;
    }
    std::cout << "}" << std::endl;
}
