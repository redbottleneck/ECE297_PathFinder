#pragma once

#include <iomanip>
#include "shortestPath.h"
#include "m4.h"
#include "timing.h"
#include <vector>
#include <unordered_map>
#include <unordered_set>
#include <queue>
#include <omp.h>
#include <random>

struct PathInfo {
    // std::vector<StreetSegmentIdx> path;
    CourierSubPath path;
    float travel_time;
};


// Compute shortest paths using multi-target Dijkstra
std::vector<std::vector<PathInfo>> generateTravelMatrix(
    const std::vector<IntersectionIdx>& locations, const float turn_penalty);

float greedyAlgo(
    // Parameters describing the problem setup
    const int num_deliveries,
    const int num_depots,
    const int num_locations,
    const std::vector<DeliveryInf>& deliveries,
    int start_depot_index, // Specify the starting depot index

    // Large data structures passed by const reference (read-only)
    const std::vector<IntersectionIdx>& locations,
    const std::vector<std::vector<PathInfo>>& matrix,

    // Solution vector passed by reference (to be populated)
    std::vector<CourierSubPath>& solution);
    
bool is_route_legal(
    const std::vector<int>& route_indices, // Sequence of indices in the 'locations' vector
    const std::vector<IntersectionIdx>& locations, // The full list of unique locations
    const std::vector<DeliveryInf>& deliveries, // Details of each delivery
    const std::unordered_map<IntersectionIdx, std::vector<int>>& pickups_at, // Precomputed: IntersectionID -> vector of delivery indices to pickup
    const std::unordered_map<IntersectionIdx, std::vector<int>>& dropoffs_at // Precomputed: IntersectionID -> vector of delivery indices to dropoff
);

bool perform_2opt_iteration(
    std::vector<int>& route_indices,
    float& current_total_time,
    const std::vector<IntersectionIdx>& locations,
    const std::vector<std::vector<PathInfo>>& matrix,
    const std::vector<DeliveryInf>& deliveries,
    const std::unordered_map<IntersectionIdx, std::vector<int>>& pickups_at,
    const std::unordered_map<IntersectionIdx, std::vector<int>>& dropoffs_at,
    const int num_depots,
    Timer& timer
);

float getRandomFloat();    // Return float from 0 - 1 (for annealing)


float computeRouteCost(const std::vector<int>& route_indices,
                       const std::vector<std::vector<PathInfo>>& matrix);

bool performPerturbation(std::vector<int>& route_indices,
                         const std::vector<IntersectionIdx>& locations,
                         const std::vector<DeliveryInf>& deliveries,
                         const std::unordered_map<IntersectionIdx, std::vector<int>>& pickups_at,
                         const std::vector<std::vector<PathInfo>>& matrix,
                         const std::unordered_map<IntersectionIdx, std::vector<int>>& dropoffs_at);                       