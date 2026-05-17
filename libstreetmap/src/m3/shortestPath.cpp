#include "shortestPath.h"
#include "m4/timing.h"

// Global adjacency list definition
std::unordered_map<IntersectionIdx, std::vector<StreetSegmentIdx>> adjacencyList;
double Time_in_sec; // Global var to store time taken to travel shortest path
std::vector<segment_helper> Segments2;

float gMaxSpeedLimit = 0;

void loadGraph() {
    Timer load_graph_timer{"load_graph_timer"};
    adjacencyList.clear();  // Clear old data if reloading
    int numIntersections = getNumIntersections();
    adjacencyList.reserve(numIntersections);

    for (IntersectionIdx i = 0; i < numIntersections; i++) {
        int numSegments = getNumIntersectionStreetSegment(i);
        for (int seg_num = 0; seg_num < numSegments; seg_num++) {
            StreetSegmentIdx segIdx = getIntersectionStreetSegment(i, seg_num);

            // Need to check for oneway here
            StreetSegmentInfo segInfo = getStreetSegmentInfo(segIdx);
            gMaxSpeedLimit = std::max(segInfo.speedLimit, gMaxSpeedLimit);
            if (segInfo.from == i) {
                adjacencyList[i].push_back(segIdx);
            } else if (!segInfo.oneWay && segInfo.to == i) {
                // For two-way streets, also add the segment when the intersection is the 'to' node.
                adjacencyList[i].push_back(segIdx);
            }
        }
    }
    Segments2.resize(getNumStreetSegments());
    for(int seg = 0; seg< getNumStreetSegments();seg++){
      StreetSegmentInfo seg_info = getStreetSegmentInfo(seg);  
      Segments2[seg].seg_Info = seg_info;
      Segments2[seg].length = findStreetSegmentLength(seg);

    }
}


// A* Algorithm Implementation for Finding Shortest Path Between Intersections

// Helper function to calculate heuristic (straight-line distance heuristic for A*)
double heuristic(IntersectionIdx a, IntersectionIdx b) {
    LatLon posA = getIntersectionPosition(a);
    LatLon posB = getIntersectionPosition(b);
    return (findDistanceBetweenTwoPoints(posA, posB) / gMaxSpeedLimit);
}

// Function to reconstruct path from the cameFrom map
void reconstructPath(
    std::unordered_map<IntersectionIdx, StreetSegmentIdx>& cameFrom,
    IntersectionIdx current,
    std::vector<StreetSegmentIdx>& out_path) {
    Time_in_sec = 0;

    static const int max_estimated_path_length = 1000;  // Empirically determined
    out_path.reserve(max_estimated_path_length);

    while (cameFrom.find(current) != cameFrom.end()) {
        StreetSegmentIdx seg = cameFrom[current];
        Time_in_sec += (Segments2[seg].length /Segments2[seg].seg_Info.speedLimit);
        out_path.push_back(seg);
        current = (Segments2[seg].seg_Info.from == current) ? Segments2[seg].seg_Info.to : Segments2[seg].seg_Info.from;
    }
    std::reverse(out_path.begin(), out_path.end());
}


// A* search algorithm for shortest path between two intersections
std::vector<StreetSegmentIdx> findPathBetweenIntersections(
    const double turn_penalty,
    const std::pair<IntersectionIdx, IntersectionIdx> intersect_ids) {
    
    IntersectionIdx start = intersect_ids.first;
    IntersectionIdx goal = intersect_ids.second;

    // Edge case: If start == goal, return an empty path
    if (start == goal) return {};

    std::unordered_map<IntersectionIdx, double> gScore;  // Cost from start
    std::unordered_map<IntersectionIdx, double> fScore;  // Estimated total cost
    std::unordered_map<IntersectionIdx, StreetSegmentIdx> cameFrom;  // Path tracking

    const int max_estimated_nodes = 400000; // To reduce resizing (hence boosting performance)
    gScore.reserve(max_estimated_nodes);
    fScore.reserve(max_estimated_nodes);
    cameFrom.reserve(max_estimated_nodes);

    std::priority_queue<Node, std::vector<Node>, NodeComparator> openSet;

    // Initialize scores
    gScore[start] = 0;
    fScore[start] = heuristic(start, goal);
    
    openSet.push({start, fScore[start]});

    std::vector<bool> visited(getNumIntersections(), false); // Track visited nodes

    while (!openSet.empty()) {
        IntersectionIdx current = openSet.top().id;
        openSet.pop();

        if (visited[current]) continue; // Skip if already visited
        visited[current] = true; // Mark as visited

        // If we reached the goal, reconstruct path
        if (current == goal){
            std::vector<StreetSegmentIdx> path;
            reconstructPath(cameFrom, goal, path);   // Because reconstructPath returns a reference
            return path;
        }

        for (StreetSegmentIdx seg : adjacencyList[current]) {
            //StreetSegmentInfo segInfo = getStreetSegmentInfo(seg);
            IntersectionIdx neighbor = (Segments2[seg].seg_Info.from == current) ? Segments2[seg].seg_Info.to : Segments2[seg].seg_Info.from;

            if (visited[neighbor]) continue;  // Skip if already visited  

            double tentative_gScore = gScore[current] + (Segments2[seg].length / Segments2[seg].seg_Info.speedLimit);

            // Apply turn penalty if changing streets
            if (cameFrom.find(current) != cameFrom.end() && Segments2[cameFrom[current]].seg_Info.streetID  != Segments2[seg].seg_Info.streetID) {
                tentative_gScore += turn_penalty;
            }

            if (gScore.find(neighbor) == gScore.end() || tentative_gScore < gScore[neighbor]) {
                cameFrom[neighbor] = seg;
                gScore[neighbor] = tentative_gScore;
                fScore[neighbor] = tentative_gScore + heuristic(neighbor, goal);
                openSet.push({neighbor, fScore[neighbor]});
            }
        }
    }

    return {};  // If no path found, return an empty vector
}
