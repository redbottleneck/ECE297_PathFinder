#pragma once
#include "m1.h"
#include "m3.h"
#include "ezgl/application.hpp"
#include "path_drawer.h"
#include <thread>
#include <future>


extern std::vector<StreetSegmentIdx> Path;

void startIntersectionBtnCbk(GtkSwitch* /*self*/, ezgl::application* app);

void endIntersectionBtnCbk(GtkSwitch* /*self*/, ezgl::application* app);

// Function to destroy the scrolled window.
void destroy_scrolled_window(GtkWidget* /*widget*/, gpointer data);

// Function to create and display a route instructions overlay.
void showRouteInstructions(ezgl::application *app, const std::vector<StreetSegmentIdx>& optimalPath);

void drawPathHelper (double turn_penalty,IntersectionIdx start,IntersectionIdx end,ezgl::application *app);

void TTS(const std::string& str);   // Speak a given string aloud