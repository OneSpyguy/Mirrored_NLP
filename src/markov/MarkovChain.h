#pragma once

#include <string>
#include <unordered_map>
#include <vector>

// Directed, weighted graph. Each word is a vertex.
// Edge from -> to means "to" came right after "from". The weight is how many times.
class MarkovChain {
private:
    // Adjacency list: transitions[from][to] = edge weight
    std::unordered_map<std::string, std::unordered_map<std::string, int>> transitions;

    // out_totals[from] = total weight of edges leaving "from"
    std::unordered_map<std::string, int> out_totals;

    int edge_count = 0;

public:
    void addSource(const std::vector<std::string>& tokens);
    bool hasEdge(const std::string& from, const std::string& to) const;
    int edgeWeight(const std::string& from, const std::string& to) const;
    double transitionProbability(const std::string& from, const std::string& to) const;
    double similarity(const std::vector<std::string>& tokens) const;
    int getVertexCount() const;
    int getEdgeCount() const;
    void clear();
};
