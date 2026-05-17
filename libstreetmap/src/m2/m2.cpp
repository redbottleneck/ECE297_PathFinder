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

#include "m2.h"
#include "m3/m3_display.h"
#include <chrono>
#include "m1.h"
#include "StreetsDatabaseAPI.h"
#include "ezgl/application.hpp"
#include "ezgl/color.hpp"
#include "ezgl/graphics.hpp"
#include "ezgl/rectangle.hpp"
#include "m1/load_funcs.h"
#include <filesystem>
#include "m2_helpers.h"
#include "m3/path_drawer.h"

#define rough_icon_size 8



ezgl::surface* g_categorySurfaces[static_cast<int>(POICategory::UNKNOWN) + 1] = { nullptr };
std::vector<POIDrawData> g_poiDrawData;

ezgl::application *global_app = nullptr;
// GLOBAL VARIABLES
std::string Search_bar_text1, Search_bar_text2; // Globals for findIntersectionBtnCbk to access
std::string Current_map_name = "";
std::vector<Intersection_data> Intersections;
std::vector<IntersectionIdx> Highlighted_intersections_ids;
std::vector<IntersectionIdx> Start_intersections_ids;
std::vector<IntersectionIdx> End_intersections_ids;
std::vector<IntersectionIdx> Clicked_intersections_ids;
std::vector<SegmentData> Segments;
std::vector<feature_data> Features;
GtkWidget *Scroll_window;
//std::vector<const OSMNode*> Stations;
std::vector<const OSMNode*> Sub_stations;
extern std::unordered_map<OSMID, const OSMWay *> Osmid_to_way;
float Avg_lat;
double Aspect_ratio;
bool Dark_mode = false;
bool Subway_btn = false;
bool clicked = false;
std::unordered_set<std::string> City_regions;
ezgl::rectangle Initial_world;
const double SLOPE = 4.0 / 0.071; // ~56.338
const double INTERCEPT = -4.0 - (SLOPE * 0.02); // ~ -5.126
double Cur_map_width_km = 0.0; // Width of our map in meters
const char* Poi_icon_paths[static_cast<int>(POICategory::UNKNOWN) + 1] = {
   "libstreetmap/src/icon_images/medicine.png",           // HEALTHCARE
   "libstreetmap/src/icon_images/cutlery.png",              // FOOD_BEVERAGE
   "libstreetmap/src/icon_images/theater.png",     // ENTERTAINMENT
   "libstreetmap/src/icon_images/scholarship.png",          // EDUCATION
   "libstreetmap/src/icon_images/store-management.png",     // RETAIL_SERVICES
   "libstreetmap/src/icon_images/wheel.png",                // TRANSPORTATION
   "libstreetmap/src/icon_images/goverment.png",            // GOVERNMENT
   "libstreetmap/src/icon_images/church.png",             // RELIGIOUS
   "libstreetmap/src/icon_images/electricity.png",          // AMENITIES
   "libstreetmap/src/icon_images/agent.png",                // REAL_ESTATE
   "libstreetmap/src/icon_images/medal_5782894.png",        // SPORTS
   "libstreetmap/src/icon_images/pet-friendly_18271960.png",  // PET_SERVICES
   "libstreetmap/src/icon_images/unknown_5978100.png"         // UNKNOWN
};

std::unordered_set<std::string> minor_roads = {
      "Invalid", "tertiary", "unclassified", "residential", "tertiary_link"
   };
const char* train_path = "libstreetmap/src/icon_images/train.png";
ezgl::surface* train = ezgl::renderer::load_png(train_path);

std::vector<const OSMNode*> findStations() {
   Sub_stations.clear();
   for (int i = 0; i < getNumberOfNodes(); ++i) { //For loop goes through each node 
      const OSMNode *tempNode = getNodeByIndex(i);

      // Checking if node is a subway station based on its tag
      for (auto j=0; j<getTagCount(tempNode);j++) {
         auto nodeTag = getTagPair(tempNode, j);

         if (nodeTag.first == "station" && nodeTag.second == "subway") {
            Sub_stations.push_back(tempNode); //adding node to suStations vector
            break;
         }
      }
   }
   return Sub_stations; //returns vector holding all stations
}

// Light mode segment styles
const std::unordered_map<std::string, SegmentStyle> lightModeStyles = {
   {"motorway", {ezgl::color(252, 163, 17, 255), 6, ezgl::line_dash::none}},   // Vibrant orange
   {"motorway_link", {ezgl::color(252, 163, 17, 255), 6, ezgl::line_dash::none}},
   {"trunk", {ezgl::color(255, 187, 51, 255), 5, ezgl::line_dash::none}},     // Orange-yellow
   {"trunk_link", {ezgl::color(255, 187, 51, 255), 5, ezgl::line_dash::none}},
   {"primary", {ezgl::color(255, 204, 77, 255), 4, ezgl::line_dash::none}},   // Light orange
   {"primary_link", {ezgl::color(255, 204, 77, 255), 4, ezgl::line_dash::none}},
   {"secondary", {ezgl::color(255, 222, 130, 255), 4, ezgl::line_dash::none}},// Pale yellow
   {"secondary_link", {ezgl::color(255, 222, 130, 255), 4, ezgl::line_dash::none}},
   {"tertiary", {ezgl::color(255, 240, 160, 255), 3, ezgl::line_dash::none}}, // Very light yellow
   {"tertiary_link", {ezgl::color(255, 240, 160, 255), 3, ezgl::line_dash::none}},
   {"unclassified", {ezgl::color(210, 210, 210, 255), 3, ezgl::line_dash::none}}, // Medium gray
   {"residential", {ezgl::color(190, 190, 190, 255), 3, ezgl::line_dash::none}},  // Darker gray
};

// Dark mode segment styles
const std::unordered_map<std::string, SegmentStyle> darkModeStyles = {
   {"motorway", {ezgl::color(255, 140, 0, 255), 6, ezgl::line_dash::none}},   // Bright orange
   {"motorway_link", {ezgl::color(255, 140, 0, 255), 6, ezgl::line_dash::none}},
   {"trunk", {ezgl::color(255, 180, 60, 255), 5, ezgl::line_dash::none}},     // Warm yellow-orange
   {"trunk_link", {ezgl::color(255, 180, 60, 255), 5, ezgl::line_dash::none}},
   {"primary", {ezgl::color(255, 204, 77, 255), 4, ezgl::line_dash::none}},   // Golden yellow
   {"primary_link", {ezgl::color(255, 204, 77, 255), 4, ezgl::line_dash::none}},
   {"secondary", {ezgl::color(230, 190, 100, 255), 4, ezgl::line_dash::none}},// Muted yellow
   {"secondary_link", {ezgl::color(230, 190, 100, 255), 4, ezgl::line_dash::none}},
   {"tertiary", {ezgl::color(200, 180, 120, 255), 3, ezgl::line_dash::none}}, // Yellow-greenish
   {"tertiary_link", {ezgl::color(200, 180, 120, 255), 3, ezgl::line_dash::none}},
   {"unclassified", {ezgl::color(100, 100, 120, 255), 3, ezgl::line_dash::none}}, // Dark blue-gray
   {"residential", {ezgl::color(80, 80, 100, 255), 3, ezgl::line_dash::none}},    // Darker gray-blue
};

// Light mode feature colors
const std::unordered_map<FeatureType, ezgl::color> lightFeatureStyles = {
   {UNKNOWN, ezgl::color(220, 150, 150, 255)},
   {PARK, ezgl::color(144, 238, 144, 255)},       // LightGreen
   {BEACH, ezgl::color(255, 218, 185, 255)},     // Peach Puff
   {LAKE, ezgl::color(176, 224, 230, 255)},      // PowderBlue
   {RIVER, ezgl::color(175, 238, 238, 255)},     // Pale Turquoise
   {ISLAND, ezgl::color(238, 232, 170, 255)},    // Pale Goldenrod
   {BUILDING, ezgl::color(241, 220, 167, 255)},  // Light Brown
   {GREENSPACE, ezgl::color(152, 251, 152, 255)},// PaleGreen
   {GOLFCOURSE, ezgl::color(143, 188, 143, 255)},// DarkSeaGreen
   {STREAM, ezgl::color(176, 196, 222, 255)},    // LightSteelBlue
   {GLACIER, ezgl::color(245, 245, 255, 255)}    // Almost white
};

// Dark mode feature colors
const std::unordered_map<FeatureType, ezgl::color> darkFeatureStyles = {
   {UNKNOWN, ezgl::color(180, 100, 100, 255)},
   {PARK, ezgl::color(50, 100, 50, 255)},        // Dark green
   {BEACH, ezgl::color(150, 110, 80, 255)},      // Darker sand tone
   {LAKE, ezgl::color(50, 100, 120, 255)},       // Deep blue
   {RIVER, ezgl::color(70, 130, 150, 255)},      // Dark cyan
   {ISLAND, ezgl::color(180, 150, 60, 255)},     // Muted gold
   {BUILDING, ezgl::color(80, 80, 80, 255)},     // Darker gray
   {GREENSPACE, ezgl::color(60, 120, 60, 255)},  // Deep green
   {GOLFCOURSE, ezgl::color(80, 140, 80, 255)},  // Darker green
   {STREAM, ezgl::color(60, 120, 140, 255)},     // Muted blue
   {GLACIER, ezgl::color(200, 200, 220, 255)}    // Dimmed ice tone
};

void populateCityRegionsFromDir(const std::string &dir_path)
{
   // Iterate over all files in dir_path
   for (auto &entry : std::filesystem::directory_iterator(dir_path)) {
      std::string filename = entry.path().filename().string();
      int pos = filename.find(".");
      if(filename[pos+1] == 's')
      {
         //Extract the city name from the front
         // e.g. "toronto_canada" from "toronto_canada.streets.bin"
         std::string city = filename.substr(0, pos);

         // 3) Insert into the set
         City_regions.insert(city);
      }
   }
   
}


void loadCategoryIcons() {
   for (int i = 0; i < static_cast<int>(POICategory::UNKNOWN) + 1; i++) {
      std::string iconPath = Poi_icon_paths[i];
      // Add images if filepath exists
      if (std::filesystem::exists(iconPath)) {
         g_categorySurfaces[i] = ezgl::renderer::load_png(iconPath.c_str());
      } else {
         g_categorySurfaces[i] = nullptr; // or assign a default icon
      }
   }
   
   Start_surface = ezgl::renderer::load_png("libstreetmap/src/icon_images/start.png");
   End_surface = ezgl::renderer::load_png("libstreetmap/src/icon_images/end.png");


}

std::string getPOICategoryName(POICategory cat) {
   switch (cat) {
      case POICategory::HEALTHCARE:      return "Healthcare";
      case POICategory::FOOD_BEVERAGE:    return "Food & Beverage";
      case POICategory::ENTERTAINMENT:    return "Entertainment";
      case POICategory::EDUCATION:        return "Education";
      case POICategory::RETAIL_SERVICES:  return "Retail Services";
      case POICategory::TRANSPORTATION:   return "Transportation";
      case POICategory::GOVERNMENT:       return "Government";
      case POICategory::RELIGIOUS:        return "Religious";
      case POICategory::AMENITIES:        return "Amenities";
      case POICategory::REAL_ESTATE:      return "Real Estate";
      case POICategory::SPORTS:           return "Sports";
      case POICategory::PET_SERVICES:     return "Pet Services";
      case POICategory::UNKNOWN:          return "Unknown";
      default:                          return "Unknown";
   }
}

// Release memory
void freePng(){
   for (int i = 0; i < static_cast<int>(POICategory::UNKNOWN) + 1; ++i) {
      if (g_categorySurfaces[i] != nullptr) {
         ezgl::renderer::free_surface(g_categorySurfaces[i]);
         g_categorySurfaces[i] = nullptr;
      }
   }

   ezgl::renderer::free_surface(Start_surface);
   ezgl::renderer::free_surface(End_surface);
}

int featureDrawPriority(FeatureType ft)
{
   switch(ft) {
      case LAKE:
      return 1; //water
      case ISLAND:
      case BEACH:
         return 2; // land 
      case RIVER:
      case STREAM:
      case PARK:
      case GREENSPACE:
         return 3; // nature layer
      case GOLFCOURSE:   
      case BUILDING:
         return 4; // buildings on top
      default:
         return 3; // everything else in some middle layer
   }
}


// Convert between coordinate systems
ezgl::point2d xyFromLatLon(LatLon latlon){
   return { 
      kEarthRadiusInMeters * kDegreeToRadian * latlon.longitude() * cos(Avg_lat * kDegreeToRadian),
      kEarthRadiusInMeters * kDegreeToRadian * latlon.latitude()
   };
}

LatLon LatLonFromXY(ezgl::point2d point){
   return LatLon(
      point.y / (kEarthRadiusInMeters * kDegreeToRadian),
      point.x / (kEarthRadiusInMeters * kDegreeToRadian * cos(Avg_lat * kDegreeToRadian))
   );
}


POICategory getPOICategory(const std::string &poiType) {
   // Convert poiType to lowercase for case-insensitive matching.
   std::string type = poiType;
   std::transform(type.begin(), type.end(), type.begin(), [](unsigned char c) {
      return std::tolower(c);
   });

   // Define static unordered sets for each category.
   static const std::unordered_set<std::string> healthcare = {
      "hospital", "emergency_room", "doctors", "clinic", "pharmacy", "dentist",
      "orthodonists", "orthodontist", "cosmetic_surgery", "dentures", "enthodontics",
      "massage", "beauty", "weightloss", "weight_loss", "chiropodist", "reflexology",
      "addiction_clinic", "natural_medicine", "naturopathy", "hearing_aids"
   };

   static const std::unordered_set<std::string> food = {
      "cafe;fast_food", "cafe;bakery", "cafe", "fast_food", "restaurant", "old_restaurant",
      "deli", "food_court", "pub", "bar", "juice_bar", "ice_cream", "brewery",
      "cater", "internet_cafe"
   };

   static const std::unordered_set<std::string> entertainment = {
      "theatre;studio", "theatre", "cinema", "music_venue", "arts_centre", "banquet_hall",
      "event_venue", "events_hall", "karaoke_box", "karaoke", "nightclub", "stripclub",
      "casino", "private_club", "bingo", "music_lessons", "music_school", "photography_club",
      "studio", "ballet", "splash_pad"
   };

   static const std::unordered_set<std::string> education = {
      "art_school", "art school", "montessori_school", "kindergarten", "school", "prep_school",
      "language_school", "english_school", "university", "college", "tutoring", "tutor",
      "tutoring_centre", "student_union", "student_services", "registrars_office",
      "research_institute", "testcenter", "driving_school", "training", "childcare"
   };

   static const std::unordered_set<std::string> retail = {
      "e-commerce service", "coworking_space", "web_design", "campaign_office", "mp_office",
      "mpp_office", "employment", "answering_service", "employment_office", "employment_agency",
      "employment_services", "consulting", "financial_group", "financial_advice",
      "office_supplies", "money_transfer", "money_lender", "bank", "bureau_de_change",
      "courier", "printing", "rental_office", "staffing_services", "call_centre",
      "marketplace", "parcel_pickup", "parcel_locker", "payment_terminal",
      "equipment_rental", "watch_repair"
   };

   static const std::unordered_set<std::string> transportation = {
      "parking_space", "parking", "parking_entrance", "car_rental", "car_sharing",
      "bicycle_rental", "bicycle_parking", "rv_rental", "bus_station", "taxi",
      "ferry_terminal", "station", "loading_dock", "vehicle_inspection", "car_wash",
      "mechanic", "fuel", "bicycle_repair_station"
   };

   static const std::unordered_set<std::string> government = {
      "prison", "police", "fire_station", "courthouse", "post_office", "post_box",
      "post_depot", "public_building", "community_centre", "seniors_society",
      "social_services", "public_bookcase", "tax", "customs_brokers", "security",
      "security_office"
   };

   static const std::unordered_set<std::string> religious = {
      "place_of_worship", "rectory", "wedding_chapel", "fortune_teller", "psychic", "kollel"
   };

   static const std::unordered_set<std::string> amenities = {
      "lockers", "fridge", "toilets", "message_board", "charging_station", "vending_machine",
      "drinking_water", "telephone", "sign", "clock", "fountain", "waste_disposal",
      "waste_transfer_station", "waste_basket", "waste_basket;recycling", "recycling",
      "carts", "bench", "traffic_tickets", "grave_yard"
   };

   static const std::unordered_set<std::string> real_estate = {
      "proposed_condo", "condo", "construction", "bathroom remodeler", "storage", "moving"
   };

   static const std::unordered_set<std::string> sports = {
      "soccer_club", "gymnasium", "pool; fitness centre; ice rinks", "martial_arts",
      "dojo", "ballet"
   };

   static const std::unordered_set<std::string> pet_services = {
      "dog_boarding", "pet_spa", "animal_boarding", "veterinary"
   };

   if (healthcare.find(type) != healthcare.end())              return POICategory::HEALTHCARE;
   else if (food.find(type) != food.end())                     return POICategory::FOOD_BEVERAGE;
   else if (entertainment.find(type) != entertainment.end())   return POICategory::ENTERTAINMENT;
   else if (education.find(type) != education.end())           return POICategory::EDUCATION;
   else if (retail.find(type) != retail.end())                 return POICategory::RETAIL_SERVICES;
   else if (transportation.find(type) != transportation.end()) return POICategory::TRANSPORTATION;
   else if (government.find(type) != government.end())         return POICategory::GOVERNMENT;
   else if (religious.find(type) != religious.end())           return POICategory::RELIGIOUS;
   else if (amenities.find(type) != amenities.end())           return POICategory::AMENITIES;
   else if (real_estate.find(type) != real_estate.end())       return POICategory::REAL_ESTATE;
   else if (sports.find(type) != sports.end())                 return POICategory::SPORTS;
   else if (pet_services.find(type) != pet_services.end())     return POICategory::PET_SERVICES;
   else                                                        return POICategory::UNKNOWN;
}



void initializePOIDrawData() {
   int poiCount = getNumPointsOfInterest();
   g_poiDrawData.resize(poiCount);
   
   for (int i = 0; i < poiCount; i++) {
      // Convert latitude/longitude to screen coordinates.
      LatLon ll = getPOIPosition(i);
      ezgl::point2d xy = xyFromLatLon(ll);
      
      // Get the POI type and determine its category.
      std::string poiType = getPOIType(i);
      POICategory cat = getPOICategory(poiType);
      
      // Populate the basic POI draw data.
      g_poiDrawData[i].xy_loc = xy;
      g_poiDrawData[i].cat = cat;
      
      // Retrieve the OSM node ID for this POI.
      OSMID node_id = getPOIOSMNodeID(i);
      
      // Retrieve extra tag information using getOSMNodeTagValue.
      // For phone, try "phone" first, then "contact:phone".
      g_poiDrawData[i].phone = getOSMNodeTagValue(node_id, "phone");
      if (g_poiDrawData[i].phone.empty()) {
         g_poiDrawData[i].phone = getOSMNodeTagValue(node_id, "contact:phone");
      }
      
      // For email, try "email" then "contact:email".
      g_poiDrawData[i].email = getOSMNodeTagValue(node_id, "email");
      if (g_poiDrawData[i].email.empty()) {
         g_poiDrawData[i].email = getOSMNodeTagValue(node_id, "contact:email");
      }
      
      // Retrieve opening hours, cuisine, and wheelchair attributes.
      g_poiDrawData[i].opening_hours = getOSMNodeTagValue(node_id, "opening_hours");
      g_poiDrawData[i].cuisine = getOSMNodeTagValue(node_id, "cuisine");
      g_poiDrawData[i].wheelchair = getOSMNodeTagValue(node_id, "wheelchair");
   }
}


void repopulateStreetList(ezgl::application *app) {
   // Get the store from your UI
   GtkListStore *list_store_ptr = GTK_LIST_STORE(app->get_object("gtkListStore1"));
   
   // Clear out any old entries
   gtk_list_store_clear(list_store_ptr);

   // Re-populate with the new street names from the newly loaded map
   GtkTreeIter iter;
   for (StreetIdx street_id = 0; street_id < getNumStreets(); street_id++) {
      gtk_list_store_append(list_store_ptr, &iter);
      gtk_list_store_set(list_store_ptr, &iter, 0, getStreetName(street_id).c_str(), -1);
   }
}

// Returns true if this rectangle overlaps 'other'; false otherwise.
bool rectanglesOverlap(const ezgl::rectangle &a, const ezgl::rectangle &b) {
   // If one rectangle is to the left of the other
   if (a.right() < b.left() || b.right() < a.left()) {
      return false;
   }

   // If one rectangle is above the other
   if (a.top() < b.bottom() || b.top() < a.bottom()) {
      return false;
   }

   // Otherwise, they must overlap
   return true;
}

bool compareFeatures(const feature_data &a, const feature_data &b){
   return a.draw_priority < b.draw_priority;
}

bool isAllowed(const std::string &tag) {
   static const std::unordered_set<std::string> allowed_highway_tags = {
      "motorway", "trunk", "primary", "secondary", "tertiary",
      "unclassified", "residential", "motorway_link", "trunk_link",
      "primary_link", "secondary_link", "tertiary_link"
   };
   return allowed_highway_tags.find(tag) != allowed_highway_tags.end();
}

// Draws points normalizing for zoom (based on percentage of screen dimension)
// I.e. coord should always appear at the same point in the window regardless of zoom
double mapPctToX(ezgl::rectangle& vis_world, double pct){
   return vis_world.left() + pct/100 * vis_world.width();
}

double mapPctToY(ezgl::rectangle& vis_world, double pct){
   return vis_world.bottom() + pct/100 * vis_world.height();
}

void drawDistanceScale(ezgl::renderer *r) {
   double scale = (r->get_visible_world().width()) / Initial_world.width();

   const double windowWidthKm = Cur_map_width_km * scale; // How big our window is in km
   const double portionOfScreen = 0.20;   // How much of window SHOULD IDEALLY scale take up

   double scaleLengthKm = windowWidthKm * portionOfScreen;
   if(scaleLengthKm > 75)   scaleLengthKm = 100;
   else if(scaleLengthKm > 25)   scaleLengthKm = 50;
   else if(scaleLengthKm > 15)   scaleLengthKm = 25;
   else if(scaleLengthKm > 7.5)   scaleLengthKm = 10;
   else if(scaleLengthKm > 3.5)   scaleLengthKm = 5;
   else if(scaleLengthKm > 1.5)   scaleLengthKm = 2;
   else if(scaleLengthKm > 0.75)   scaleLengthKm = 1;
   else if(scaleLengthKm > 0.25)   scaleLengthKm = 0.5;
   else if(scaleLengthKm > 0.075)   scaleLengthKm = 0.1;
   else   scaleLengthKm = 0.05;

   const double pctOfScreen = scaleLengthKm/windowWidthKm;    // how much of the window scale WILL takeup

   ezgl::rectangle vis_world(r->get_visible_world());
   double world_width_XY = vis_world.width();

   // Scale should take up 25% of screen, and we want 5 (4 + 1) tick marks
   const float scale_length = world_width_XY * pctOfScreen, tick_interval = scale_length / 4;

   // Assume the scale is at the bottom of the window
   float start_x = mapPctToX(vis_world, 5);  // Starting X position
   float start_y = mapPctToY(vis_world, 5);  // Y position where the scale is drawn
   float end_x = start_x + scale_length;  // End of the scale on X-axis

   r->set_color(Dark_mode ? ezgl::WHITE : ezgl::BLACK);
   r->set_line_width(0);
   r->draw_line({start_x, start_y}, {end_x, start_y});   // Draw the main scale line

   // Draw tick marks at intervals
   float x_coord = start_x;
   for (int i = 0; i < 2; i++) { // Top ticks
      r->draw_line({x_coord, mapPctToY(vis_world, 5)}, {x_coord, mapPctToY(vis_world, 6)});  // Vertical ticks
      x_coord += 2*tick_interval;
   }
   r->draw_line({end_x, mapPctToY(vis_world, 5)}, {end_x, mapPctToY(vis_world, 6)});  // Last tick

   x_coord = start_x + tick_interval;
   for (int i = 0; i < 2; i++) { // bottom ticks
      r->draw_line({x_coord, mapPctToY(vis_world, 5)}, {x_coord, mapPctToY(vis_world, 4)});  // Vertical ticks
      x_coord += 2*tick_interval;
   }

   // If less than 1, print one decimal place, otherwise 0
   std::stringstream label;
   if(scaleLengthKm < 1.0) label << scaleLengthKm * 1000 << " m";
   else label << scaleLengthKm << " km";
   r->set_font_size(10);
   r->draw_text({end_x + 0.03*world_width_XY, start_y}, label.str());
}

// For directional indication of segments
Arrow precomputeArrow(ezgl::point2d center, double angle, double shaft_length, double arrowhead_size) {
   Arrow arrow;

   // Compute shaft start and end points
   arrow.shaft_start = center;
   arrow.shaft_end = ezgl::point2d(center.x + shaft_length * cos(angle), center.y + shaft_length * sin(angle));

   // Arrowhead angles (pointing *backwards* at ±135 degrees from the shaft)
   double arrowhead_angle_offset = 3 * M_PI / 4; // 135 degrees

   // Compute arrowhead points correctly
   arrow.arrowhead_1 = ezgl::point2d(
      arrow.shaft_end.x + arrowhead_size * cos(angle + arrowhead_angle_offset),
      arrow.shaft_end.y + arrowhead_size * sin(angle + arrowhead_angle_offset)
   );
   arrow.arrowhead_2 = ezgl::point2d(
      arrow.shaft_end.x + arrowhead_size * cos(angle - arrowhead_angle_offset),
      arrow.shaft_end.y + arrowhead_size * sin(angle - arrowhead_angle_offset)
   );

   return arrow;
}

// Fast drawing function (just takes precomputed points)
void drawArrow(ezgl::renderer* r, const Arrow& arrow,ezgl::color color) {
   r->set_color(color);
   r->set_line_width(3);
   r->draw_line(arrow.shaft_start, arrow.shaft_end);
   r->draw_line(arrow.shaft_end, arrow.arrowhead_1);
   r->draw_line(arrow.shaft_end, arrow.arrowhead_2);
}


// Precomputes feature and line segment colours
void setColours(){
   // Choose appropriate color maps based on mode
   const auto& segmentStyles = Dark_mode ? darkModeStyles : lightModeStyles;
   const auto& featureStyles = Dark_mode ? darkFeatureStyles : lightFeatureStyles;

   // Apply styles to road segments
   for (auto& seg : Segments) {
      auto it = segmentStyles.find(seg.highway_tag);
      if (it != segmentStyles.end()) {
         seg.style = it->second;
      } else {
         seg.style = {Dark_mode ? ezgl::color(60, 60, 80, 255) : ezgl::color(170, 170, 170, 255), 3, ezgl::line_dash::none};
      }
   }

   // Apply styles to features
   for (auto& feat : Features) {
      auto it = featureStyles.find(feat.type);
      feat.style = (it != featureStyles.end()) ? it->second : (Dark_mode ? ezgl::color(139, 69, 19, 255) : ezgl::color(241, 220, 167, 255));
   }
}

// Helper: Compute the bounding latitudes/longitudes from intersections and set avgLat.
void computeIntersectionBoundsAndAvgLat(LatLon &min_lat, LatLon &max_lat) {
   min_lat = getIntersectionPosition(0);
   max_lat = min_lat;
   for (int id = 0; id < getNumIntersections(); ++id) {
      LatLon pos = getIntersectionPosition(id);
      min_lat = LatLon(std::min(min_lat.latitude(), pos.latitude()),
                        std::min(min_lat.longitude(), pos.longitude()));
      max_lat = LatLon(std::max(max_lat.latitude(), pos.latitude()),
                        std::max(max_lat.longitude(), pos.longitude()));
   }
   Avg_lat = (min_lat.latitude() + max_lat.latitude()) / 2.0;
}

// Helper: Set each intersection's screen coordinate and name.
void assignIntersectionsXY() {
   Intersections.resize(getNumIntersections());
   for (int id = 0; id < getNumIntersections(); ++id) {
      Intersections[id].xy_loc = xyFromLatLon(getIntersectionPosition(id));
      Intersections[id].name = getIntersectionName(id);
   }
}


// Helper: Load street segments.
void loadStreetSegments() {
   Segments.resize(getNumStreetSegments());
   for (int seg = 0; seg < getNumStreetSegments(); seg++) {
      StreetSegmentInfo seg_info = getStreetSegmentInfo(seg);
      ezgl::point2d start_pos = xyFromLatLon(getIntersectionPosition(seg_info.from));
      std::vector<ezgl::point2d> segment_points;
      segment_points.push_back(start_pos);
      
      // Add curve points if the segment is curved.
      for (int i = 0; i < seg_info.numCurvePoints; ++i) {
            segment_points.push_back(xyFromLatLon(getStreetSegmentCurvePoint(seg, i)));
      }
      // Ending point.
      ezgl::point2d end_pos = xyFromLatLon(getIntersectionPosition(seg_info.to));
      segment_points.push_back(end_pos);
      
      Segments[seg].points = segment_points;
      Segments[seg].highway_tag = "Invalid";
      Segments[seg].centre = (start_pos + end_pos) * 0.5;
      
      float angle_rad = atan2(end_pos.y - start_pos.y, end_pos.x - start_pos.x);
      Segments[seg].angle = angle_rad;  // You might round or adjust as needed.
      Segments[seg].arrow_loc = Segments[seg].centre + ezgl::point2d(sin(angle_rad), cos(angle_rad)) * 7;
      Segments[seg].arrow = precomputeArrow(Segments[seg].arrow_loc, Segments[seg].angle);
      
      // Retrieve highway tag from the corresponding OSMWay.
      const OSMWay *way = Osmid_to_way[seg_info.wayOSMID];
      if (way) {
         int tagCount = getTagCount(way);
         for (int i = 0; i < tagCount; ++i) {
            auto [tagKey, tagValue] = getTagPair(way, i);
            if (tagKey == "highway" && isAllowed(tagValue)) {
               Segments[seg].highway_tag = tagValue;
               break;
            }
         }
      }
   }
   // Precompute the drawing style for segments.
   setColours();
}

// Helper: Load features.
void loadFeatures() {
   Features.resize(getNumFeatures());
   for (int feat = 0; feat < getNumFeatures(); feat++) {
      Features[feat].type = getFeatureType(feat);
      Features[feat].draw_priority = featureDrawPriority(Features[feat].type);
      Features[feat].name = getFeatureName(feat);
      Features[feat].closed = (getFeaturePoint(feat, 0) == getFeaturePoint(feat, getNumFeaturePoints(feat) - 1));
      
      std::vector<ezgl::point2d> fpoints;
      ezgl::point2d min_point = xyFromLatLon(getFeaturePoint(feat, 0));
      ezgl::point2d max_point = min_point;
      
      for (int i = 0; i < getNumFeaturePoints(feat); i++) {
            ezgl::point2d point = xyFromLatLon(getFeaturePoint(feat, i));
            min_point.x = std::min(min_point.x, point.x);
            min_point.y = std::min(min_point.y, point.y);
            max_point.x = std::max(max_point.x, point.x);
            max_point.y = std::max(max_point.y, point.y);
            fpoints.push_back(point);
      }
      Features[feat].points = fpoints;
      Features[feat].bounds = ezgl::rectangle(min_point, max_point);
      
      // Precompute the color style for the feature based on its type.
      ezgl::color featureColor;
      switch (Features[feat].type) {
            case UNKNOWN:
               featureColor = ezgl::color(220, 150, 150, 255);
               break;
            case PARK:
               featureColor = ezgl::color(144, 238, 144, 255); // LightGreen
               break;
            case BEACH:
               featureColor = ezgl::color(255, 218, 185, 255); // Peach Puff
               break;
            case LAKE:
               featureColor = ezgl::color(176, 224, 230, 255); // PowderBlue
               break;
            case RIVER:
               featureColor = ezgl::color(175, 238, 238, 255); // Pale Turquoise
               break;
            case ISLAND:
               featureColor = ezgl::color(238, 232, 170, 255); // Pale Goldenrod
               break;
            case BUILDING:
               featureColor = ezgl::color(241, 220, 167, 255); // Light Brown
               break;
            case GREENSPACE:
               featureColor = ezgl::color(152, 251, 152, 255); // PaleGreen
               break;
            case GOLFCOURSE:
               featureColor = ezgl::color(143, 188, 143, 255); // DarkSeaGreen
               break;
            case STREAM:
               featureColor = ezgl::color(176, 196, 222, 255); // LightSteelBlue
               break;
            case GLACIER:
               featureColor = ezgl::color(245, 245, 255, 255); // Almost white
               break;
            default:
               featureColor = ezgl::color(241, 220, 167, 255);
               break;
      }
      Features[feat].style = featureColor;
   }
   std::sort(Features.begin(), Features.end(), compareFeatures);
}

void loadDrawMap(){
   // Load city regions and category icons.
   populateCityRegionsFromDir("/cad2/ece297s/public/maps");
   loadCategoryIcons();

   // Compute intersection bounds and average latitude.
   LatLon min_lat, max_lat;
   computeIntersectionBoundsAndAvgLat(min_lat, max_lat);
   Initial_world = ezgl::rectangle(xyFromLatLon(min_lat), xyFromLatLon(max_lat));

   // For drawing distance scale
   double delta_lon = (max_lat.longitude() - min_lat.longitude()) * kDegreeToRadian;
   Cur_map_width_km = delta_lon * cos(Avg_lat * kDegreeToRadian) * kEarthRadiusInMeters * 0.001;
   
   findStations();
   
   assignIntersectionsXY();   // Set intersection screen coordinates.

   initializePOIDrawData();   // Initialize and load POIs.
   
   // Load street segments and features.
   loadStreetSegments();
   loadFeatures();
}

void loadCss() {

   const char* file_path = Dark_mode? "libstreetmap/src/dark.css" : "libstreetmap/src/light.css";
   std::string iconPath = file_path;
   // Add images if filepath exists
   if (std::filesystem::exists(iconPath)) {
      GtkCssProvider *css = gtk_css_provider_new();
      gtk_css_provider_load_from_path(css, file_path, NULL);

      GdkDisplay *display = gdk_display_get_default();
      GdkScreen *screen = gdk_display_get_default_screen(display);
      gtk_style_context_add_provider_for_screen(screen, GTK_STYLE_PROVIDER(css), GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);

      g_object_unref(css);
   }
}


// Helper: Attach a required row to the grid.
// field: the label text (e.g., "Name:")
// value: the value text (if NULL, "N/A" is used)
// row: pointer to the current row index, which is incremented.
static void attachRequiredRow(GtkGrid *grid, int *row, const char* field, const char* value) {
   GtkWidget *label_field = gtk_label_new(field);
   gtk_widget_set_halign(label_field, GTK_ALIGN_START);
   gtk_grid_attach(GTK_GRID(grid), label_field, 1, *row, 1, 1);

   GtkWidget *label_value = gtk_label_new(value ? value : "N/A");
   gtk_widget_set_halign(label_value, GTK_ALIGN_START);
   gtk_grid_attach(GTK_GRID(grid), label_value, 2, *row, 1, 1);

   (*row)++;
}

// Helper: Attach an optional row only if the value is nonempty.
static void attachOptionalRow(GtkGrid *grid, int *row, const char* field, const char* value) {
   if (value && strlen(value) > 0) {
      GtkWidget *label_field = gtk_label_new(field);
      gtk_widget_set_halign(label_field, GTK_ALIGN_START);
      gtk_grid_attach(GTK_GRID(grid), label_field, 1, *row, 1, 1);

      GtkWidget *label_value = gtk_label_new(value);
      gtk_widget_set_halign(label_value, GTK_ALIGN_START);
      gtk_grid_attach(GTK_GRID(grid), label_value, 2, *row, 1, 1);

      (*row)++;
   }
}

void showCustomPoiDialog(GtkWindow *parent,
                              const gchar *icon_path,
                              const gchar *icon_name,
                              const gchar *intersection_info,
                              const gchar *category,
                              const gchar *type,
                              const gchar *phone,
                              const gchar *email,
                              const gchar *opening_hours,
                              const gchar *cuisine,
                              const gchar *wheelchair) {
   // Create a new dialog with an OK button.
   GtkWidget *dialog = gtk_dialog_new_with_buttons("POI Details",
                                                   parent,
                                                   static_cast<GtkDialogFlags>(GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT),
                                                   "_OK",
                                                   GTK_RESPONSE_OK,
                                                   NULL);

   // Create a grid to hold the widgets.
   GtkWidget *grid = gtk_grid_new();
   gtk_widget_set_name(dialog, "poi-dialog");
   GtkWidget *content_area = gtk_dialog_get_content_area(GTK_DIALOG(dialog));
   gtk_widget_set_name(content_area, "poi-dialog-content-area");

   gtk_container_add(GTK_CONTAINER(content_area), grid);
   gtk_grid_set_row_spacing(GTK_GRID(grid), 4);
   gtk_grid_set_column_spacing(GTK_GRID(grid), 10);
   gtk_container_set_border_width(GTK_CONTAINER(grid), 10);

   // Create an image widget from the icon file path.
   GtkWidget *image = gtk_image_new_from_file(icon_path);
   // Attach the icon in the top left cell, spanning multiple rows.
   gtk_grid_attach(GTK_GRID(grid), image, 0, 0, 1, 9);

   int row = 0;
   // Always attach the required rows.
   attachRequiredRow(GTK_GRID(grid), &row, "Name:", icon_name);
   attachRequiredRow(GTK_GRID(grid), &row, "Intersection:", intersection_info);
   attachRequiredRow(GTK_GRID(grid), &row, "Category:", category);
   attachRequiredRow(GTK_GRID(grid), &row, "Type:", type);

   // Attach optional rows only if values are provided.
   attachOptionalRow(GTK_GRID(grid), &row, "Phone:", phone);
   attachOptionalRow(GTK_GRID(grid), &row, "Email:", email);
   attachOptionalRow(GTK_GRID(grid), &row, "Opening Hours:", opening_hours);
   attachOptionalRow(GTK_GRID(grid), &row, "Cuisine:", cuisine);
   attachOptionalRow(GTK_GRID(grid), &row, "Wheelchair:", wheelchair);

   // Process pending events to update the UI.
   while (gtk_events_pending())  gtk_main_iteration();

   // Connect the "response" signal to destroy the dialog when the user clicks OK.
   g_signal_connect(dialog, "response", G_CALLBACK(gtk_widget_destroy), NULL);

   // Show all widgets in the dialog.
   gtk_widget_show_all(dialog);
}





// Helper: Find the closest POI to the given position (regardless of type)
// Returns the POI index and sets closestDist to the distance.
POIIdx findClosestPOI(const LatLon &pos, double &closestDist) {
   POIIdx closest = -1;
   closestDist = MAXFLOAT;
   for (POIIdx poi_idx = 0; poi_idx < getNumPointsOfInterest(); poi_idx++) {
      double cur_dist = findDistanceBetweenTwoPoints(pos, getPOIPosition(poi_idx));
      if (cur_dist < closestDist) {
         closestDist = cur_dist;
         closest = poi_idx;
      }
   }
   return closest;
}

void act_on_key_press(ezgl::application *application, GdkEventKey */*event*/, char *key_name)
{
  application->update_message("Key Pressed");

  std::cout << key_name <<" key is pressed" << std::endl;
}

void actOnMouseClick(ezgl::application *app, GdkEventButton * /*event*/, double x, double y) {
   static const int Number_of_search_entries = 2;
   const gchar* entries[Number_of_search_entries] = {
      "StreetNameSearchEntry1",
      "StreetNameSearchEntry2",
   };
   if(app->get_renderer()->get_visible_world().width() < 6000){
   for (int i = 0; i < Number_of_search_entries; i++) {
      GObject *obj = app->get_object(entries[i]);
      if (obj) {
         GtkEntry *entry = GTK_ENTRY(obj); // cast using GTK_ENTRY macro
         gtk_entry_set_text(entry, "");    // clear the entry
      }
   }
   }

   std::cout << "x is : "<< x<< " y is : "<< y;
   clicked = true;
   // Convert click to map coordinates.
   LatLon pos = LatLonFromXY(ezgl::point2d(x, y));
   
   // Highlight the closest intersection.
   int inter_id = findClosestIntersection(pos);
   std::cout << "Closest Intersection: " << Intersections[inter_id].name << "\n";
   Intersections[inter_id].highlight = true;

   //global variable stores last intersection
   Clicked_intersections_ids.clear();

   Clicked_intersections_ids.push_back(inter_id);


   // Find the closest POI.
   double closest_dist;
   POIIdx closest_poi_idx = findClosestPOI(pos, closest_dist);
   
   // If a POI is found and the click is within the icon's area.
   if (closest_poi_idx != -1 && closest_dist < rough_icon_size) {
      // Retrieve POI data.
      std::string icon_path = Poi_icon_paths[static_cast<int>(g_poiDrawData[closest_poi_idx].cat)];
      std::string icon_name = getPOIName(closest_poi_idx);
      std::string intersection_info = Intersections[inter_id].name;
      std::string category_str = getPOICategoryName(g_poiDrawData[closest_poi_idx].cat);
      std::string type_str = getPOIType(closest_poi_idx);
      std::string phone = g_poiDrawData[closest_poi_idx].phone;
      std::string email = g_poiDrawData[closest_poi_idx].email;
      std::string opening_hours = g_poiDrawData[closest_poi_idx].opening_hours;
      std::string cuisine = g_poiDrawData[closest_poi_idx].cuisine;
      std::string wheelchair = g_poiDrawData[closest_poi_idx].wheelchair;
      
      // Get the main window as a GtkWindow.
      GtkWindow *parent_window = GTK_WINDOW(app->get_object("MainWindow"));
      
      // Show the POI dialog with all the data.
      showCustomPoiDialog(parent_window,
                              icon_path.c_str(),
                              icon_name.c_str(),
                              intersection_info.c_str(),
                              category_str.c_str(),
                              type_str.c_str(),
                              phone.c_str(),
                              email.c_str(),
                              opening_hours.c_str(),
                              cuisine.c_str(),
                              wheelchair.c_str());
                              app->refresh_drawing();
                              return;
   }

   if(app->get_renderer()->get_visible_world().width() < 6000){zoomToPoints(app,std::vector<ezgl::point2d> {Intersections[inter_id].xy_loc});}

}

// Callback function when the search bar text changes
void searchCbk1(GtkEntry *entry, ezgl::application* app) {
   const char *text = gtk_entry_get_text(entry);
   Search_bar_text1 = text;

   app->update_message(text);
}
void searchCbk2(GtkEntry *entry, ezgl::application* app) {
   const char *text = gtk_entry_get_text(entry);
   Search_bar_text2 = text;

   app->update_message(text);
}

gboolean darkModeSwitchCbk(GtkSwitch* /*self*/, gboolean state, ezgl::application* app){

   Dark_mode = state;
   // for(StreetSegmentIdx seg_idx = 0; seg_idx < getNumStreetSegments(); seg_idx++){
   // }
   setColours();  // Pre-compute and store colour scheme
   app->update_message(std::string("Switch: ") + std::string(state ? "On" : "Off"));

   loadCss(); // Change style depending on dark/light mode

   app->refresh_drawing();
   return false;   // To stop repeated signal emission
}

gboolean subwaySwitchCbk(GtkSwitch* /*self*/, gboolean state, ezgl::application* app){

   Subway_btn = state;

   app->update_message(std::string("Switch: ") + std::string(state ? "On" : "Off"));

   loadCss(); // Change style depending on dark/light mode

   app->refresh_drawing();
      //testing
   return false;   // To stop repeated signal emission
}


void searchMapCbk(GtkEntry *entry, ezgl::application* app){
   const char *typed_map = gtk_entry_get_text(entry);
   std::string map_name(typed_map);

   if(City_regions.find(map_name) == City_regions.end() || map_name.empty()){
      app->update_message("Failed to load map: " + map_name + " Please try again.");
      return;
   }

   Current_map_name = map_name;

   std::string base_path = "/cad2/ece297s/public/maps/";
   std::string full_map_path = base_path + map_name + ".streets.bin";
   app->update_message("Trying to load " + map_name + " please wait....");

   while (gtk_events_pending())  gtk_main_iteration();
   
   Path.clear();
   drawn = false;
   closeMap();
   // Now load the new map
   loadMap(full_map_path);
   // Redraw the map window
   loadDrawMap();
   repopulateStreetList(app);
   setColours();
   auto canvas = app->get_canvas(app->get_main_canvas_id());
   ezgl::zoom_fit(canvas, Initial_world);
   app->refresh_drawing();
   
   std::string msg = "Now displaying: " + map_name;
   app->update_message(msg);
   std::cout << "Switched to map: " << full_map_path << std::endl;

}


void mapSearchBtn(GtkSwitch* /*self*/, ezgl::application* app) { 
      GtkEntry *mapEntry = GTK_ENTRY(app->get_object("MapSearchEntry"));
   g_signal_emit_by_name(mapEntry, "activate");

}

void findIntersectionBtnCbk(GtkSwitch* /*self*/, ezgl::application* app) {

   std::vector<StreetIdx> streetIds1 = findStreetIdsFromPartialStreetName(Search_bar_text1);
   std::vector<StreetIdx> streetIds2 = findStreetIdsFromPartialStreetName(Search_bar_text2);

   if (streetIds1.empty() || streetIds2.empty()) {
      app->update_message("Invalid street name(s) entered.");
      return;
   }
   Highlighted_intersections_ids.clear();
   Highlighted_intersections_ids.reserve(2 * streetIds1.size() * streetIds2.size());
   for(StreetIdx s1 : streetIds1){
      for(StreetIdx s2 : streetIds2){
         std::vector<IntersectionIdx> intersection_ids = findIntersectionsOfTwoStreets({s1, s2});
         Highlighted_intersections_ids.insert(Highlighted_intersections_ids.end(), intersection_ids.begin(), intersection_ids.end());
      }
   }

   if (Highlighted_intersections_ids.empty()) {
      app->update_message("No intersections found.");
      return;
   }

   std::string main_canvas_id = app->get_main_canvas_id();


   std::vector<ezgl::point2d> points;
   for (auto& inter_id : Highlighted_intersections_ids) {
      points.push_back(Intersections[inter_id].xy_loc);
   }
   zoomToPoints(app, points);

}

// Helper: Zoom the canvas to fit the given points.
void zoomToPoints(ezgl::application *app, const std::vector<ezgl::point2d> &points) {
   if (points.empty()) return;

   ezgl::point2d min_point = points[0];
   ezgl::point2d max_point = points[0];
   for (const auto &pt : points) {
      min_point.x = std::min(min_point.x, pt.x);
      min_point.y = std::min(min_point.y, pt.y);
      max_point.x = std::max(max_point.x, pt.x);
      max_point.y = std::max(max_point.y, pt.y);
   }
   ezgl::point2d center = { (min_point.x + max_point.x) / 2.0, (min_point.y + max_point.y) / 2.0 };
   ezgl::point2d box_size = { max_point.x - min_point.x, max_point.y - min_point.y };

   // Define minimum box size.
   const double min_width = 200.0;
   const double min_height = min_width / Aspect_ratio;
   if (box_size.x < min_width || box_size.y < min_height)
      box_size = { min_width, min_height };
   else if (box_size.x > box_size.y)
      box_size = { box_size.x, box_size.x / Aspect_ratio };
   else
      box_size = { box_size.y * Aspect_ratio, box_size.y };

   const double scale_factor = 2.0; // Zoom out for better visibility.
   box_size.x *= scale_factor;
   box_size.y *= scale_factor;

   // Recalculate min and max points.
   min_point = { center.x - box_size.x / 2.0, center.y - box_size.y / 2.0 };
   max_point = { center.x + box_size.x / 2.0, center.y + box_size.y / 2.0 };

   // Perform zoom.
   auto canvas = app->get_canvas(app->get_main_canvas_id());
   ezgl::zoom_fit(canvas, { min_point, max_point });
   app->refresh_drawing();
}

void HelpBtnCbk(GtkSwitch* /*self*/, ezgl::application* /*app*/) { 
   GtkWidget *dialog = gtk_message_dialog_new(NULL,
                                             GTK_DIALOG_MODAL,
                                             GTK_MESSAGE_INFO,
                                             GTK_BUTTONS_OK,
                                             "|| 🗺️ Top Left: Route Navigation ||\n\n• Use the search bars to find streets.\n• Use \"Magnifying Glass Icon\" 🔍 to search for intersections.\n• Select \"Start Intersection\" 🚦 to make the current viewed intersection your starting point.\n• Select \"End Intersection\" 🏁 to make the current viewed intersection your ending point.\n• For manual intersection selection using mouse, clear search bar inputs and select intersection with mouse.\n• Selected intersection will be highlighted red. 🔴\n\n|| 🧭 Top Right: Utility Features ||\n\n• Use \"Map Search Bar\" 🗺️ to change current map locations.\n• Toggle \"Subway Stations\" 🚇 switch to display subway stations on the map.\n\n|| 🛣️ Bottom Left: Navigation Features ||\n\n• 4 arrow buttons 🡸 🡺 🡹 🡶 can be used to navigate around the map.\n• Use the \"+\" ➕ and \"-\" ➖ buttons to zoom into the map.\n• The \"Home\" 🏠 button can be used to reset the zoom scaling of the map.\n• Map navigation can also be done using your trackpad & mouse. 🖱️");
   gtk_widget_set_name(dialog, "HelpPopup");

   // Retrieve the OK button widget from the dialog
   GtkWidget *ok_button = gtk_dialog_get_widget_for_response(GTK_DIALOG(dialog), GTK_RESPONSE_OK);
   // Set the name of the OK button for styling purposes
   gtk_widget_set_name(ok_button, "MyOkButton");

   gtk_dialog_run(GTK_DIALOG(dialog));
   gtk_widget_destroy(dialog);
}

void TTSBtnCbk(GtkSwitch* /*self*/, ezgl::application* app) { 
   // Retrieve the OK button widget from the dialog
   // Set the name of the OK button for styling purpose
   if(Path.empty()) {
      TTS("No Path Selected");
      app->update_message("No Path Selected");
      return;
   }
   std::vector<std::string> instructions = generateRouteInstructions(Path);
   std::stringstream ss;
   for (size_t i = 0; i < instructions.size() -1; i++) {
      std::cout << "Step " << i+1 << ": " << instructions[i] << std::endl;

      ss << "Step " << i+1 << ": " << instructions[i] << std::endl;
      
   }
   ss  << instructions[instructions.size()-1] << std::endl;
   TTS(ss.str());
}


// Helper: Connect signals for search entry widgets.
void connectSearchEntries(ezgl::application *app) {
   // Connect the first street search entry.
   GObject *entry1 = app->get_object("StreetNameSearchEntry1");
   g_signal_connect(entry1, "search_changed", G_CALLBACK(searchCbk1), app);

   // Connect the second street search entry.
   GObject *entry2 = app->get_object("StreetNameSearchEntry2");
   g_signal_connect(entry2, "search_changed", G_CALLBACK(searchCbk2), app);

   // Connect the map search entry.
   GObject *mapEntry = app->get_object("MapSearchEntry");
   g_signal_connect(mapEntry, "activate", G_CALLBACK(searchMapCbk), app);
   
   GObject *subwaySwitch = app->get_object("subwayStation2");
   g_signal_connect(
      subwaySwitch, // pointer to the UI widget
      "state-set", // Signal state of switch being changed
      G_CALLBACK(subwaySwitchCbk), // name of callback function (you write this function:
      // make sure its declaration is visible)
      app // passing an application ptr.
   );	

}

// Helper: Populate the street name list in the list store.
void populateStreetList(ezgl::application *app) {
   GtkListStore* list_store = GTK_LIST_STORE(app->get_object("gtkListStore1"));
   GtkTreeIter iter;
   for (StreetIdx street_id = 0; street_id < getNumStreets(); street_id++) {
      gtk_list_store_append(list_store, &iter);
      gtk_list_store_set(list_store, &iter, 0, getStreetName(street_id).c_str(), -1);
   }
}

// Helper: Populate the map list store from the cityRegions set.
void populateMapList(ezgl::application *app) {
   GtkListStore* map_store = GTK_LIST_STORE(app->get_object("Gtkmapliststore"));
   GtkTreeIter iter;
   for (auto const &city_region : City_regions) {
      gtk_list_store_append(map_store, &iter);
      gtk_list_store_set(map_store, &iter, 0, city_region.c_str(), -1);
   }
}

// Helper: Connect remaining UI signals.
void connectUIButtons(ezgl::application *app) {
   // Connect find intersection button.
   GObject *findIntersectionBtn = app->get_object("findIntersectionBtn");
   g_signal_connect(findIntersectionBtn, "clicked", G_CALLBACK(findIntersectionBtnCbk), app);

      // Connect find intersection button.
   GObject *mapSearch = app->get_object("mapper");
   g_signal_connect(mapSearch, "clicked", G_CALLBACK(mapSearchBtn), app);

   // Connect Help button
   GObject *Helpbtn = app->get_object("Help_btn");
   g_signal_connect(Helpbtn, "clicked", G_CALLBACK(HelpBtnCbk), app);


   // Connect TTS button
   GObject *TTS_btn = app->get_object("TTS_btn");
   g_signal_connect(TTS_btn, "clicked", G_CALLBACK(TTSBtnCbk), app);
   
   // Connect start intersection button
   GObject *startIntersectionBtn = app->get_object("startIntersectionBtn");
   g_signal_connect(startIntersectionBtn, "clicked", G_CALLBACK(startIntersectionBtnCbk), app);

   // Connect end intersection button
   GObject *endIntersectionBtn = app->get_object("endIntersectionBtn");
   g_signal_connect(endIntersectionBtn, "clicked", G_CALLBACK(endIntersectionBtnCbk), app);

   // Connect dark mode switch.
   GObject *darkModeSwitch = app->get_object("darkModeSwitch2");
   g_signal_connect(darkModeSwitch, "state-set", G_CALLBACK(darkModeSwitchCbk), app);
}

void initialSetup(ezgl::application *app, bool /*new window*/) {
   // Setup CSS.
   loadCss();

   // Connect signals for search entries.
   connectSearchEntries(app);

   // Populate the list stores.
   populateStreetList(app);
   populateMapList(app);

   // Connect other UI button signals.
   connectUIButtons(app);
}


// Helper: Draw the background.
void drawBackground(ezgl::renderer *g, const ezgl::rectangle &visible) {
   if (Dark_mode) g->set_color(30, 30, 40); // A deep, dark blue-gray background
   else  g->set_color(250, 247, 220); // A soft, light background

   g->fill_rectangle({visible.left(), visible.bottom()}, visible.width(), visible.height());
}

// Helper: Draw intersections.
void drawIntersections(ezgl::renderer *g, const ezgl::rectangle &visible) {
   for (size_t i = 0; i < Intersections.size(); i++) {
      ezgl::point2d loc = Intersections[i].xy_loc;
      if (!visible.contains(loc))
         continue;
      g->set_color(Intersections[i].highlight ? ezgl::RED : ezgl::BLACK);
      g->fill_arc(loc, 2.0, 0, 360);
   }
}

// Helper: Draw features.
void drawFeatures(ezgl::renderer *g, const ezgl::rectangle &visible, double scale_x) {
   for (FeatureIdx feat = 0; feat < getNumFeatures(); feat++) {
      // Skip if feature is a building (and we're zoomed out) or if it's not visible.
      if (((Features[feat].type == BUILDING) && scale_x <= 0.3) ||
         !rectanglesOverlap(visible, Features[feat].bounds))
         continue;
      
      g->set_color(Features[feat].style);
      
      if (!Features[feat].closed) {
         g->set_line_width(0);
         for (size_t pt = 0; pt < Features[feat].points.size() - 1; pt++) {
            g->draw_line(Features[feat].points[pt], Features[feat].points[pt + 1]);
         }
      }
      else if (Features[feat].points.size() == 1) {
         double radius = 10;
         g->fill_arc(Features[feat].points[0], radius, 0, 360);
      }
      else  g->fill_poly(Features[feat].points);

      
      std::string fname = getFeatureName(feat);
      if (!fname.empty() && fname != "<noname>") {
         // Compute the centroid.
         double sumx = 0, sumy = 0;
         for (const auto &pt : Features[feat].points) {
            sumx += pt.x;
            sumy += pt.y;
         }
         ezgl::point2d center(sumx / Features[feat].points.size(), sumy / Features[feat].points.size());
         g->set_color(Dark_mode ? ezgl::LIGHT_PINK : ezgl::ORANGE);
         g->draw_text(center, fname, 20, 20);
      }
   }
}

// Helper: Draw street segments.
void drawStreetSegments(ezgl::renderer *g, double scale_x) {
   g->set_line_cap(ezgl::line_cap::round);
   for (StreetSegmentIdx seg = 0; seg < getNumStreetSegments(); seg++) {
      std::string tag = Segments[seg].highway_tag;
      
      // Draw minor roads only if zoom level is beyond a certain threshold
      if (minor_roads.find(tag) != minor_roads.end() && scale_x <= 0.3)
         continue;
      
      SegmentStyle style = Segments[seg].style;
      g->set_color(style.color);
      if (scale_x < 0.092) {
         style.line_width += (SLOPE * scale_x) + INTERCEPT;
         style.line_width = (style.line_width < 1) ? 1 : style.line_width;
      }
      g->set_line_width(style.line_width);
      g->set_line_dash(style.dash_style);
      for (size_t pt = 0; pt < Segments[seg].points.size() - 1; pt++) {
         g->draw_line(Segments[seg].points[pt], Segments[seg].points[pt + 1]);
      }

      double threshold = 1050;
      double mainroad_threshold = 3000;
      double frames = g->get_visible_world().width();
      StreetSegmentInfo seg_Info = getStreetSegmentInfo(seg);
      std::string street_Name = getStreetName(seg_Info.streetID);
      bool empty = street_Name.empty();

      if(empty || street_Name == "<unknown>") continue;
      bool minor_road = minor_roads.find(tag) != minor_roads.end();

      if ((!minor_road && frames <= mainroad_threshold) || (minor_road && frames <= threshold)){
            if(seg_Info.oneWay)
            drawArrow(g, Segments[seg].arrow,(Dark_mode? ezgl::THISTLE : ezgl::MEDIUM_PURPLE));
      }

   }
}

// Helper: Draw street names and one-way arrows (using streets rather than segments).
void drawStreetNamesAndArrows(ezgl::renderer *g) {
   for (StreetIdx street = 0; street < getNumStreets(); street++) {
      std::string street_name = getStreetName(street);
      if (street_name.empty() || street_name == "<unknown>")
         continue;
      double frames = g->get_visible_world().width();
      double mainroad_threshold = 3000;  // adjust as needed
      if (frames > mainroad_threshold)
         continue;
      if (Streetsections_in_street[street].empty())
         continue;
      
      // Use the first segment as representative.
      StreetSegmentIdx first_seg = *Streetsections_in_street[street].begin();
      ezgl::point2d center = Segments[first_seg].centre;
      
      g->set_font_size(7);
      g->set_color(Dark_mode ? ezgl::WHITE : ezgl::DARK_SLATE_BLUE);
      g->draw_text(center, street_name);
      
      // Draw one-way arrow if applicable.
      StreetSegmentInfo seg_info = getStreetSegmentInfo(first_seg);
      if(seg_info.oneWay) drawArrow(g, Segments[first_seg].arrow,(Dark_mode? ezgl::THISTLE : ezgl::MEDIUM_PURPLE));
   }
}

// Helper: Draw POIs.
void drawPOIs(ezgl::renderer *g, const ezgl::rectangle &visible, double scale_x) {
   g->set_color(Dark_mode ? ezgl::LIME_GREEN : ezgl::RED);
   double poi_scale = (Current_map_name.find("saint-helena") != std::string::npos) ? 1 : scale_x * 0.2;
   for (auto &poi : g_poiDrawData) {
      if (poi_scale == 1) {
         g->draw_surface(g_categorySurfaces[static_cast<int>(poi.cat)], poi.xy_loc, poi_scale);
         continue;
      }
      if (scale_x < 1.5 || !visible.contains(poi.xy_loc))
         continue;
      g->draw_surface(g_categorySurfaces[static_cast<int>(poi.cat)], poi.xy_loc, poi_scale);
   }
}

// Helper: Highlight selected intersections.
void highlightIntersections(ezgl::renderer *g, const ezgl::rectangle &visible) {
   g->set_color(ezgl::ORANGE);
   double radius = 3.0;
   for (size_t i = 0; i < Highlighted_intersections_ids.size(); i++) {
      ezgl::point2d loc = Intersections[Highlighted_intersections_ids[i]].xy_loc;
      if (visible.contains(loc))
         g->fill_arc(loc, radius, 0, 360);
   }
}

void drawMainCanvas(ezgl::renderer *g) {
   // Get the visible area of the world.
   ezgl::rectangle visible = g->get_visible_world();
   double scale_x = g->get_visible_screen().width() / visible.width();

   // Draw background.
   drawBackground(g, visible);
   
   // Draw intersections.
   drawIntersections(g, visible);
   
   // Draw features.
   drawFeatures(g, visible, scale_x);
   
   // Draw street segments.
   drawStreetSegments(g, scale_x);
   
   // Draw street names and one-way arrows.
   drawStreetNamesAndArrows(g);
   
   // Draw POIs.
   drawPOIs(g, visible, scale_x);
   
   // Draw intersections (again) for clarity.
   drawIntersections(g, visible);
   
   // Highlight selected intersections.
   highlightIntersections(g, visible);
         if(drawn){
      Highlight_path(g, Path);
   }



   double width = g->get_visible_world().width();
   double max = 5500;

   if(Subway_btn){
      for (const OSMNode *currentStation: Sub_stations) {
         std::string stationName;
         ezgl::point2d station = xyFromLatLon(getNodeCoords(currentStation));

         //Finding station name
         for (auto i = 0; i<getTagCount(currentStation);i++) {
            auto stationTag=getTagPair(currentStation, i);
            if (stationTag.first == "name") {
               stationName = stationTag.second;
               break;
            }
         }

         bool empty = stationName.empty();

         if(width <= max){
            g->draw_surface(train,station,scale_x*0.2);

            g->set_color(Dark_mode ? ezgl::LIGHT_SKY_BLUE : ezgl::RED);
            g->set_font_size(10);

            if (!empty) g->draw_text(station, stationName);
         }
      } 
   } 
   drawDistanceScale(g);
}

double computePathTravelTime(const double turn_penalty,const std::vector<StreetSegmentIdx>& path){
   if(path.empty()) return -1;
      double time = 0 ;
      double turns = 0;
      for(int segment = 0 ; segment<path.size(); segment++ ){
   double length = findStreetSegmentLength(path[segment]);  
   StreetSegmentInfo seg_cur = getStreetSegmentInfo(path[segment]);
   StreetSegmentInfo seg_next = (segment + 1 < path.size()) ? getStreetSegmentInfo(path[segment + 1]) : seg_cur;
   time += (length/seg_cur.speedLimit);

   if (segment < path.size() - 1 && seg_cur.streetID != seg_next.streetID) {
            turns += 1;
      }
   }
   time += turns * turn_penalty;
   return time;
}

// Set up the ezgl graphics window and hand control to it, as shown in the
// ezgl example program.
// This function will be called by both the unit tests (ece297exercise)
// and your main() function in main/src/main.cpp.
// The unit tests always call loadMap() before calling this function
// and call closeMap() after this function returns.

void drawMap() {
   loadDrawMap();

   ezgl::application::settings settings;
   settings.main_ui_resource = "libstreetmap/resources/main.ui";
   settings.window_identifier = "MainWindow";
   settings.canvas_identifier = "MainCanvas";
   ezgl::application application(settings);
   global_app = &application;
   ezgl::point2d world_size = {Initial_world.right() - Initial_world.left(), Initial_world.top() - Initial_world.bottom()};

   Aspect_ratio = world_size.x/world_size.y;
   
   application.add_canvas("MainCanvas", drawMainCanvas, Initial_world);

   application.run(initialSetup, actOnMouseClick, nullptr, act_on_key_press);
}


