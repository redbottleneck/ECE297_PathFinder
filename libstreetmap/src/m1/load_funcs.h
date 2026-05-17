/* 

    Contains the declarations for the necessary helper functions in m1.cpp: loadmap. We decided to 
    modularize the pre-computations and grouped them into this file, as to declutter m1.cpp.

*/

#pragma once // Protects against multiple inclusions of this header file.

// STL includes
#include <unordered_set>

// Local includes
#include "m1.h"
#include "StreetsDatabaseAPI.h"
#include "OSMDatabaseAPI.h"
#include <thread>
#include "m4/timing.h"

// Declare global variables as extern as tell the compiler they are defined in another translation unit
extern std::vector<std::vector<StreetSegmentIdx>> Streetsections_of_intersections;
extern std::vector<std::vector<IntersectionIdx>> Intersections_of_street;
extern std::vector<std::vector<IntersectionIdx>> Adjacent_intersections;
extern std::vector<std::unordered_set<IntersectionIdx>> Street_intersection_set;
extern std::vector<std::unordered_set<StreetSegmentIdx>> Streetsections_in_street;
extern std::vector<double> Street_size;
extern std::vector<double> Street_segment_traversal_time;

// key, v = [string prefix, streetids whose name match prefix]
extern std::unordered_map<std::string, std::vector<StreetIdx>> Prefix_to_street_ids;

// OSM data structures
extern std::unordered_map<OSMID, const OSMNode *> Osmid_to_node;
extern std::unordered_map<OSMID, const OSMWay *> Osmid_to_way;


void freePng();


// Helper: Loads the two database files (Streets and OSM) and returns true only if both load successfully.
bool loadDatabaseFiles(const std::string &map_streets_database_filename);

// Helper: Resizes the global vectors based on the number of intersections and streets.
void initializeGlobalStructures();

// Helper: Processes all street segments to populate several global data structures.
// Iterates over every street segment exactly once.
void buildStreetSegmentStructures();

// Helper: Fills in the mapping from intersections to their street segments.
void buildIntersectionStreetSegmentMap();

// Helper: Builds the prefix map for street names. For each street, it iterates over the street name’s
// characters (ignoring spaces) and for every prefix adds an entry mapping the prefix to the street ID.
void buildPrefixToStreetMap();

// Helper: Builds maps from OSM IDs to OSM nodes and ways.
void buildOSMIDMappings();
