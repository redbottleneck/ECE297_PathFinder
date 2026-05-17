#pragma once  // Prevent multiple inclusions

#include <vector>
#include <unordered_map>
#include <queue>
#include <limits>
#include <cmath>
#include "m1.h"
#include "m3.h"




// Our new node structure to store in the priority queue.
struct Node {
    IntersectionIdx id;
    double fScore; // The total estimated cost for this node.
};

// Comparison functor: we want the node with the lowest fScore on top.
struct NodeComparator {
    bool operator()(const Node &a, const Node &b) const {
        return a.fScore > b.fScore;
    }
};

struct segment_helper{
    StreetSegmentInfo seg_Info;
    double length;
};

// Global adjacency list (IntersectionIdx → Connected Street Segments)
extern std::unordered_map<IntersectionIdx, std::vector<StreetSegmentIdx>> adjacencyList;
extern double Time_in_sec;
extern std::vector<segment_helper> Segments2;

// Loads the street graph into an adjacency list (called when the map is loaded)
void loadGraph();

// Helper function to calculate heuristic (straight-line distance heuristic for A*)
double heuristic(IntersectionIdx a, IntersectionIdx b);

// Function to reconstruct path from the cameFrom map
void reconstructPath(
    std::unordered_map<IntersectionIdx, StreetSegmentIdx>& cameFrom,
    IntersectionIdx current, 
    std::vector<StreetSegmentIdx>& out_path);

