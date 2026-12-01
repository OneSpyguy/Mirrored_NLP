#include "MarkovChain.h"

// Add an edge for each pair of neighboring words. O(A)
void MarkovChain::addSource(const std::vector<std::string>& tokens) {
    for (int i = 0; i < (int)tokens.size() - 1; i++) {
        std::string from = tokens[i];
        std::string to = tokens[i + 1];

        if (transitions[from].count(to) == 0) {
            edge_count++;
        }
        transitions[from][to]++;
        out_totals[from]++;
    }

    // The last word is still a vertex
    if (!tokens.empty()) {
        transitions[tokens.back()];
    }
}

// O(1)
bool MarkovChain::hasEdge(const std::string& from, const std::string& to) const {
    return edgeWeight(from, to) > 0;
}

// count() and at() don't add missing words like [] would. O(1)
int MarkovChain::edgeWeight(const std::string& from, const std::string& to) const {
    if (transitions.count(from) == 0) {
        return 0;
    }
    if (transitions.at(from).count(to) == 0) {
        return 0;
    }
    return transitions.at(from).at(to);
}

// P(to | from) = edge weight / total weight leaving "from". O(1)
double MarkovChain::transitionProbability(const std::string& from, const std::string& to) const {
    if (out_totals.count(from) == 0) {
        return 0.0;
    }
    return (double)edgeWeight(from, to) / out_totals.at(from);
}

// Fraction of the text's word pairs that are edges. Copy = 1.0, no match = 0.0. O(M)
double MarkovChain::similarity(const std::vector<std::string>& tokens) const {
    if (tokens.size() < 2) {
        return 0.0;
    }

    int matched = 0;
    int pair_count = 0;
    for (int i = 0; i < (int)tokens.size() - 1; i++) {
        if (hasEdge(tokens[i], tokens[i + 1])) {
            matched++;
        }
        pair_count++;
    }
    return (double)matched / pair_count;
}

// O(1)
int MarkovChain::getVertexCount() const {
    return (int)transitions.size();
}

// O(1)
int MarkovChain::getEdgeCount() const {
    return edge_count;
}

// O(V + E)
void MarkovChain::clear() {
    transitions.clear();
    out_totals.clear();
    edge_count = 0;
}
