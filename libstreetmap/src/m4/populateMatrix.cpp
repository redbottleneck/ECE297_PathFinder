#include "populateMatrix.h"

// Function to compute shortest paths using multi-target Dijkstra with parallelization
std::vector<std::vector<PathInfo>> generateTravelMatrix(
    const std::vector<IntersectionIdx>& locations, const float turn_penalty) {
    
    int num_locations = locations.size();
    std::vector<std::vector<PathInfo>> travel_matrix(num_locations, std::vector<PathInfo>(num_locations));
    
    Timer matrix_timer{"matrix_timer"};   // Measures how long generateTravelMatrix takes


    // Parallelize the outer loop - each source can be processed independently
    #pragma omp parallel for
    for (int src_idx = 0; src_idx < num_locations; src_idx++) {
        // These data structures need to be thread-local
        std::unordered_map<IntersectionIdx, float> shortest_time;
        std::unordered_map<IntersectionIdx, StreetSegmentIdx> came_from;
        
        // Reserve space to reduce resizing overhead
        shortest_time.reserve(getNumIntersections());
        came_from.reserve(getNumIntersections());
        
        IntersectionIdx source = locations[src_idx];
        shortest_time.clear();
        came_from.clear();
        
        std::priority_queue<Node, std::vector<Node>, NodeComparator> pq;
        std::unordered_set<IntersectionIdx> shortest_path_found_for;
        shortest_path_found_for.reserve(locations.size()); 
        
        pq.push({source, 0.0});
        shortest_time[source] = 0.0;
        
        while (!pq.empty()) {
            IntersectionIdx cur = pq.top().id;
            float cur_time = pq.top().fScore; // Here we're using the fcost field, but it's really the gcost
            pq.pop();
            
            for (StreetSegmentIdx seg : adjacencyList[cur]) {
                IntersectionIdx neighbor = (Segments2[seg].seg_Info.from == cur) 
                    ? Segments2[seg].seg_Info.to : Segments2[seg].seg_Info.from;
                
                float travel_time = Segments2[seg].length / Segments2[seg].seg_Info.speedLimit;
                // Apply turn penalty if changing streets
                if (came_from.find(cur) != came_from.end() && 
                    Segments2[came_from[cur]].seg_Info.streetID != Segments2[seg].seg_Info.streetID) {
                    travel_time += turn_penalty;
                }
                
                float new_time = cur_time + travel_time;
                if (shortest_time.find(neighbor) == shortest_time.end() || new_time < shortest_time[neighbor]) {
                    shortest_time[neighbor] = new_time;
                    came_from[neighbor] = seg;
                    pq.push({neighbor, new_time});
                }
            }
        }
        
        // Store results in the travel matrix using reconstructPath
        for (int dest_idx = 0; dest_idx < num_locations; dest_idx++) {
            IntersectionIdx destination = locations[dest_idx];
            std::vector<StreetSegmentIdx> path;
            if (came_from.find(destination) != came_from.end()) {
                reconstructPath(came_from, destination, path);
            }
            travel_matrix[src_idx][dest_idx] = {{{source, destination}, path}, shortest_time[destination]};
        }
    }
    
    return travel_matrix;
}