#pragma once
#include <vector>
using namespace std;
enum class NodeType {
    Number,
    Plus,
    Minus,
    Multiple,
    Divide,

};

struct Node {
    NodeType type;
    vector<Node> h;
    int value;
};
