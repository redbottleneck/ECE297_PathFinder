/* 

    Contains the definitions for the necessary helper functions in m1.cpp: loadmap. We decided to 
    modularize the pre-computations and grouped them into this file, as to declutter m1.cpp.

*/

#include "load_funcs.h"

// Helper: Loads the two database files (Streets and OSM) and returns true only if both load successfully.
bool loadDatabaseFiles(const std::string &map_streets_database_filename) {
    Timer loading_files_timer{"loading_files"};


    bool load_API2_successful = false;
    auto load_API2_thread = std::thread([&]() 
    {
        Timer streets_loading_timer{"streets_loading_timer"};

        load_API2_successful = loadStreetsDatabaseBIN(map_streets_database_filename);
        std::cout << "loadMap: " << map_streets_database_filename << std::endl;
    }
    );


    // Construct the OSM filename by replacing ".streets.bin" with ".osm.bin"
    std::string osm_map = map_streets_database_filename;
    size_t pos = osm_map.find(".streets.bin");
   
    if (pos != std::string::npos)   osm_map.replace(pos, std::string(".streets.bin").length(), ".osm.bin");

    bool load_API1_successful;
    {
        Timer osm_loading_timer{"osm_loading_timer"};
        load_API1_successful = loadOSMDatabaseBIN(osm_map);
    }

    load_API2_thread.join();
    return load_API2_successful && load_API1_successful;
}

// Helper: Resizes the global vectors based on the number of intersections and streets.
void initializeGlobalStructures() {
    Streetsections_of_intersections.resize(getNumIntersections());
    Intersections_of_street.resize(getNumStreets());
    Adjacent_intersections.resize(getNumIntersections());
    Streetsections_in_street.resize(getNumStreets());
    Street_intersection_set.resize(getNumStreets());
    Street_size.resize(getNumStreets(), 0.0);
    Street_segment_traversal_time.resize(getNumStreetSegments(),0.0);
}

// Helper: Processes all street segments to populate several global data structures.
// Iterates over every street segment exactly once.
void buildStreetSegmentStructures() {
    // Create a local vector of unordered sets to track adjacent intersections per intersection
    std::vector<std::unordered_set<IntersectionIdx>> adjacent_intersection_set(getNumIntersections());

    for (StreetSegmentIdx streetsection = 0; streetsection < getNumStreetSegments(); streetsection++) {
        
        StreetSegmentInfo SS_Info = getStreetSegmentInfo(streetsection);
        StreetIdx street = SS_Info.streetID;
        IntersectionIdx from = SS_Info.from;
        IntersectionIdx to = SS_Info.to;
        float speed = SS_Info.speedLimit;

        //calculate segment traversal time
        Street_segment_traversal_time[streetsection] += (findStreetSegmentLength(streetsection)/speed);
      
        // Update street-to-street segment mapping and street length.
        Streetsections_in_street[street].insert(streetsection);
        Street_size[street] += findStreetSegmentLength(streetsection);

        // Update the mapping from a street to its intersections,
        // avoiding duplicates using an unordered_set.
        if (Street_intersection_set[street].insert(from).second)
            Intersections_of_street[street].push_back(from);

        if (Street_intersection_set[street].insert(to).second)
            Intersections_of_street[street].push_back(to);

        // Handle adjacent intersections. For cul-de-sacs (where from == to)
        // and one-way versus two-way street segments, add adjacent intersections
        // while avoiding duplicates.
        if (from == to) {
            if (adjacent_intersection_set[from].insert(from).second)
                Adjacent_intersections[from].push_back(from);

            continue;
        }

        if (SS_Info.oneWay) {
            if (adjacent_intersection_set[from].insert(to).second)
                Adjacent_intersections[from].push_back(to);
        }
        else {
            if (adjacent_intersection_set[from].insert(to).second)
                Adjacent_intersections[from].push_back(to);
    
            if (adjacent_intersection_set[to].insert(from).second)  
                Adjacent_intersections[to].push_back(from);          
        }
    }
}

// Helper: Fills in the mapping from intersections to their street segments.
void buildIntersectionStreetSegmentMap() {
    for (IntersectionIdx intersection = 0; intersection < getNumIntersections(); intersection++){
        int numStreetSegments = getNumIntersectionStreetSegment(intersection);
       
        for (int j = 0; j < numStreetSegments; j++) {
            Streetsections_of_intersections[intersection].push_back(getIntersectionStreetSegment(intersection, j));
        }
    }
}

// Helper: Builds the prefix map for street names. For each street, it iterates over the street name’s
// characters (ignoring spaces) and for every prefix adds an entry mapping the prefix to the street ID.
void buildPrefixToStreetMap() {
    for (StreetIdx street_idx = 0; street_idx < getNumStreets(); street_idx++) {
        
        std::string street_name = getStreetName(street_idx);
        std::string processed_name;
        
        for (char c : street_name) {
            if (c != ' ') {
                processed_name += std::tolower(c);
                Prefix_to_street_ids[processed_name].push_back(street_idx);
            }
        }
    }
}

// Helper: Builds maps from OSM IDs to OSM nodes and ways.
void buildOSMIDMappings() {
    for (unsigned i = 0; i < getNumberOfNodes(); i++) {
        const OSMNode *curNode = getNodeByIndex(i);
        Osmid_to_node[curNode->id()] = curNode;
    }
    for (unsigned i = 0; i < getNumberOfWays(); i++) {
        const OSMWay *curWay = getWayByIndex(i);
        Osmid_to_way[curWay->id()] = curWay;
    }
}
