/* 
 * Copyright 2025 University of Toronto
 *
 * Permission is hereby granted, to use this software and associated 
 * documentation files (the "Software") in course work at the University 
 * of Toronto, or for personal use. Other uses are prohibited, in 
 * particular the distribution of the Software either publicly or to third 
 * parties.
 *
 * The above copyright notice and this permission notice shall be included in 
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR 
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, 
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE 
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER 
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 */
// STL includes
#include <iostream>
#include <cmath>
#include <unordered_set>

// Local Includes
#include "m1.h"
#include "StreetsDatabaseAPI.h"
#include "OSMDatabaseAPI.h"
#include "load_funcs.h"
#include "m2.h"
#include "shortestPath.h"
#include "../m4/timing.h"

// GLOBAL VARIABLES
std::vector<std::vector<StreetSegmentIdx>> Streetsections_of_intersections;
std::vector<std::vector<IntersectionIdx>> Intersections_of_street;
std::vector<std::vector<IntersectionIdx>> Adjacent_intersections;
std::vector<std::unordered_set<IntersectionIdx>> Street_intersection_set;
std::vector<std::unordered_set<StreetSegmentIdx>> Streetsections_in_street;
std::vector<double> Street_size;
std::vector<double> Street_segment_traversal_time;

// key, v = [string prefix, streetids whose name match prefix]
std::unordered_map<std::string, std::vector<StreetIdx>> Prefix_to_street_ids;

// OSM data structures
std::unordered_map<OSMID, const OSMNode *> Osmid_to_node;
std::unordered_map<OSMID, const OSMWay *> Osmid_to_way;


// Main loadMap function that calls the helper functions.
bool loadMap(std::string map_streets_database_filename) {
    Timer loading_timer{"loading_timer"};
    // Load the street and OSM databases.
    bool load_successful = loadDatabaseFiles(map_streets_database_filename);

    if(!load_successful)    return load_successful;

    initializeGlobalStructures();           // Initialize global data structures.

    {
        Timer other_load_stuff{"other_load_stuff"};

        auto buildStreetSegmentStructures_thread = std::thread(buildStreetSegmentStructures);
        auto buildIntersectionStreetSegmentMap_thread = std::thread(buildIntersectionStreetSegmentMap);
        auto buildPrefixToStreetMap_thread = std::thread(buildPrefixToStreetMap);
        auto buildOSMIDMappings_thread = std::thread(buildOSMIDMappings);
        auto loadGraph_thread = std::thread(loadGraph);

        buildStreetSegmentStructures_thread.join();
        buildIntersectionStreetSegmentMap_thread.join();
        buildPrefixToStreetMap_thread.join();
        buildOSMIDMappings_thread.join();
        loadGraph_thread.join();


        // buildStreetSegmentStructures();         // Build data structures from street segments.
    
        // buildIntersectionStreetSegmentMap();    // Map intersections to their corresponding street segments.
    
        // buildPrefixToStreetMap();               // Build the prefix map for street name lookup.
        
        // buildOSMIDMappings();                   // Build OSM ID to node/way mappings.
    }

    // loadGraph(); // For M3

    return load_successful;
}

void closeMap() {
    Streetsections_of_intersections.clear();
    Streetsections_of_intersections.shrink_to_fit(); // optional

    Intersections_of_street.clear();
    Intersections_of_street.shrink_to_fit(); // optional

    Adjacent_intersections.clear();
    Adjacent_intersections.shrink_to_fit(); // optional

    Street_intersection_set.clear();
    Street_intersection_set.shrink_to_fit(); // optional

    Streetsections_in_street.clear();
    Streetsections_in_street.shrink_to_fit(); // optional

    Prefix_to_street_ids.clear();

    freePng();
    Street_size.clear();
    Street_segment_traversal_time.clear();


 
    closeStreetDatabase();
    closeOSMDatabase();
}

// Returns the distance between two (latitude, longitude) coordinates in meters.
// Speed Requirement --> moderate
// Author: Nikhil
double findDistanceBetweenTwoPoints(LatLon point_1, LatLon point_2) { 
    // Convert latitude and longitude to radians
    double lat1_rad = point_1.latitude() * kDegreeToRadian;
    double lat2_rad = point_2.latitude() * kDegreeToRadian;
    double lon1_rad = point_1.longitude() * kDegreeToRadian;
    double lon2_rad = point_2.longitude() * kDegreeToRadian;

    // Compute the average latitude in radians
    double avgLat = (lat1_rad + lat2_rad) / 2.0;

    // Compute Cartesian coordinates
    double x1 = kEarthRadiusInMeters * lon1_rad * cos(avgLat);
    double y1 = kEarthRadiusInMeters * lat1_rad;

    double x2 = kEarthRadiusInMeters * lon2_rad * cos(avgLat);
    double y2 = kEarthRadiusInMeters * lat2_rad;

    // Compute the distance using the Pythagorean theorem
    return sqrt(pow(x2 - x1, 2.0) + pow(y2 - y1, 2.0));
}

// Returns the length of the given street segment in meters.
// Speed Requirement --> moderate
// Author: Rehan
double findStreetSegmentLength(StreetSegmentIdx street_segment_id) {
    double SS_Length = 0;
    // Retrieving street segment info
    StreetSegmentInfo SS_Info = getStreetSegmentInfo(street_segment_id);

    //Checking if street segment is straight or curved
    int CP = SS_Info.numCurvePoints;

    // Getting start and end postions of the street segment
    // End position
    LatLon SS_End = getIntersectionPosition(SS_Info.to);
    // Start position
    LatLon SS_Start = getIntersectionPosition(SS_Info.from);
    // Temp postion to traverse curved segment
    LatLon Temp = SS_Start;
    LatLon Temp_End;

    if (CP != 0) {
        // Need to sum distance of each curve segment
        // Loop goes through CP number of curve segments
        for (int i = 0; i < CP; i++) {
            // Temp_End holds ith curve seg end point
            Temp_End = getStreetSegmentCurvePoint(street_segment_id, i);
            
            // Calling distance function and storing segment length in "SS_Length"
            SS_Length += findDistanceBetweenTwoPoints(Temp, Temp_End);
            
            // Traversing cure segment by making ith curve seg end point the new start point
            Temp = Temp_End;
        }
        SS_Length += findDistanceBetweenTwoPoints(Temp_End, SS_End);
    }
    else { // Segment is a straight street
        // Calling distance function and stroing segment length in "SS_Length"
        SS_Length = findDistanceBetweenTwoPoints(SS_Start, SS_End);
    }

    return SS_Length;
}

// Returns the travel time to drive from one end of a street segment
// to the other, in seconds, when driving at the speed limit.
// Note: (time = distance/speed_limit)
// Speed Requirement --> high
// Author: Rehan
double findStreetSegmentTravelTime(StreetSegmentIdx street_segment_id) {
    return Street_segment_traversal_time[street_segment_id];
}

// Returns the angle (in radians) that you would need to turn as you exit
// src_street_segment_id and enter dst_street_segment_id, if they share an
// intersection.
// If a street segment is not completely straight, use the last piece of the
// segment closest to the shared intersection.
// If the two street segments do not share an intersection, return a constant
// NO_ANGLE, which is defined above.
// Speed Requirement --> none
// Author: Rehan
// Edited: Nikhil - prevented div by 0 and acos input out of range
double findStreetSegmentTurnAngle(StreetSegmentIdx src_street_segment_id, StreetSegmentIdx dst_street_segment_id) {
    StreetSegmentInfo src_info = getStreetSegmentInfo(src_street_segment_id);
    StreetSegmentInfo dst_info = getStreetSegmentInfo(dst_street_segment_id);

    LatLon intersection, Start, End;
    int src_cp = src_info.numCurvePoints;
    int dst_cp = dst_info.numCurvePoints;

    // Determine the shared intersection and set Start and End points accordingly
    if (src_info.to == dst_info.from) {
        intersection = getIntersectionPosition(src_info.to);
        Start = (src_cp == 0) ? getIntersectionPosition(src_info.from) 
                              : getStreetSegmentCurvePoint(src_street_segment_id, src_cp - 1);
        End = (dst_cp == 0) ? getIntersectionPosition(dst_info.to) 
                            : getStreetSegmentCurvePoint(dst_street_segment_id, 0);
    } else if (src_info.to == dst_info.to) {
        intersection = getIntersectionPosition(src_info.to);
        Start = (src_cp == 0) ? getIntersectionPosition(src_info.from) 
                              : getStreetSegmentCurvePoint(src_street_segment_id, src_cp - 1);
        End = (dst_cp == 0) ? getIntersectionPosition(dst_info.from) 
                            : getStreetSegmentCurvePoint(dst_street_segment_id, dst_cp - 1);
    } else if (src_info.from == dst_info.from) {
        intersection = getIntersectionPosition(src_info.from);
        Start = (src_cp == 0) ? getIntersectionPosition(src_info.to) 
                              : getStreetSegmentCurvePoint(src_street_segment_id, 0);
        End = (dst_cp == 0) ? getIntersectionPosition(dst_info.to) 
                            : getStreetSegmentCurvePoint(dst_street_segment_id, 0);
    } else if (src_info.from == dst_info.to) {
        intersection = getIntersectionPosition(src_info.from);
        Start = (src_cp == 0) ? getIntersectionPosition(src_info.to) 
                              : getStreetSegmentCurvePoint(src_street_segment_id, 0);
        End = (dst_cp == 0) ? getIntersectionPosition(dst_info.from) 
                            : getStreetSegmentCurvePoint(dst_street_segment_id, dst_cp - 1);
    } else  return NO_ANGLE;

    // Constructs sides of triangle to apply cosine law
    double a = findDistanceBetweenTwoPoints(Start, intersection);
    double b = findDistanceBetweenTwoPoints(intersection, End);
    double c = findDistanceBetweenTwoPoints(Start, End);

    if (a == 0 || b == 0)   return NO_ANGLE; // Prevent division by zero

    double summation = (pow(a, 2) + pow(b, 2) - pow(c, 2));
    double quotient = std::clamp(summation / (2 * a * b), -1.0, 1.0); // Ensure within valid range for acos
    double theta = acos(quotient);

    return M_PI - theta;
}


// Returns all intersections reachable by traveling down one street segment
// from the given intersection. (hint: you can't travel the wrong way on a 1-way
// street)
// The returned vector should NOT contain duplicate intersections.
// Corner case: cul-de-sacs can connect an intersection to itself (from and to
// intersection on street segment are the same). In that case include the
// intersection in the returned vector (no special handling needed).
// Speed Requirement --> high
// Author: Danny
std::vector<IntersectionIdx> findAdjacentIntersections(IntersectionIdx intersection_id) {
    return Adjacent_intersections[intersection_id];
}

// Returns the geographically nearest intersection (i.e. as the crow flies) to
// the given position.
// Speed Requirement --> none
// Author: Nikhil
IntersectionIdx findClosestIntersection(LatLon my_position) {
    IntersectionIdx closest_intersection_id = -1;
    double closest_dist = MAXFLOAT;  // Current closest dist, updates as we loops through intersections
 
    // Loop through intersections, keeping track of the closest one as we do so
    for (IntersectionIdx intersection = 0; intersection < getNumIntersections(); intersection++){
        double cur_dist = findDistanceBetweenTwoPoints(my_position, getIntersectionPosition(intersection));
        
        // If we find a closer intersection, replace closest_intersection_id with it
        if(cur_dist < closest_dist){  
            closest_dist = cur_dist;
            closest_intersection_id = intersection;
        }
    }   
 
    return closest_intersection_id;
}

// Returns the street segments that connect to the given intersection.
// Speed Requirement --> high
// Author: Danny
std::vector<StreetSegmentIdx> findStreetSegmentsOfIntersection(IntersectionIdx intersection_id) {
    return Streetsections_of_intersections[intersection_id];
}

// Returns all intersections along the given street.
// There should be no duplicate intersections in the returned vector.
// Speed Requirement --> high
// Author: Danny
std::vector<IntersectionIdx> findIntersectionsOfStreet(StreetIdx street_id) {
    return Intersections_of_street[street_id];
}

// Return all intersection ids at which the two given streets intersect.
// This function will typically return one intersection id for streets that
// intersect and a length 0 vector for streets that do not. For unusual curved
// streets it is possible to have more than one intersection at which two
// streets cross.
// There should be no duplicate intersections in the returned vector.
// Speed Requirement --> high
// Author: Danny
std::vector<IntersectionIdx> findIntersectionsOfTwoStreets(std::pair<StreetIdx, StreetIdx> street_ids) {

    const std::unordered_set<IntersectionIdx> &street_1 = Street_intersection_set[street_ids.first];
    std::vector<IntersectionIdx> Common_intersections;
    
    for (IntersectionIdx intersection : Intersections_of_street[street_ids.second]) {

        if (street_1.find(intersection) != street_1.end())  Common_intersections.push_back(intersection);
    }

    return Common_intersections;
}

// Returns all street ids corresponding to street names that start with the
// given prefix.
// The function should be case-insensitive to the street prefix.
// The function should ignore spaces.
//  For example, both "bloor " and "BloOrst" are prefixes to
//  "Bloor Street East".
// If no street names match the given prefix, this routine returns an empty
// (length 0) vector.
// You can choose what to return if the street prefix passed in is an empty
// (length 0) string, but your program must not crash if street_prefix is a
// length 0 string.
// Speed Requirement --> high
// Author: Nikhil
std::vector<StreetIdx> findStreetIdsFromPartialStreetName(std::string street_prefix) {
    // Normalize: convert prefix to lowercase and remove spaces
    std::string processed_prefix = "";

    for (char c : street_prefix) {
        if (c != ' ') processed_prefix += std::tolower(c);
    }

    return Prefix_to_street_ids[processed_prefix];  // Return the matching street ids
}

// Returns the length of a given street in meters.
// Speed Requirement --> high
// Author: Rehan
double findStreetLength(StreetIdx street_id) {
    return Street_size[street_id];
}

// Return the smallest axis-aligned rectangle that contains all the
// intersections and curve points of the given street (i.e. the min,max
// latitude and longitude bounds that can just contain all points of the
// street).
// Speed Requirement --> none
// Author: Nikhil
LatLonBounds findStreetBoundingBox(StreetIdx street_id) {
    double min_lat = std::numeric_limits<double>::max();
    double max_lat = std::numeric_limits<double>::lowest();
    double min_lon = std::numeric_limits<double>::max();
    double max_lon = std::numeric_limits<double>::lowest();

    // Loop over all street segments belonging to street
    for (StreetSegmentIdx segment_id = 0; segment_id < getNumStreetSegments(); segment_id++) {
        StreetSegmentInfo seg_info = getStreetSegmentInfo(segment_id);

        // Check if this segment belongs to street
        if (seg_info.streetID == street_id) {
            // Check from/to intersections
            LatLon from_pos = getIntersectionPosition(seg_info.from);
            LatLon to_pos = getIntersectionPosition(seg_info.to);

            min_lat = std::min({min_lat, from_pos.latitude(), to_pos.latitude()});
            max_lat = std::max({max_lat, from_pos.latitude(), to_pos.latitude()});
            min_lon = std::min({min_lon, from_pos.longitude(), to_pos.longitude()});
            max_lon = std::max({max_lon, from_pos.longitude(), to_pos.longitude()});

            // Check curve points
            for (int i = 0; i < seg_info.numCurvePoints; i++) {
                LatLon curve_point = getStreetSegmentCurvePoint(segment_id, i);
                min_lat = std::min(min_lat, curve_point.latitude());
                max_lat = std::max(max_lat, curve_point.latitude());
                min_lon = std::min(min_lon, curve_point.longitude());
                max_lon = std::max(max_lon, curve_point.longitude());
            }
        }
    }

    return LatLonBounds{LatLon(min_lat, min_lon), LatLon(max_lat, max_lon)};
}

// Returns the nearest point of interest of the given type (e.g. "restaurant")
// to the given position.
// Speed Requirement --> none
// Author: Nikhil
POIIdx findClosestPOI(LatLon my_position, std::string poi_type) {
    POIIdx closest_poi_idx = -1;
    double closest_dist = MAXFLOAT;  // Current closest dist, updates as we loops through intersections
    
    // Loop through POIs, keeping track of the closest one as we do so
    for (POIIdx poi_idx = 0; poi_idx < getNumPointsOfInterest(); poi_idx++){

        // Skip past POI that aren't of the type we're looking for
        if(getPOIType(poi_idx) != poi_type) continue;   

        double cur_dist = findDistanceBetweenTwoPoints(my_position, getPOIPosition(poi_idx));
        
        if(cur_dist < closest_dist){  // If we find a closer POI, replace closest_POI_Id with it
            closest_dist = cur_dist;
            closest_poi_idx = poi_idx;
        }
    }   
    return closest_poi_idx; 
}

// Returns the area of the given closed feature in square meters.
// Assume a non self-intersecting polygon (i.e. no holes).
// Return 0 if this feature is not a closed polygon.
// Speed Requirement --> moderate
// Author: Rehan
double findFeatureArea(FeatureIdx feature_id) {
    double area = 0;
    double sum_of_areas = 0;

    int FP = getNumFeaturePoints(feature_id);
    LatLon FP_current = getFeaturePoint(feature_id, 0);
    LatLon FP_inital = getFeaturePoint(feature_id, 0);
    LatLon FP_final = getFeaturePoint(feature_id, FP - 1);
    LatLon temp;

    if (FP < 3) {
        return 0;
    } else if (FP_current.latitude() != FP_final.latitude()) {
        return 0;
    } else if (FP_final.longitude() != FP_current.longitude()) {
        return 0;
    }

    // Compute an average latitude (in radians) from all feature points.
    double sum_lat = 0;
    for (int i = 0; i < FP; i++) {
        sum_lat += getFeaturePoint(feature_id, i).latitude();
    }
    double avg_lat_rad = (sum_lat / FP) * kDegreeToRadian;

    // Loop over each segment of the feature.
    for (int i = 0; i < FP; i++) {
        temp = getFeaturePoint(feature_id, i);  // i % FP is unnecessary since i < FP

        double lat1_rad = FP_current.latitude() * kDegreeToRadian;
        double lat2_rad = temp.latitude() * kDegreeToRadian;
        double lon1_rad = FP_current.longitude() * kDegreeToRadian;
        double lon2_rad = temp.longitude() * kDegreeToRadian;

        // Compute Cartesian coordinates using the average latitude for the x conversion.
        double x1 = kEarthRadiusInMeters * lon1_rad * cos(avg_lat_rad);
        double y1 = kEarthRadiusInMeters * lat1_rad;
        double x2 = kEarthRadiusInMeters * lon2_rad * cos(avg_lat_rad);
        double y2 = kEarthRadiusInMeters * lat2_rad;

        sum_of_areas += (x1 * y2) - (x2 * y1);
        FP_current = temp;
    }

    // Compute the final segment connecting the last point to the initial point.
    double lat1_rad = FP_current.latitude() * kDegreeToRadian;
    double lat2_rad = FP_inital.latitude() * kDegreeToRadian;
    double lon1_rad = FP_current.longitude() * kDegreeToRadian;
    double lon2_rad = FP_inital.longitude() * kDegreeToRadian;

    double x1 = kEarthRadiusInMeters * lon1_rad * cos(avg_lat_rad);
    double y1 = kEarthRadiusInMeters * lat1_rad;
    double x2 = kEarthRadiusInMeters * lon2_rad * cos(avg_lat_rad);
    double y2 = kEarthRadiusInMeters * lat2_rad;

    sum_of_areas += (x1 * y2) - (x2 * y1);

    area = fabs(sum_of_areas) / 2;

    return area;
}

// Returns the length of the OSMWay that has the given OSMID, in meters.
// To implement this function you will have to  access the OSMDatabaseAPI.h
// functions.
// Speed Requirement --> high
// Author: Danny
double findWayLength(OSMID way_id) {

    double length = 0;
    const OSMWay *way = Osmid_to_way[way_id];
    const std::vector<OSMID> &nodes = getWayMembers(way);

    for (int i = 0; i < nodes.size() - 1; i++) {
        OSMID from_node = nodes[i];
        OSMID to_node = nodes[i + 1];
        length += findDistanceBetweenTwoPoints(Osmid_to_node[from_node]->coords(), Osmid_to_node[to_node]->coords());
    }

    return length;
}

// Return the value associated with this key on the specified OSMNode.
// If this OSMNode does not exist in the current map, or the specified key is
// not set on the specified OSMNode, return an empty string.
// Speed Requirement --> high
// Author: Nikhil
std::string getOSMNodeTagValue(OSMID osm_id, std::string key) {

    const OSMNode* node = Osmid_to_node[osm_id];

    // Loop through tags of the node till we find the key we're looking for
    for(int i = 0; i < getTagCount(node); ++i){
        auto[cur_key, value] = getTagPair(node, i); // Key and value are strings
        if(key == cur_key)  return value;
    }    

    std::string test;
    return test;    
}
