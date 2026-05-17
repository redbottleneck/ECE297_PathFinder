#pragma once

// STL includes

// Local includes
#include "m2.h"
#include <unordered_set>
#include "StreetsDatabaseAPI.h"
#include "OSMDatabaseAPI.h"

struct Intersection_data {
    ezgl::point2d xy_loc;
    std::string name;
    bool highlight = false;
};

struct feature_data {
    std::vector<ezgl::point2d> points;
    FeatureType type;
    std::string name;
    bool closed = false;
    ezgl::color style;
    ezgl::rectangle bounds;
    int draw_priority;
};

struct SegmentStyle {
    ezgl::color color;
    int line_width;
    ezgl::line_dash dash_style;
};

struct Arrow {
    ezgl::point2d shaft_start;
    ezgl::point2d shaft_end;
    ezgl::point2d arrowhead_1;
    ezgl::point2d arrowhead_2;
};

struct SegmentData {
    std::vector<ezgl::point2d> points;
    std::string highway_tag;
    SegmentStyle style;
    ezgl::point2d centre;
    double angle;
    ezgl::point2d arrow_loc;
    Arrow arrow;
};

enum class POICategory : int {
    HEALTHCARE = 0,
    FOOD_BEVERAGE,
    ENTERTAINMENT,
    EDUCATION,
    RETAIL_SERVICES,
    TRANSPORTATION,
    GOVERNMENT,
    RELIGIOUS,
    AMENITIES,
    REAL_ESTATE,
    SPORTS,
    PET_SERVICES,
    UNKNOWN
};

struct POIDrawData {
    ezgl::point2d xy_loc;
    POICategory cat;
    std::string phone;
    std::string email;
    std::string opening_hours;
    std::string cuisine;
    std::string wheelchair;
};

extern ezgl::surface* g_categorySurfaces[static_cast<int>(POICategory::UNKNOWN) + 1];
extern std::vector<POIDrawData> g_poiDrawData;
extern std::unordered_set<std::string> minor_roads;
extern std::string Search_bar_text1, Search_bar_text2;
extern std::string Current_map_name;
extern std::vector<Intersection_data> Intersections;
extern std::vector<IntersectionIdx> Highlighted_intersections_ids;
extern std::vector<IntersectionIdx> Start_intersections_ids;
extern std::vector<IntersectionIdx> End_intersections_ids;
extern std::vector<IntersectionIdx> Clicked_intersections_ids;
extern std::vector<SegmentData> Segments;
extern std::vector<feature_data> Features;
extern std::vector<const OSMNode*> Stations;
extern std::vector<const OSMNode*> Sub_stations;
extern std::unordered_map<OSMID, const OSMWay *> Osmid_to_way;
extern float Avg_lat;
extern double Aspect_ratio;
extern bool Dark_mode;
extern bool Subway_btn;
extern std::unordered_set<std::string> City_regions;
extern ezgl::rectangle Initial_world;
extern const double SLOPE;
extern const double INTERCEPT;
extern double Cur_map_width_km;
extern const char* Poi_icon_paths[static_cast<int>(POICategory::UNKNOWN) + 1];
extern bool pathZoomPerformed;





// Function declarations

std::vector<const OSMNode*> findStations(); // Finds all subway stations in the map data

// extern const std::unordered_map<std::string, SegmentStyle> lightModeStyles; // Populates the light mode segment styles

// extern const std::unordered_map<std::string, SegmentStyle> darkModeStyles; // Populates the dark mode segment styles

// extern const std::unordered_map<FeatureType, ezgl::color> lightFeatureStyles; // Populates the light mode feature colors

// extern const std::unordered_map<FeatureType, ezgl::color> darkFeatureStyles; // Populates the dark mode feature colors

void populateCityRegionsFromDir(const std::string &dir_path); // Populates city regions from a specified directory

void loadCategoryIcons(); // Loads icons for each POI category

std::string getPOICategoryName(POICategory cat); // Gets the name of a POI category

int featureDrawPriority(FeatureType ft); // Gets the draw priority for a given feature type

ezgl::point2d xyFromLatLon(LatLon latlon); // Converts latitude/longitude to xy coordinates

LatLon LatLonFromXY(ezgl::point2d point); // Converts xy coordinates to latitude/longitude

POICategory getPOICategory(const std::string &poiType); // Gets the POI category from a given type string

// Initializes the POI draw data.
void initializePOIDrawData();

// Re-populates the street list in the UI.
void repopulateStreetList(ezgl::application *app);

// Returns true if the rectangles 'a' and 'b' overlap; false otherwise.
bool rectanglesOverlap(const ezgl::rectangle &a, const ezgl::rectangle &b);

// Compares two features based on their draw priority.
bool compareFeatures(const feature_data &a, const feature_data &b);

// Returns true if the given highway tag is allowed; false otherwise.
bool isAllowed(const std::string &tag);

void mapSearchBtn(GtkSwitch* /*self*/, ezgl::application* app);

// Maps a percentage to the X coordinate in the visible world.
double mapPctToX(ezgl::rectangle& vis_world, double pct);

// Maps a percentage to the Y coordinate in the visible world.
double mapPctToY(ezgl::rectangle& vis_world, double pct);

// Draws the distance scale on the renderer.
void drawDistanceScale(ezgl::renderer *r);

// Precomputes an arrow with a given angle and position.
Arrow precomputeArrow(ezgl::point2d center, double angle, double shaft_length = 4, double arrowhead_size = 1);

// Draws an arrow using precomputed points.
void drawArrow(ezgl::renderer* r, const Arrow& arrow,ezgl::color color);

void zoomToPoints(ezgl::application *app, const std::vector<ezgl::point2d> &points); 

// Precomputes the colours for segments and features.
void setColours();

// Computes the bounding latitudes/longitudes from intersections and sets the average latitude.
void computeIntersectionBoundsAndAvgLat(LatLon &min_lat, LatLon &max_lat);

// Assigns screen coordinates and names to each intersection.
void assignIntersectionsXY();

// Loads street segments and precomputes their properties.
void loadStreetSegments();

// Loads features and precomputes their properties.
void loadFeatures();

void loadDrawMap(); // Loads the necessary data for drawMap

void loadCss();

// Attaches a required row with name and value to the GtkTreeView.
void attachRequiredRow(GtkTreeView *view, const std::string &name, const std::string &value);  

// Attaches an optional row with name and value to the GtkTreeView.
void attachOptionalRow(GtkTreeView *view, const std::string &name, const std::string &value);  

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
                              const gchar *wheelchair);

// Shows the custom POI dialog for adding new Points of Interest.
void showCustomPoiDialog(GtkWindow *parent_window);  

// Helper: Find the closest POI to the given position (regardless of type)
// Returns the POI index and sets closestDist to the distance.
POIIdx findClosestPOI(const LatLon &pos, double &closestDist);

// Callback function for key press events
void act_on_key_press(ezgl::application *application, GdkEventKey */*event*/, char *key_name);

// Callback function for mouse click events, finds and highlights the closest intersection and POI.
void actOnMouseClick(ezgl::application *app, GdkEventButton *event, double x, double y);

// Callback function when the first search bar text changes.
void searchCbk1(GtkEntry *entry, ezgl::application* app);

// Callback function when the second search bar text changes.
void searchCbk2(GtkEntry *entry, ezgl::application* app);

// Callback function for the dark mode switch.
gboolean darkModeSwitchCbk(GtkSwitch* self, gboolean state, ezgl::application* app);

// Callback function for the subway switch.
gboolean subwaySwitchCbk(GtkSwitch* self, gboolean state, ezgl::application* app);

// Callback function for searching a map.
void searchMapCbk(GtkEntry *entry, ezgl::application* app);

// Callback function for TTS
void TTSBtnCbk(GtkSwitch* /*self*/, ezgl::application* app);

// Callback function for the "Find Intersection" button.
void findIntersectionBtnCbk(GtkSwitch* self, ezgl::application* app);

// Helper: Connect signals for search entry widgets.
void connectSearchEntries(ezgl::application *app);

// Helper: Populate the street name list in the list store.
void populateStreetList(ezgl::application *app);

// Helper: Populate the map list store from the cityRegions set.
void populateMapList(ezgl::application *app);

// Helper: Connect remaining UI signals.
void connectUIButtons(ezgl::application *app);

// Initial setup for the application, including signal connections and list population.
void initialSetup(ezgl::application *app, bool new_window);

// Helper: Draw the background based on dark mode or light mode.
void drawBackground(ezgl::renderer *g, const ezgl::rectangle &visible);

// Helper: Draw intersections on the map.
void drawIntersections(ezgl::renderer *g, const ezgl::rectangle &visible);

// Helper: Draw features (buildings, parks, etc.) on the map.
void drawFeatures(ezgl::renderer *g, const ezgl::rectangle &visible, double scale_x);

// Helper: Draw street segments on the map.
void drawStreetSegments(ezgl::renderer *g, double scale_x);

// Helper: Draw street names and one-way arrows on the map.
void drawStreetNamesAndArrows(ezgl::renderer *g);

// Helper: Draw POIs.
void drawPOIs(ezgl::renderer *g, const ezgl::rectangle &visible, double scale_x);

// Helper: Highlight selected intersections.
void highlightIntersections(ezgl::renderer *g, const ezgl::rectangle &visible);

// Draws the main canvas of the map with various elements.
void drawMainCanvas(ezgl::renderer *g);


void HelpBtnCbk(GtkSwitch* /*self*/, ezgl::application* app);
