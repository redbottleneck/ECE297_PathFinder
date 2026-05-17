#pragma once


#include "ezgl/application.hpp"
#include "ezgl/color.hpp"
#include "ezgl/graphics.hpp"
#include <vector>
#include "StreetsDatabaseAPI.h"
#include "OSMDatabaseAPI.h"
#include "m2/m2_helpers.h"
#include "m3/m3_display.h"
#include <chrono>
#include <thread>
#include <vector>
#include <string>
#include <sstream>
#include <cmath>
#include <iomanip>


extern ezgl::surface* Start_surface;
extern ezgl::surface* End_surface;
extern std::vector<SegmentData> Highlight;
extern bool drawn;


struct RouteGroup {
    int streetID;
    double distance;   // accumulated distance in meters
    double angle;      // travel angle (radians) for this group
};

void drawPath(ezgl::renderer *g, ezgl::application *app, const std::vector<StreetSegmentIdx> &path);

void delay (int millisecond);

void Highlight_path(ezgl::renderer *g, const std::vector<StreetSegmentIdx> &path);

std::vector<std::string> generateRouteInstructions(const std::vector<StreetSegmentIdx>& path);

std::string cardinalDirection(double angle);

std::string formatDistance(double distance);

std::string formattime(double Time_in_sec);

ezgl::color interpolateColor(const ezgl::color& start, const ezgl::color& end, double ratio);