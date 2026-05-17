#include "m4.h"
#include "populateMatrix.h"
#include "timing.h"
#include <unordered_set>
#include <unordered_map>

std::vector<CourierSubPath> travelingCourier(
    const float turn_penalty,
    const std::vector<DeliveryInf>& deliveries,
    const std::vector<IntersectionIdx>& depots) {

    Timer total_timer{"total_timer"};

    const int num_deliveries = deliveries.size();
    const int num_depots = depots.size();
    if (num_deliveries == 0 || num_depots == 0) return {};

    // --- Setup: Build unique locations and mapping ---
    std::vector<IntersectionIdx> locations;
    std::unordered_map<IntersectionIdx, int> intersection_to_location_index;
    int current_loc_index = 0;
    for (int i = 0; i < num_depots; ++i) {
        if (intersection_to_location_index.find(depots[i]) == intersection_to_location_index.end()) {
            locations.push_back(depots[i]);
            intersection_to_location_index[depots[i]] = current_loc_index++;
        }
    }

    for (const auto& delivery : deliveries) {
        if (intersection_to_location_index.find(delivery.pickUp) == intersection_to_location_index.end()) {
            locations.push_back(delivery.pickUp);
            intersection_to_location_index[delivery.pickUp] = current_loc_index++;
        }
        if (intersection_to_location_index.find(delivery.dropOff) == intersection_to_location_index.end()) {
            locations.push_back(delivery.dropOff);
            intersection_to_location_index[delivery.dropOff] = current_loc_index++;
        }
    }
    const int actual_num_locations = locations.size();
    std::cerr << "num_loc: " << actual_num_locations << std::endl;
    std::cerr << "num_depots: " << num_depots << std::endl;

    // --- Precompute legality check maps ---
    std::unordered_map<IntersectionIdx, std::vector<int>> pickups_at;
    std::unordered_map<IntersectionIdx, std::vector<int>> dropoffs_at;
    for (int i = 0; i < num_deliveries; ++i) {
        pickups_at[deliveries[i].pickUp].push_back(i);
        dropoffs_at[deliveries[i].dropOff].push_back(i);
    }

    // --- Generate the travel matrix ---
    std::vector<std::vector<PathInfo>> matrix = std::move(generateTravelMatrix(locations, turn_penalty));

    // Create a vector of tuples (depot index, solution segments, total time)
    std::vector<std::tuple<int, std::vector<CourierSubPath>, float>> candidate_solutions;
    candidate_solutions.reserve(num_depots);

    float min_greedy_time = std::numeric_limits<float>::infinity();
    // int best_start_depot_loc_idx = -1;
    std::vector<CourierSubPath> best_greedy_segments;

    for (int start_depot_input_idx = 0; start_depot_input_idx < num_depots; ++start_depot_input_idx) {
        IntersectionIdx start_depot_id = depots[start_depot_input_idx];
        if (intersection_to_location_index.find(start_depot_id) == intersection_to_location_index.end()) {
            continue;
        }

        std::vector<CourierSubPath> best_greedy_for_start_depot;    // best greedy path for this starting depot
        best_greedy_for_start_depot.reserve(num_deliveries + 2);
        float best_greedy_time_for_start_depot = std::numeric_limits<float>::infinity();

        int current_start_depot_loc_idx = intersection_to_location_index.at(start_depot_id);
        
        // Run 100 random iterations with different dropoff and pickup weights and pick best one
        for(int random_iterations = 0; random_iterations < 100; random_iterations++){

            std::vector<CourierSubPath> current_solution_segments;
            current_solution_segments.reserve(num_deliveries + 2);

            float current_total_time = greedyAlgo(
                num_deliveries, num_depots, actual_num_locations, deliveries,
                start_depot_input_idx, locations, matrix, current_solution_segments
            );
            if(current_total_time <= best_greedy_time_for_start_depot){
                best_greedy_time_for_start_depot = current_total_time;
                best_greedy_for_start_depot = current_solution_segments;
            }
        }

        // Save the candidate solution along with its depot index and total travel time
        candidate_solutions.push_back(std::make_tuple(current_start_depot_loc_idx, std::move(best_greedy_for_start_depot), best_greedy_time_for_start_depot));

        // Optionally update the best candidate tracking
        if (!std::get<1>(candidate_solutions.back()).empty() && best_greedy_time_for_start_depot < min_greedy_time) {
            min_greedy_time = best_greedy_time_for_start_depot;
            best_greedy_segments = std::get<1>(candidate_solutions.back());
            // best_start_depot_loc_idx = current_start_depot_loc_idx;
        }
    }

    // Sort candidate solutions by total travel time (lowest first)
    std::sort(candidate_solutions.begin(), candidate_solutions.end(),
        [](const auto& a, const auto& b) {
            return std::get<2>(a) < std::get<2>(b);
        }
    );

    // --- Reconstruct all candidate routes as location indices ---
    std::vector<std::vector<int>> candidate_routes_indices;
    candidate_routes_indices.reserve(candidate_solutions.size());

    for (const auto& candidate : candidate_solutions) {
        int depot_index = std::get<0>(candidate);
        const auto& solution_segments = std::get<1>(candidate);

        std::vector<int> route_indices;
        route_indices.reserve(solution_segments.size() + 1);
        
        // Add the depot index first.
        route_indices.push_back(depot_index);
        
        // For each subpath, add the endpoint's location index.
        for (const auto& subpath : solution_segments) {
            IntersectionIdx end_intersection = subpath.intersections.second;
            if (intersection_to_location_index.count(end_intersection)) {
                route_indices.push_back(intersection_to_location_index.at(end_intersection));
            } else {
                if(PRINT)   std::cerr << "Error: Failed to find index during candidate route reconstruction." << std::endl;
                route_indices.clear();
                break;  // Handle error as appropriate.
            }
        }
        candidate_routes_indices.push_back(std::move(route_indices));
    }




    // --- Iterative 2-Opt Improvement (with specific TimeUpException catch) ---

    // Initialize global best time to a large value
    float globally_best_time = std::numeric_limits<float>::infinity();
    std::vector<int> globally_best_route_indices;
    const float improvement_threshold = 1.0; // Only update global best if improvement is > 1

    if (actual_num_locations > 40) {
        // Iterate over each candidate route (the candidate_solutions vector is sorted by total time)
        #pragma omp parallel for
        for (size_t k = 0; k < candidate_routes_indices.size(); ++k) {
            // For candidate 'k', extract its route and starting total time.
            // Note: candidate_routes_indices[k] corresponds to candidate_solutions[k]
            std::vector<int> current_best_route_indices = candidate_routes_indices[k];
            float current_best_time = std::get<2>(candidate_solutions[k]);
            
            char buf[30];
            snprintf(buf, 30, "Cand %ld's 2opt_timer", k);


            Timer opt_timer{buf};
            bool improvement_made = true;
            int consecutive_no_improvement_passes = 0;
            // int loop = 0;
            // Define a threshold for consecutive passes with no improvement that triggers a perturbation.
            const int noImprovementThreshold = 2;

            try {
                while (true) {
                    // Optionally, compute a route signature here for cycle detection.
                    improvement_made = perform_2opt_iteration(
                        current_best_route_indices, current_best_time,
                        locations, matrix, deliveries,
                        pickups_at, dropoffs_at,
                        num_depots,
                        total_timer // candidate-specific timer
                    );
                    
                        //std::cerr << "DEBUG: current best time updated to " << current_best_time <<" improved: " << improvement_made << " consecuite_no_improvements: "<< consecutive_no_improvement_passes << std::endl;
                    // Update global best only if the improvement is significant.
                    if (globally_best_time - current_best_time > improvement_threshold) {
                        #pragma omp critical
                        {
                            globally_best_time = current_best_time;
                            globally_best_route_indices = current_best_route_indices;
                        }
                        //std::cerr << "DEBUG: Global best time updated to " << globally_best_time << std::endl;
                        consecutive_no_improvement_passes = 0;
                    } else if (!improvement_made) {
                        consecutive_no_improvement_passes++;
                    } 
                    
                    
                    if (consecutive_no_improvement_passes >= noImprovementThreshold) {
                        if(DEBUG)   std::cerr << "DEBUG: Local minimum detected for candidate " << k 
                            << " after " << consecutive_no_improvement_passes 
                            << " passes. Trying perturbation..." << std::endl;
                        
                        // Attempt to perturb the route.
                        if (performPerturbation(current_best_route_indices, locations, deliveries, pickups_at,matrix, dropoffs_at)) {
                            // Recompute cost of the perturbed route.
                            float perturbed_cost = computeRouteCost(current_best_route_indices, matrix);
                            if (perturbed_cost < current_best_time) {
                                current_best_time = perturbed_cost;
                                globally_best_time = current_best_time;
                                globally_best_route_indices = current_best_route_indices;
                                consecutive_no_improvement_passes = 0;
                            } else {
                                consecutive_no_improvement_passes++;
                            }
                        } 
                    

                        if (consecutive_no_improvement_passes >= (noImprovementThreshold * (300/candidate_routes_indices.size()))) {
                        //std::cerr << "Stopping 2-Opt early for candidate " << k 
                      //          << " after " << consecutive_no_improvement_passes 
                    //            << " passes with no improvement." << std::endl;
                            break;
                        }
                    }       
                    
                }
            } catch (const TimeUpException& e) {
                if (globally_best_time - current_best_time > improvement_threshold) {
                    globally_best_time = current_best_time;
                    globally_best_route_indices = current_best_route_indices;
                    std::cerr << "DEBUG: Global best time updated to " << globally_best_time << " in catch block." << std::endl;
                }
            //    std::cerr << "DEBUG: TimeUpException caught for candidate " << k
            //          << "! Elapsed time: " << total_timer.getTimeMs() << " ms" << std::endl;
                //std::cerr << "Time limit exceeded during 2-Opt for candidate " << k
                //      << ". Proceeding with best solution found for this candidate." << std::endl;
            }
        }
        // Run 2opt + perturbations again, but this time with simulated annealing
        /*
        std::cout << "----------------------------------------------------------- Running Simulated Annealing Now" << std::endl;
        for (size_t k = 0; k < candidate_routes_indices.size(); ++k) {
            // For candidate 'k', extract its route and starting total time.
            // Note: candidate_routes_indices[k] corresponds to candidate_solutions[k]
            std::vector<int> current_best_route_indices = candidate_routes_indices[k];
            float current_best_time = std::get<2>(candidate_solutions[k]);
            
            // Timer opt_timer{"2opt_timer"};
            bool improvement_made = true;
            int consecutive_no_improvement_passes = 0;
            // int loop = 0;
            // Define a threshold for consecutive passes with no improvement that triggers a perturbation.
            const int noImprovementThreshold = 2;

            // Simulated annealing tuning parameters
            float cur_temp = 100.0;   // initial temp
            const float cooling_rate = 0.995;

            try {
                while (true) {
                    // Optionally, compute a route signature here for cycle detection.
                    improvement_made = perform_2opt_iteration(
                        current_best_route_indices, current_best_time,
                        locations, matrix, deliveries,
                        pickups_at, dropoffs_at,
                        num_depots,
                        total_timer,  // candidate-specific timer
                        true,
                        cur_temp
                    );
                    
                        //std::cerr << "DEBUG: current best time updated to " << current_best_time <<" improved: " << improvement_made << " consecuite_no_improvements: "<< consecutive_no_improvement_passes << std::endl;
                    // Update global best only if the improvement is significant.
                    if (globally_best_time - current_best_time > improvement_threshold) {
                        globally_best_time = current_best_time;
                        globally_best_route_indices = current_best_route_indices;
                        //std::cerr << "DEBUG: Global best time updated to " << globally_best_time << std::endl;
                        consecutive_no_improvement_passes = 0;
                    } else if (!improvement_made) {
                        consecutive_no_improvement_passes++;
                    } 
                    
                    
                    if (consecutive_no_improvement_passes >= noImprovementThreshold) {
                        if(DEBUG)   std::cerr << "DEBUG: Local minimum detected for candidate " << k 
                            << " after " << consecutive_no_improvement_passes 
                            << " passes. Trying perturbation..." << std::endl;
                        
                        // Attempt to perturb the route.
                        if (performPerturbation(current_best_route_indices, locations, deliveries, pickups_at,matrix, dropoffs_at)) {
                            // Recompute cost of the perturbed route.
                            float perturbed_cost = computeRouteCost(current_best_route_indices, matrix);
                            if (perturbed_cost < current_best_time) {
                                current_best_time = perturbed_cost;
                                globally_best_time = current_best_time;
                                globally_best_route_indices = current_best_route_indices;
                                consecutive_no_improvement_passes = 0;
                            } else {
                                consecutive_no_improvement_passes++;
                            }
                        } 
                    

                        if (consecutive_no_improvement_passes >= (noImprovementThreshold * (300/candidate_routes_indices.size()))) {
                        //std::cerr << "Stopping 2-Opt early for candidate " << k 
                      //          << " after " << consecutive_no_improvement_passes 
                    //            << " passes with no improvement." << std::endl;
                            break;
                        }
                    }
                    cur_temp *= cooling_rate;       
                    
                }
            } catch (const TimeUpException& e) {
                if (globally_best_time - current_best_time > improvement_threshold) {
                    globally_best_time = current_best_time;
                    globally_best_route_indices = current_best_route_indices;
                   std::cerr << "DEBUG: (annealing loop) Global best time updated to " << globally_best_time << " in catch block." << std::endl;
                }
            //    std::cerr << "DEBUG: TimeUpException caught for candidate " << k
            //          << "! Elapsed time: " << total_timer.getTimeMs() << " ms" << std::endl;
                //std::cerr << "Time limit exceeded during 2-Opt for candidate " << k
                //      << ". Proceeding with best solution found for this candidate." << std::endl;
            }
        }
        */
    }
    // --- Reconstruct final CourierSubPath vector ---
    // This part executes regardless of whether the try block completed normally
    // or was exited by the TimeUpException catch.
    std::vector<CourierSubPath> final_solution;
    if (globally_best_route_indices.size() >= 2) {
        final_solution.reserve(globally_best_route_indices.size() - 1);
        for (size_t i = 0; i < globally_best_route_indices.size() - 1; ++i) {
            int start_loc_idx = globally_best_route_indices [i];
            int end_loc_idx = globally_best_route_indices[i + 1];

            if (start_loc_idx >= 0 && start_loc_idx < actual_num_locations &&
                end_loc_idx >= 0 && end_loc_idx < actual_num_locations)
            {
                const PathInfo& path_info = matrix[start_loc_idx][end_loc_idx];
                if(path_info.travel_time == std::numeric_limits<float>::infinity()){
                    std::cerr << "Error: Final path requires an impossible segment ("
                              << start_loc_idx << " -> " << end_loc_idx << "). Returning greedy solution." << std::endl;
                    return best_greedy_segments; // Fallback to original greedy best
                }
                final_solution.push_back(path_info.path);
            } else {
                std::cerr << "Error: Invalid index during final path reconstruction. Returning greedy solution." << std::endl;
                return best_greedy_segments; // Fallback
            }
        }
    } else if (!best_greedy_segments.empty()){
         std::cerr << "Warning: Route indices became invalid. Returning original greedy solution." << std::endl;
         return best_greedy_segments; // Fallback
    }

    return final_solution;
}

bool is_route_legal(
    const std::vector<int>& route_indices, // Sequence of indices in the 'locations' vector
    const std::vector<IntersectionIdx>& locations, // The full list of unique locations
    const std::vector<DeliveryInf>& deliveries, // Details of each delivery
    const std::unordered_map<IntersectionIdx, std::vector<int>>& pickups_at, // Precomputed: IntersectionID -> vector of delivery indices to pickup
    const std::unordered_map<IntersectionIdx, std::vector<int>>& dropoffs_at // Precomputed: IntersectionID -> vector of delivery indices to dropoff
) {
    int num_deliveries = deliveries.size();
    if (num_deliveries == 0) {
        return true; // No deliveries means trivially legal
    }

    // Track which deliveries have been picked up
    std::vector<bool> picked_up(num_deliveries, false);

    // Iterate through the sequence of visited locations in the proposed route
    for (int loc_index : route_indices) {
        // Ensure the location index is valid for the locations vector
        if (loc_index < 0 || loc_index >= locations.size()) {
             std::cerr << "Error: Invalid location index " << loc_index << " in route sequence during legality check." << std::endl;
             return false; // Invalid index makes the route illegal
        }

        IntersectionIdx current_intersection = locations[loc_index];

        // 1. Check for Dropoffs at this intersection
        //    A dropoff is only legal if the item has already been picked up.
        if (dropoffs_at.count(current_intersection)) {
            try {
                 // Using .at() for safety, though .count() check should prevent exception
                 const std::vector<int>& deliveries_to_drop = dropoffs_at.at(current_intersection);
                 for (int delivery_idx : deliveries_to_drop) {
                      // Check bounds for delivery_idx
                     if (delivery_idx < 0 || delivery_idx >= num_deliveries) {
                         std::cerr << "Error: Invalid delivery index " << delivery_idx << " found in dropoffs_at map." << std::endl;
                         return false;
                     }
                     // Check if this specific delivery has been picked up
                     if (!picked_up[delivery_idx]) {
                         // Illegal move: Trying to drop off before pickup
                         return false;
                     }
                 }
            } catch (const std::out_of_range& oor) {
                 // Should not happen due to .count() check, but handle defensively
                 std::cerr << "Error: Out-of-range access in dropoffs_at map despite count check." << std::endl;
                 return false;
            }
        }

        // 2. Process Pickups at this intersection
        //    Mark the corresponding deliveries as picked up.
        if (pickups_at.count(current_intersection)) {
             try {
                 const std::vector<int>& deliveries_to_pickup = pickups_at.at(current_intersection);
                 for (int delivery_idx : deliveries_to_pickup) {
                      // Check bounds for delivery_idx
                     if (delivery_idx < 0 || delivery_idx >= num_deliveries) {
                         std::cerr << "Error: Invalid delivery index " << delivery_idx << " found in pickups_at map." << std::endl;
                         return false;
                     }
                     picked_up[delivery_idx] = true;
                 }
             } catch (const std::out_of_range& oor) {
                  std::cerr << "Error: Out-of-range access in pickups_at map despite count check." << std::endl;
                  return false;
            }
        }
    } // End loop through route indices

    // If the loop completes without finding any illegal dropoffs, the route is legal.
    // Note: This check doesn't guarantee *all* items were eventually dropped off,
    // but it ensures the *order* is correct for any dropoffs that *do* occur.
    // The overall algorithm structure should ensure completeness if a path exists.
    return true;
}

float computeRouteCost(const std::vector<int>& route_indices,
                       const std::vector<std::vector<PathInfo>>& matrix) {
    float cost = 0.0f;
    for (size_t i = 0; i < route_indices.size() - 1; ++i) {
        cost += matrix[route_indices[i]][route_indices[i+1]].travel_time;
    }
    return cost;
}

float getRandomFloat() {    // Return float from 0 - 1
    static std::random_device rd;
    static std::mt19937 gen(rd());
    static std::uniform_real_distribution<float> dis(0.0f, 1.0f);
    return dis(gen);
}

// Returns true if a valid perturbation was applied (i.e. route remains legal), false otherwise.
bool performPerturbation(std::vector<int>& route_indices,
                         const std::vector<IntersectionIdx>& locations,
                         const std::vector<DeliveryInf>& deliveries,
                         const std::unordered_map<IntersectionIdx, std::vector<int>>& pickups_at,
                         const std::vector<std::vector<PathInfo>>& matrix,
                         const std::unordered_map<IntersectionIdx, std::vector<int>>& dropoffs_at) {
    int n = route_indices.size();
    if (n < 4) return false; // Not enough nodes to perturb

    static std::random_device rd;
    static std::mt19937 gen(rd());
    const int maxAttempts = 1; // Try up to 10 perturbations
    const int maxSwaps = 5; // Maximum number of swaps to perform in one attempt

    for (int attempt = 0; attempt < maxAttempts; ++attempt) {
        // Make a candidate copy
        std::vector<IntersectionIdx> candidate_route = route_indices;

        // Determine the number of swaps for this attempt (between 2 and maxSwaps)
        std::uniform_int_distribution<> num_swaps_dist(1, maxSwaps);
        int num_swaps = num_swaps_dist(gen);

        std::uniform_real_distribution<> dist_op(0.0, 1.0);
        if (dist_op(gen) < 0.5) {
            for (int k = 0; k < num_swaps; ++k) {
            // Choose two random indices avoiding the first and last (the depots)
            std::uniform_int_distribution<> dist(1, n - 2);
            int i = dist(gen);
            int j = dist(gen);
            if (i == j) continue;
            std::swap(candidate_route[i], candidate_route[j]);
        }

        // Check if the candidate route is legal
        if (is_route_legal(candidate_route, locations, deliveries, pickups_at, dropoffs_at) && computeRouteCost(candidate_route,matrix) < computeRouteCost(route_indices,matrix) + 4000 ) {
            // If legal, update the route_indices and return true.
            route_indices = candidate_route;
            return true;
        }}
        else{
            std::uniform_int_distribution<> index_dist(1, n - 2);
            int i = index_dist(gen);
            int j = index_dist(gen);
            if (i == j) continue;
            if (i > j) std::swap(i, j);
            std::reverse(candidate_route.begin() + i, candidate_route.begin() + j + 1);
            
                    // Check if the candidate route is legal
        if (is_route_legal(candidate_route, locations, deliveries, pickups_at, dropoffs_at) && computeRouteCost(candidate_route,matrix) < computeRouteCost(route_indices,matrix) + 4000 ) {
            // If legal, update the route_indices and return true.
            route_indices = candidate_route;
            return true;
        }
            
            }
    }
    // If no legal perturbation was found after maxAttempts, return false.
    return false;
}

/*
bool perform_2opt_iteration(
    std::vector<int>& route_indices,
    float& current_total_time,
    const std::vector<IntersectionIdx>& locations,
    const std::vector<std::vector<PathInfo>>& matrix,
    const std::vector<DeliveryInf>& deliveries,
    const std::unordered_map<IntersectionIdx, std::vector<int>>& pickups_at,
    const std::unordered_map<IntersectionIdx, std::vector<int>>& dropoffs_at,
    const int num_depots,
    Timer& timer,
    const bool run_simulated_annealing,
    const float temperature
) {
    int best_i = -1;
    float best_delta = 0.0f;
    std::vector<int> best_route;

    int num_route_points = route_indices.size();
    if (num_route_points < 4) return false;

    Timer two_opt_iteration_timer{"2_opt_iteration_timer"};

    // Remove and store the current ending depot
    int original_ending_depot = route_indices.back();
    route_indices.pop_back(); // We'll re-add a better one later if needed
    --num_route_points;

    float original_cost = computeRouteCost(route_indices, matrix);
    current_total_time = original_cost;

    for (int i = 0; i < num_route_points - 2; ++i) {
        for (int j = i + 2; j < num_route_points; ++j) {
            timer.checkTime();

            std::vector<int> candidate_route = route_indices;
            std::reverse(candidate_route.begin() + i + 1, candidate_route.begin() + j + 1);

            // Find best depot to append
            int last_intersection = candidate_route.back();
            float best_depot_cost = std::numeric_limits<float>::max();
            int best_depot_idx = -1;

            for (int depot = 0; depot < num_depots; depot++) {
                float cost = matrix[last_intersection][depot].travel_time;
                if (cost < best_depot_cost) {
                    best_depot_cost = cost;
                    best_depot_idx = depot;
                }
            }

            if (best_depot_idx == -1) continue; // No depot found, skip

            candidate_route.push_back(best_depot_idx); // Append best depot

            float candidate_cost = computeRouteCost(candidate_route, matrix);
            float delta = candidate_cost - (original_cost + matrix[route_indices.back()][original_ending_depot].travel_time);

            if ((delta < 0 && delta < best_delta) || (run_simulated_annealing && getRandomFloat() < exp(-delta/temperature))) {
                if (is_route_legal(candidate_route, locations, deliveries, pickups_at, dropoffs_at)) {
                    best_delta = delta;
                    best_i = i;
                    best_route = candidate_route;
                }
            }
        }
    }

    if (best_i != -1 && !best_route.empty()) {
        float previous_cost = original_cost + matrix[route_indices.back()][original_ending_depot].travel_time;
        route_indices = best_route;
        current_total_time = computeRouteCost(route_indices, matrix);
        float improvement = previous_cost - current_total_time;

        if (PRINT)
            std::cerr << "2-opt: Previous cost: " << previous_cost 
                      << ", New cost: " << current_total_time 
                      << ", Improvement: " << improvement << std::endl;

        return true;
    } else {
        // If no improvement, restore original depot
        route_indices.push_back(original_ending_depot);
    }

    return false;
}
*/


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
)
{
    int best_i = -1;
    // int best_j = -1;
    float best_delta = 0.0f; // Best improvement (negative delta = improvement)
    // int best_config_idx = -1; // Track which configuration was best

    int num_route_points = route_indices.size();
    if (num_route_points < 4) {
        return false;
    }

    // Calculate current total cost accurately
    float accurate_current_cost = computeRouteCost(route_indices, matrix);
    
    // Ensure our cost tracking is accurate by updating with the freshly calculated cost
    current_total_time = accurate_current_cost;

    // Best candidate route found so far
    std::vector<int> best_candidate;

    // IMPORTANT: Preserve the starting depot by starting from i = 1
    // This ensures the first location (depot) is never moved
    for (int i = 1; i < num_route_points - 2; ++i) {
        for (int j = i + 2; j < num_route_points - 1; ++j) { // Changed from j < num_route_points - 3
            timer.checkTime(); // Check time periodically

            // Skip if any involved index is a depot (except the first and last)
            bool involves_depot = false;
            for (int k = i; k <= j; k++) {
                if (route_indices[k] < num_depots) {
                    involves_depot = true;
                    break;
                }
            }
            if (involves_depot) continue;

            // Extract the segments - keep the first element (depot) fixed and last element (depot) fixed
            std::vector<int> segStart = {route_indices[0]}; // Always preserve first location (depot)
            std::vector<int> segA(route_indices.begin() + 1, route_indices.begin() + i + 1);
            std::vector<int> segB(route_indices.begin() + i + 1, route_indices.begin() + j + 1);
            std::vector<int> segC(route_indices.begin() + j + 1, route_indices.end() - 1);
            std::vector<int> segEnd = {route_indices.back()}; // Always preserve last location (depot)
            
            // First, prepare all segments (original and reversed)
            std::array<std::vector<int>, 6> segments;
            segments[0] = segA; // A
            segments[1] = segB; // B
            segments[2] = segC; // C
            
            // Create reversed versions
            segments[3] = segA; // A'
            std::reverse(segments[3].begin(), segments[3].end());
            
            segments[4] = segB; // B'
            std::reverse(segments[4].begin(), segments[4].end());
            
            segments[5] = segC; // C'
            std::reverse(segments[5].begin(), segments[5].end());
            
            // All possible segment permutations (6 ways to order 3 segments)
            const std::array<std::array<int, 3>, 6> permutations = {{
                {0, 1, 2}, // A, B, C
                {0, 2, 1}, // A, C, B
                {1, 0, 2}, // B, A, C
                {1, 2, 0}, // B, C, A
                {2, 0, 1}, // C, A, B
                {2, 1, 0}  // C, B, A
            }};
            
            // All possible reversal patterns
            const std::array<std::array<bool, 3>, 8> reversal_patterns = {{
                {false, false, false}, // A, B, C
                {false, false, true},  // A, B, C'
                {false, true, false},  // A, B', C
                {false, true, true},   // A, B', C'
                {true, false, false},  // A', B, C
                {true, false, true},   // A', B, C'
                {true, true, false},   // A', B', C
                {true, true, true}     // A', B', C'
            }};

            // Config counter for tracking
            int config_idx = 0;
            
            // Try all combinations
            for (const auto& perm : permutations) {
                for (const auto& rev : reversal_patterns) {
                    config_idx++;
                    
                    // Build candidate route based on this configuration
                    std::vector<int> candidate_route;
                    candidate_route.reserve(route_indices.size());
                    
                    // Always start with the depot
                    // candidate_route.insert(candidate_route.end(), segStart.begin(), segStart.end());
                    candidate_route.push_back(0);   // temporary depot
                    
                    for (int k = 0; k < 3; k++) {
                        int seg_idx = perm[k];              // Which segment (A, B, or C)
                        bool reverse = rev[seg_idx % 3];    // Whether to reverse this segment
                        
                        // Choose the right segment (original or reversed)
                        const auto& segment = segments[seg_idx + (reverse ? 3 : 0)];
                        candidate_route.insert(candidate_route.end(), segment.begin(), segment.end());
                    }
                    
                    // Always end with the depot
                    // candidate_route.insert(candidate_route.end(), segEnd.begin(), segEnd.end());
             
            // Find best START depot to append
             
                    int first_intersection = candidate_route[1];
                    float best_depot_cost = std::numeric_limits<float>::max();
                    int best_depot_idx = -1;

                    for (int depot = 0; depot < num_depots; depot++) {
                        float cost = matrix[depot][first_intersection].travel_time;
                        if (cost < best_depot_cost) {
                            best_depot_cost = cost;
                            best_depot_idx = depot;
                        }
                    }
                    // candidate_route.insert(candidate_route.end(), segEnd.begin(), segEnd.end());

                    candidate_route[0] = best_depot_idx; // best start depot
            // end of finding start depot


            // Find best END depot to append
                    int last_intersection = candidate_route.back();
                    best_depot_cost = std::numeric_limits<float>::max();
                    best_depot_idx = -1;

                    for (int depot = 0; depot < num_depots; depot++) {
                        float cost = matrix[last_intersection][depot].travel_time;
                        if (cost < best_depot_cost) {
                            best_depot_cost = cost;
                            best_depot_idx = depot;
                        }
                    }
                    // candidate_route.insert(candidate_route.end(), segEnd.begin(), segEnd.end());

                    candidate_route.push_back(best_depot_idx); // Append best depot

            // End of finding best depot
                    
                    // Skip the original configuration (no changes)
                    // if (candidate_route == route_indices) continue;
                    
                    // Calculate new route cost
                    float candidate_cost = computeRouteCost(candidate_route, matrix);
                    
                    // Calculate delta (negative = improvement)
                    float delta = candidate_cost - accurate_current_cost;
                    
                    // Only consider valid and improving moves with a meaningful improvement
                    // Add a small threshold to avoid floating point issues
                    if (delta < -0.01f && delta < best_delta) {
                        // Check if route is legal
                        if (is_route_legal(candidate_route, locations, deliveries, pickups_at, dropoffs_at)) {
                            best_delta = delta;
                            best_i = i;
                            // best_j = j;
                            // best_config_idx = config_idx;
                            best_candidate = candidate_route;
                        }
                    }
                }
            }
        }
    }

    // Apply the best improvement found, if any
    if (best_i != -1 && best_delta < -0.01f) {  // Added threshold check
        // Previous cost for reporting improvement
        float previous_cost = current_total_time;
        
        // Update route to best candidate
        route_indices = best_candidate;
        
        // Calculate the new total cost
        current_total_time = computeRouteCost(route_indices, matrix);
        
        // Calculate the actual improvement
        float actual_improvement = previous_cost - current_total_time;
        
        // Only report improvement if it's significant
        if (actual_improvement > 0.01f) {
            // if(PRINT)   std::cerr << "Enhanced 2-opt: Improved route by " << std::fixed << std::setprecision(2) 
            //           << actual_improvement << " units. Config #" << best_config_idx 
            //           << " New cost: " << current_total_time << std::endl;
            return true;
        }
    }
    
    return false;
}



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
    std::vector<CourierSubPath>& solution)
{
    // --- Initial Setup ---
    // solution.clear(); // Ensure the solution vector starts empty
    float total_travel_time = 0.0f; // Initialize total time

    // Timer greedy_timer{"greedy_timer"};   // Measures how long greedyAlgo takes

    // Track delivery status
    std::vector<bool> picked_up(num_deliveries, false);

    // Map intersections to delivery indices for quick lookup
    std::unordered_map<IntersectionIdx, std::vector<int>> pickups_at;
    std::unordered_map<IntersectionIdx, std::vector<int>> dropoffs_at;
    for (int i = 0; i < num_deliveries; ++i) {
        pickups_at[deliveries[i].pickUp].push_back(i);
        dropoffs_at[deliveries[i].dropOff].push_back(i);
    }

    // Track unvisited delivery locations (indices in the 'locations' vector)
    std::unordered_set<int> unvisited;
    for (int i = num_depots; i < num_locations; ++i)    unvisited.insert(i);

    int cur_index = start_depot_index; // Start at the specified depot

    // Weight randomization
    const float dropoff_weight = 1.2 + (rand() % 100) / 300.0;  // 1.2–1.533   (disincentivise dropoffs)
    const float pickup_weight = 1.0 + (rand() % 100) / 200.0;  // 1.0–1.5   (favour pickups)
    const float multi_pickup_weight = 0.15;    // Give a 15% per pickup boost to multi-pickup locations

    // --- Main Greedy Loop ---
    while (!unvisited.empty()) {
        float least_time = std::numeric_limits<float>::infinity();
        int closest_location_index = -1;

        // Find the nearest valid next location
        for (int next_index : unvisited) {
            IntersectionIdx next_intersection = locations[next_index];
            bool legal = true;
            if (dropoffs_at.count(next_intersection)) {
                for (int delivery_idx : dropoffs_at[next_intersection]) {
                    if (!picked_up[delivery_idx]) {
                        legal = false;
                        break;
                    }
                }
            }
            if (!legal) continue;

            float cur_time = matrix[cur_index][next_index].travel_time;
            if (cur_time == std::numeric_limits<float>::infinity()) continue;

            // Encourage pickup (proportional to amount of items picked up) if times are close (within 10% tolerance)
            // if(pickups_at.count(locations[next_index])){    // is pickup
            //     cur_time *= pow(0.9, pickups_at[locations[next_index]].size());
            // }
            if(pickups_at.count(locations[next_index])){    // is pickup
                cur_time *= pow(0.9, pickups_at[locations[next_index]].size());
                cur_time = cur_time * pickup_weight - pickups_at[locations[next_index]].size() * multi_pickup_weight;
            }
            else{   // Is dropoff
                cur_time *= dropoff_weight;
            }

            if (cur_time < least_time) {
                least_time = cur_time;
                closest_location_index = next_index;
            }

        }

        // --- Move to the chosen location ---
        // Add the path segment to the solution
        solution.push_back(matrix[cur_index][closest_location_index].path);
        // Add the time for this segment to the total time
        total_travel_time += least_time; // *** Add time here ***

        // Update current location
        cur_index = closest_location_index;
        IntersectionIdx current_intersection = locations[cur_index];

        // Process pickups (logic remains the same)
        if (pickups_at.count(current_intersection)) {
            for (int delivery_idx : pickups_at[current_intersection]) {
                if (!picked_up[delivery_idx]) {
                    picked_up[delivery_idx] = true;
                }
            }
        }



        // Remove the visited location from the set
        unvisited.erase(closest_location_index);
    } // End while (!unvisited.empty())

    // --- Return to Depot ---
    float least_return_time = std::numeric_limits<float>::infinity();
    int closest_depot_index = -1;

    // Find the closest depot (logic remains the same)
    for (int i = 0; i < num_depots; ++i) {
        float return_time = matrix[cur_index][i].travel_time;
        // If multiple depots are equally close, this picks the one with the lower index.
        // Consider if a specific tie-breaking rule is needed.
        if (return_time < least_return_time) {
            least_return_time = return_time;
            closest_depot_index = i;
        }
    }

    // Add the final path segment back to the chosen depot
    solution.push_back(matrix[cur_index][closest_depot_index].path);
    // Add the time for the return segment
    total_travel_time += least_return_time; // *** Add time here ***


    // Success! Return the calculated total time.
    return total_travel_time;
}
