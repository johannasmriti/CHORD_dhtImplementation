#include "node.h"
#include <iostream>
#include <map>
#include <string>
#include <vector>
#include <algorithm>
#include <sstream>
#include <set>

void printIdentifierCircle(const std::vector<Node*>& nodes) {
    if (nodes.empty()) return;
    std::vector<Node*> sortedNodes = nodes;
    std::sort(sortedNodes.begin(), sortedNodes.end(), [](Node* a, Node* b) {
        return a->getID() < b->getID();
    });
    std::cout << "\nIdentifier Circle: ";
    for (size_t i = 0; i < sortedNodes.size(); ++i) {
        std::cout << (int)sortedNodes[i]->getID();
        if (i < sortedNodes.size() - 1) std::cout << " -> ";
    }
    std::cout << " (back to " << (int)sortedNodes[0]->getID() << ")" << std::endl;
}

void printHelp() {
    std::cout << "\nCommands:\n"
              << "  run_test_cases         : Run the pre-defined project test scenario\n"
              << "  add <name> <id>        : Create Node (e.g., add n0 0)\n"
              << "  join <name> [<boot>]   : Join Ring (e.g., join n1 n0)\n"
              << "  leave <name>           : Node leaves the network\n"
              << "  insert <name> <k> [<v>]: Insert Key/Value\n"
              << "  find <name> [<k>]      : DHT search OR print node keys\n"
              << "  lookup_all <n1> <n2>.. : Run batch lookup task\n"
              << "  find_all               : Print keys of all nodes\n"
              << "  circle                 : Print identifier circle\n"
              << "  print_all              : Print finger tables\n"
              << "  help                   : Show this menu\n"
              << "  exit                   : Quit\n";
}

void executeCommand(std::string line, std::map<std::string, Node*>& nameToNode, std::set<std::string>& joinedNames, std::vector<int>& insertedKeysOrder, std::set<int>& uniqueKeys);

void runTestCases(std::map<std::string, Node*>& nameToNode, std::set<std::string>& joinedNames, std::vector<int>& insertedKeysOrder, std::set<int>& uniqueKeys) {
    auto run = [&](const std::string& cmd) {
        std::cout << "\n> " << cmd << std::endl;
        executeCommand(cmd, nameToNode, joinedNames, insertedKeysOrder, uniqueKeys);
    };

    std::cout << "\n1. Add nodes to the network using the join function" << std::endl;
    run("add n0 0"); run("add n1 30"); run("add n2 65"); 
    run("add n3 110"); run("add n4 160"); run("add n5 230");
    run("join n0 -1"); run("join n1"); run("join n2"); 
    run("join n3"); run("join n4"); run("join n5");
    run("circle");

    std::cout << "\n2. Print finger table of all nodes" << std::endl;
    run("print_all");

    std::cout << "\n3. Insert keys and add new node joins" << std::endl;
    run("insert n0 3 3"); run("insert n1 200"); run("insert n2 123"); 
    run("insert n3 45 3"); run("insert n4 99"); run("insert n2 60 10"); 
    run("insert n0 50 8"); run("insert n3 100 5"); run("insert n3 101 4"); 
    run("insert n3 102 6"); run("insert n5 240 8"); run("insert n5 250 10");

    std::cout << "\n3.1 Print keys that stored in each node" << std::endl;
    run("find_all");

    std::cout << "\n3.2 Print migrated keys" << std::endl;
    run("add n6 100");
    run("join n6");
    run("circle");

    std::cout << "\n4. Lookup keys" << std::endl;
    run("lookup_all n0 n2 n6");

    std::cout << "\n5. Leave" << std::endl;
    run("leave n2");
}

void executeCommand(std::string line, std::map<std::string, Node*>& nameToNode, std::set<std::string>& joinedNames, std::vector<int>& insertedKeysOrder, std::set<int>& uniqueKeys) {
    std::stringstream ss(line);
    std::vector<std::string> tokens;
    std::string temp;
    while (ss >> temp) tokens.push_back(temp);
    if (tokens.empty()) return;

    std::string cmd = tokens[0];

    try {
        if (cmd == "add") {
            if (tokens.size() >= 3) {
                std::string name = tokens[1];
                int id = std::stoi(tokens[2]);
                if (!nameToNode.count(name)) {
                    nameToNode[name] = new Node(name, (uint8_t)id);
                    std::cout << "Node " << name << " created with ID " << id << "." << std::endl;
                }
            }
        }
        else if (cmd == "join") {
            if (tokens.size() >= 2) {
                std::string name = tokens[1];
                if (nameToNode.count(name)) {
                    std::string bootName = (tokens.size() >= 3) ? tokens[2] : "";
                    Node* bootNode = nullptr;
                    if (bootName == "-1" || bootName == "None" || bootName == "NULL") bootNode = nullptr;
                    else if (bootName != "" && nameToNode.count(bootName)) bootNode = nameToNode[bootName];
                    else if (!joinedNames.empty()) bootNode = nameToNode[*joinedNames.begin()];
                    nameToNode[name]->join(bootNode);
                    joinedNames.insert(name);
                }
            }
        }
        else if (cmd == "leave") {
            if (tokens.size() >= 2) {
                std::string name = tokens[1];
                if (joinedNames.count(name)) {
                    nameToNode[name]->leave();
                    joinedNames.erase(name);
                    std::vector<std::string> sortedJoined;
                    for (auto const& jName : joinedNames) sortedJoined.push_back(jName);
                    std::sort(sortedJoined.begin(), sortedJoined.end(), [&](const std::string& a, const std::string& b) {
                        return nameToNode[a]->getID() < nameToNode[b]->getID();
                    });
                    for (auto const& jName : sortedJoined) nameToNode[jName]->prettyPrint();
                    for (auto const& jName : sortedJoined) nameToNode[jName]->printKeys();
                }
            }
        }
        else if (cmd == "insert") {
            if (tokens.size() >= 3) {
                std::string name = tokens[1];
                int k = std::stoi(tokens[2]);
                std::string v = (tokens.size() >= 4) ? tokens[3] : "None";
                if (nameToNode.count(name)) {
                    nameToNode[name]->insert((uint8_t)k, v);
                    if (!uniqueKeys.count(k)) {
                        insertedKeysOrder.push_back(k);
                        uniqueKeys.insert(k);
                    }
                }
            }
        }
        else if (cmd == "find") {
            if (tokens.size() >= 2) {
                std::string name = tokens[1];
                if (nameToNode.count(name)) {
                    if (tokens.size() == 2) nameToNode[name]->printKeys();
                    else nameToNode[name]->find((uint8_t)std::stoi(tokens[2]));
                }
            }
        }
        else if (cmd == "lookup_all") {
            for (size_t i = 1; i < tokens.size(); ++i) {
                std::string name = tokens[i];
                if (nameToNode.count(name)) {
                    std::cout << "--- Lookup from " << name << " ---" << std::endl;
                    for (int k : insertedKeysOrder) nameToNode[name]->find((uint8_t)k);
                }
            }
        }
        else if (cmd == "find_all") {
            std::vector<std::string> sortedNames;
            for (auto const& [name, node] : nameToNode) if (joinedNames.count(name)) sortedNames.push_back(name);
            std::sort(sortedNames.begin(), sortedNames.end(), [&](const std::string& a, const std::string& b) {
                return nameToNode[a]->getID() < nameToNode[b]->getID();
            });
            for (auto const& name : sortedNames) nameToNode[name]->printKeys();
        }
        else if (cmd == "circle") {
            std::vector<Node*> list;
            for (auto const& name : joinedNames) list.push_back(nameToNode[name]);
            printIdentifierCircle(list);
        }
        else if (cmd == "print_all") {
            std::vector<std::string> sortedNames;
            for (auto const& name : joinedNames) sortedNames.push_back(name);
            std::sort(sortedNames.begin(), sortedNames.end(), [&](const std::string& a, const std::string& b) {
                return nameToNode[a]->getID() < nameToNode[b]->getID();
            });
            for (auto const& name : sortedNames) nameToNode[name]->prettyPrint();
        }
    } catch (...) {}
}

int main() {
    std::map<std::string, Node*> nameToNode;
    std::set<std::string> joinedNames;
    std::vector<int> insertedKeysOrder;
    std::set<int> uniqueKeys;
    std::string line;

    std::cout << "--- Chord Interactive Shell ---" << std::endl;
    printHelp();

    while (true) {
        std::cout << "\n> ";
        if (!std::getline(std::cin, line)) break;
        if (line.empty()) continue;

        std::stringstream ss(line);
        std::string cmd;
        ss >> cmd;

        if (cmd == "exit") break;
        if (cmd == "help") { printHelp(); continue; }
        if (cmd == "run_test_cases") { 
            runTestCases(nameToNode, joinedNames, insertedKeysOrder, uniqueKeys); 
            continue; 
        }

        executeCommand(line, nameToNode, joinedNames, insertedKeysOrder, uniqueKeys);
    }

    for (auto const& [name, node] : nameToNode) delete node;
    return 0;
}
