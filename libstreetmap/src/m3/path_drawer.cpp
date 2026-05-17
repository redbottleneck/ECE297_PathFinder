#include <chrono>
#include <thread>
#include "ezgl/color.hpp"
#include "ezgl/graphics.hpp"
#include "path_drawer.h"
#include "m2_helpers.h"
#include <vector>
#include <string>
#include <sstream>
#include <cmath>
#include "m1.h"
#include <iomanip>
#include "shortestPath.h"

ezgl::surface *Start_surface = ezgl::renderer::load_png("libstreetmap/src/icon_images/start.png");
ezgl::surface *End_surface = ezgl::renderer::load_png("libstreetmap/src/icon_images/end.png");
std::vector<SegmentData> Highlight;
bool drawn = false;

// Example implementation of the drawPath function:
void drawPath(ezgl::renderer *g, ezgl::application *app, const std::vector<StreetSegmentIdx> &path)
{  drawn = true;
  double threshold = 6000;
  int count = 0;
  StreetSegmentInfo start_pos = getStreetSegmentInfo(path.front());
  StreetSegmentInfo end_pos = getStreetSegmentInfo(path.back());
  g->draw_surface(Start_surface, Intersections[start_pos.from].xy_loc);
  
    Highlight.resize(path.size());
    std::vector<ezgl::point2d> points;
    points.push_back(Intersections[start_pos.from].xy_loc);
    for (auto segment : path) {
        points.push_back(Segments[segment].centre);
    }

    double ratio;
    IntersectionIdx currentIntersection = Start_intersections_ids[0];
            StreetIdx prev = getStreetSegmentInfo(path[0]).streetID;
  for (auto segment : path)
  {
    StreetSegmentInfo segInfo = getStreetSegmentInfo(segment);

    // Determine if we're going forward or backwards along the segment.
    bool forward = (segInfo.from == currentIntersection);
    double effectiveAngle = Segments[segment].angle;
    if (!forward) {
        // Flip the angle by adding π (and normalize if needed)
        effectiveAngle += M_PI;
        if (effectiveAngle >= 2 * M_PI) {
            effectiveAngle -= 2 * M_PI;
        }
    }

    // Update the current intersection for the next iteration.
    currentIntersection = forward ? segInfo.to : segInfo.from;
    ratio = (count)/std::max(1.0, path.size() - 1.0); 
    g->set_line_width(8);
    g->set_line_cap(ezgl::line_cap::round);
    ezgl::color start_color = (Dark_mode) ?  ezgl::color(120, 60, 220):ezgl::color(10, 30, 80);   
    ezgl::color end_color =(Dark_mode) ?  ezgl::color(0, 220, 180):ezgl::color(80, 180, 255);     

    g->set_color(interpolateColor(start_color, end_color, ratio));
    for (size_t pt = 0; pt < Segments[segment].points.size() - 1; pt++)
    {
      g->draw_line(Segments[segment].points[pt], Segments[segment].points[pt + 1]);
    }

    double frames = g->get_visible_world().width();
    Arrow arr = precomputeArrow(Segments[segment].centre, effectiveAngle, 0, 60);
    
    Arrow arr2 = precomputeArrow(Segments[segment].centre, effectiveAngle, 0, 250);

    Highlight[count].angle = effectiveAngle;
    Highlight[count].arrow_loc = Segments[path[count]].arrow_loc;
    Highlight[count].centre = Segments[path[count]].centre;
    Highlight[count].highway_tag = Segments[path[count]].highway_tag;
    Highlight[count].points = Segments[path[count]].points;
    Highlight[count].arrow = (getStreetSegmentInfo(path[count]).streetID == prev) ? arr:arr2;
    prev = getStreetSegmentInfo(path[count]).streetID;
    Highlight[count].style.line_width = 8;
    if (frames <= threshold && count % 3 == 0)
    {
      drawArrow(g, arr,(Dark_mode? ezgl::THISTLE : ezgl::MEDIUM_PURPLE));
    }
    count++;
  }
  g->draw_surface(End_surface, Intersections[end_pos.from].xy_loc);
    zoomToPoints(app, points);
}

void delay(int milliseconds)
{ // Pause for milliseconds
  std::chrono::milliseconds duration(milliseconds);
  std::this_thread::sleep_for(duration);
}



   //Helper : Highlight path
void Highlight_path(ezgl::renderer *g, const std::vector<StreetSegmentIdx> &path){
    int count = 0;
    g->set_line_cap(ezgl::line_cap::round);
    double frames = g->get_visible_world().width();
    double threshold = 6000;
    ezgl::color start_color = (Dark_mode) ?  ezgl::color(120, 60, 220):ezgl::color(10, 30, 80);   
    ezgl::color end_color =(Dark_mode) ?  ezgl::color(0, 220, 180):ezgl::color(80, 180, 255);     

    int total_segments = Highlight.size();
    double ratio;
       for (StreetSegmentIdx seg = 0; seg <total_segments; seg++) {            
        g->set_color((Dark_mode) ? ezgl::WHITE:ezgl::BLACK);
        g->set_line_width(16);
        for (size_t pt = 0; pt < Highlight[seg].points.size() - 1; pt++) {
            g->draw_line(Highlight[seg].points[pt], Highlight[seg].points[pt + 1]);
         }
        }     
        StreetIdx prev = getStreetSegmentInfo(path[0]).streetID;
      for (StreetSegmentIdx seg = 0; seg <total_segments; seg++) {
         ratio = (seg)/std::max(1.0, total_segments - 1.0); 
         SegmentStyle style =Highlight[seg].style;
         g->set_color(interpolateColor(start_color, end_color, ratio));
         g->set_line_width(style.line_width);
         g->set_line_dash(style.dash_style);
         for (size_t pt = 0; pt < Highlight[seg].points.size() - 1; pt++) {
            g->draw_line(Highlight[seg].points[pt], Highlight[seg].points[pt + 1]);
         }
          //frames <= threshold && count % 3 == 0
          if (frames <= threshold && count % 3 == 0 && getStreetSegmentInfo(path[seg]).streetID == prev)
           {
                drawArrow(g, Highlight[count].arrow,interpolateColor(start_color, end_color, ratio));
            }
            else if(getStreetSegmentInfo(path[seg]).streetID != prev && frames > threshold){
                drawArrow(g, Highlight[count].arrow,interpolateColor(end_color, start_color, ratio));                
                        }
            prev = getStreetSegmentInfo(path[seg]).streetID;
          count++;
      }
         if(!Highlight.empty()){
          g->draw_surface(Start_surface, Intersections[Start_intersections_ids[0]].xy_loc);
          g->draw_surface(End_surface, Intersections[End_intersections_ids[0]].xy_loc);
        }
}

ezgl::color interpolateColor(const ezgl::color& start, const ezgl::color& end, double ratio) {
    ratio = std::clamp(ratio, 0.0, 1.0);
    int r = (start.red + (end.red - start.red) * ratio);
    int g = (start.green + (end.green - start.green) * ratio);
    int b = (start.blue + (end.blue - start.blue) * ratio);
    return ezgl::color(r, g, b);
}


// Helper: Convert an absolute angle (radians) to a cardinal direction string.
// Assumes 0 radians is east, π/2 is north, π is west, and -π/2 is south.
std::string cardinalDirection(double angle) {
    double deg = angle * 180.0 / M_PI;
    // Normalize to [0, 360)
    deg = fmod(deg, 360.0);
    if (deg < 0)
        deg += 360.0;
    // Each of the 8 sectors is 45 degrees wide.
    if(deg >= 337.5 || deg < 22.5)
        return "east ➡️";
    else if(deg < 67.5)
        return "north east ↗️";
    else if(deg < 112.5)
        return "north ⬆️";
    else if(deg < 157.5)
        return "north west ↖️";
    else if(deg < 202.5)
        return "west ⬅️";
    else if(deg < 247.5)
        return "south west ↙️";
    else if(deg < 292.5)
        return "south ⬇️";
    else
        return "south east ↘️";
}

// Function: generateRouteInstructions
// This function returns a vector of instruction strings for the given path.
// It uses the global Segments array and helper functions like getStreetSegmentInfo() and getStreetName().
// It assumes each segment in path has a valid angle stored in Segments[segment].angle.
std::vector<std::string> generateRouteInstructions(const std::vector<StreetSegmentIdx>& path) {
    std::vector<std::string> instructions;
    if (path.empty()) {
        return instructions;
    }
    
    
    // Get info for the first segment
     // First, group consecutive segments that are on the same street.
    std::vector<RouteGroup> groups;
    
    // Initialize the first group.
    StreetSegmentInfo firstInfo = getStreetSegmentInfo(path[0]);
     IntersectionIdx currentIntersection = Start_intersections_ids[0];
    RouteGroup currentGroup;
    currentGroup.streetID = firstInfo.streetID;
    currentGroup.distance = findStreetSegmentLength(path[0]);
      double currentAngle = Segments[path[0]].angle;
      bool forward = (firstInfo.from == currentIntersection);
    // If the first segment is not in the forward direction, flip its angle.
      if (!forward) {
            currentAngle += M_PI;
            if (currentAngle >= 2*M_PI) currentAngle -= 2*M_PI;
        }
    currentGroup.angle = currentAngle;  // assume this angle is already adjusted for forward travel
    currentIntersection = forward ? firstInfo.to:firstInfo.from;
    groups.push_back(currentGroup);
    
    // Process the remaining segments.
    for (size_t i = 1; i < path.size(); i++) {
        StreetSegmentInfo info = getStreetSegmentInfo(path[i]);
        forward = (info.from == currentIntersection);
        int segStreet = info.streetID;
        if (segStreet == groups.back().streetID) {
            // Still on the same street – add the distance.
            groups.back().distance += findStreetSegmentLength(path[i]);
        } else {
            // Street has changed; start a new group.
            RouteGroup newGroup;
            newGroup.streetID = segStreet;
            newGroup.distance = findStreetSegmentLength(path[i]);
            currentAngle= Segments[path[i]].angle; // again, assume proper adjustment if needed
            if (!forward) {
            currentAngle += M_PI;
            if (currentAngle >= 2*M_PI) currentAngle -= 2*M_PI;
        }
            newGroup.angle = currentAngle;
            groups.push_back(newGroup);
        }
        currentIntersection = forward ? info.to:info.from;
    }
    // Now generate instructions from the groups.
    if (!groups.empty()) {
        // The first instruction tells the user how to start.
        std::stringstream ss;
        std::string formattedDistance = formatDistance(groups[0].distance);   
        ss << "Head " << cardinalDirection(groups[0].angle) 
           << " on " << getStreetName(groups[0].streetID)
           << " for " << formattedDistance << ".";
        instructions.push_back(ss.str());
        
        // For each subsequent group, compute the turn direction and the travel details.
        for (size_t i = 1; i < groups.size(); i++) {
            double delta = groups[i].angle - groups[i - 1].angle;
            // Normalize delta to be within -π to π.
            while (delta > M_PI)
                delta -= 2 * M_PI;
            while (delta < -M_PI)
                delta += 2 * M_PI;
            
            std::string turnDir = (delta > 0) ? "left ⤴️" : "right ⤵️";
            std::stringstream ssTurn;
            formattedDistance = formatDistance(groups[i].distance);     
            ssTurn << "Turn " << turnDir << " onto " << getStreetName(groups[i].streetID)
                   << ", then head " << cardinalDirection(groups[i].angle)
                   << " for " << formattedDistance << ".";
            instructions.push_back(ssTurn.str());
        }
         std::stringstream path_time;
            std::string time = formattime(Time_in_sec);
            path_time << "Estimated Duration " << time << ".";
            instructions.push_back(path_time.str());
    }
    
    return instructions;
}

std::string formattime(double time_in_sec){
 std::ostringstream oss;
    // Round the time to the nearest whole second.
    int secs = static_cast<int>(std::round(time_in_sec));

    if (secs < 60) {
        // If less than 60 seconds, display only seconds.
        oss << secs << " second" << (secs == 1 ? "" : "s");
    }
    else if (secs < 3600) {
        // Between 60 seconds and one hour: display minutes and seconds.
        int minutes = secs / 60;
        int seconds = secs % 60;
        oss << minutes << " minute" << (minutes == 1 ? "" : "s");
        if (seconds > 0)
            oss << " and " << seconds << " second" << (seconds == 1 ? "" : "s");
    }
    else {
        // One hour or more: display hours, minutes and seconds.
        int hours = secs / 3600;
        int minutes = (secs % 3600) / 60;
        oss << hours << " hour" << (hours == 1 ? "" : "s");
        if (minutes > 0)
            oss << ", " << minutes << " minute" << (minutes == 1 ? "" : "s");
    }
    
    return oss.str();
}

std::string formatDistance(double distance) {
    std::ostringstream oss;
    if (distance >= 950) {
        double km = distance / 1000.0;
        km = (km < 1) ? 1:km;
        // Display kilometers with one decimal place.
        oss << std::fixed << std::setprecision(1) << km << " kilometers";
    } else if (distance > 100) {
        // Round to the nearest 50 meters.
        int rounded = static_cast<int>(std::round(distance / 50.0) * 50.0);
        oss << rounded << " meters";
    } else {
        // Round to the nearest 10 meters.
        int rounded = static_cast<int>(std::round(distance / 10.0) * 10.0);
        oss << rounded << " meters";
    }
    return oss.str();
}