#include "m3_display.h"

std::vector<StreetSegmentIdx> Path;

void startIntersectionBtnCbk(GtkSwitch* /*self*/, ezgl::application* app) {
   Highlight.clear();
   app->refresh_drawing();
   drawn = false;
   std::vector<StreetIdx> streetIds1 = findStreetIdsFromPartialStreetName(Search_bar_text1);
   std::vector<StreetIdx> streetIds2 = findStreetIdsFromPartialStreetName(Search_bar_text2);

   Start_intersections_ids.clear();

   //start intersection stored as mouse click when search is empty
   if(streetIds1.empty() && streetIds2.empty()){
      if(Clicked_intersections_ids.empty()) return;
      Start_intersections_ids = Clicked_intersections_ids;
      app->update_message("Start intersection saved: " + Intersections[Start_intersections_ids[0]].name);
      return;
   }

   if (streetIds1.empty() || streetIds2.empty()) {
      app->update_message("Invalid street name(s) entered.");
      return;
   }

   Start_intersections_ids.reserve(2 * streetIds1.size() * streetIds2.size());
   for(StreetIdx s1 : streetIds1){
      for(StreetIdx s2 : streetIds2){
         std::vector<IntersectionIdx> intersection_ids = findIntersectionsOfTwoStreets({s1, s2});
         Start_intersections_ids.insert(Start_intersections_ids.end(), intersection_ids.begin(), intersection_ids.end());
      }
   }

   if (Start_intersections_ids.empty()) {
      app->update_message("No intersections found.");
      return;
   }else{
      app->update_message("Start intersection saved: " + Intersections[Start_intersections_ids[0]].name);
      return;
   }
}

void endIntersectionBtnCbk(GtkSwitch* /*self*/, ezgl::application* app) {

   std::vector<StreetIdx> streetIds1 = findStreetIdsFromPartialStreetName(Search_bar_text1);
   std::vector<StreetIdx> streetIds2 = findStreetIdsFromPartialStreetName(Search_bar_text2);

   End_intersections_ids.clear();

   //end intersection stored as mouse click when search is empty
   if(streetIds1.empty() && streetIds2.empty()){
      if(Clicked_intersections_ids.empty()) return;
      End_intersections_ids = Clicked_intersections_ids;
      app->update_message("End intersection saved: " + Intersections[End_intersections_ids[0]].name);
      drawPathHelper (15.0,Start_intersections_ids[0],End_intersections_ids[0],app);
      return;
   }

   if (streetIds1.empty() || streetIds2.empty()) {
      app->update_message("Invalid street name(s) entered.");
      return;
   }

   End_intersections_ids.reserve(2 * streetIds1.size() * streetIds2.size());
   for(StreetIdx s1 : streetIds1){
      for(StreetIdx s2 : streetIds2){
         std::vector<IntersectionIdx> intersection_ids = findIntersectionsOfTwoStreets({s1, s2});
         End_intersections_ids.insert(End_intersections_ids.end(), intersection_ids.begin(), intersection_ids.end());
      }
   }

   if (End_intersections_ids.empty()) {
      app->update_message("No intersections found.");
      return;
   }else{
           // Ensure that both start and end intersections are set.
    if (Start_intersections_ids.empty()) {
        app->update_message("Please enter start intersection before end intersection");
        return;
    }
      app->update_message("End intersection saved: " + Intersections[End_intersections_ids[0]].name);
      drawPathHelper (15.0,Start_intersections_ids[0],End_intersections_ids[0],app);
      
      return;
   }


}

 // Function to destroy the scrolled window.
void destroy_scrolled_window(GtkWidget* /*widget*/, gpointer data) {
   gtk_widget_destroy(GTK_WIDGET(data)); // Destroy the scrolled window.
}

// Function to create and display a route instructions overlay.
void showRouteInstructions(ezgl::application *app, const std::vector<StreetSegmentIdx>& optimalPath) {
   GtkWidget *overlay = GTK_WIDGET(app->get_object("MainCanvasOverlay"));
   GtkWidget *dialog_overlay = gtk_overlay_new();
   gtk_widget_set_name(dialog_overlay, "dialog_overlay");
   gtk_widget_set_size_request(dialog_overlay, 600, 300);
   gtk_widget_set_halign(dialog_overlay, GTK_ALIGN_START);
   gtk_widget_set_valign(dialog_overlay, GTK_ALIGN_START);
   GtkWidget *vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);   
   GtkListStore *store = gtk_list_store_new(1, G_TYPE_STRING);
   GtkWidget *scrolled_window = gtk_scrolled_window_new(NULL, NULL);
   gtk_widget_set_size_request(scrolled_window,600,300);
   GtkTreeIter iter;
   GtkWidget *tree_view = gtk_tree_view_new();
   std::vector<std::string> instructions = generateRouteInstructions(optimalPath);

   for (size_t i =0; i <instructions.size(); i++) {   
      if(i == instructions.size() -1){
         std::string numberedInstruction = instructions[i];
         gtk_list_store_append(store, &iter);
         gtk_list_store_set(store, &iter,0, numberedInstruction.c_str(),-1);
         continue;
      }
      std::string numberedInstruction = "Step "+ std::to_string(i + 1) +": "+ instructions[i];
      gtk_list_store_append(store, &iter);
      gtk_list_store_set(store,&iter, 0 ,numberedInstruction.c_str(), -1 );
   }

   gtk_tree_view_set_model(GTK_TREE_VIEW(tree_view), GTK_TREE_MODEL(store));
   g_object_unref(store);
   GtkCellRenderer *renderer = gtk_cell_renderer_text_new();
   GtkTreeViewColumn *column = gtk_tree_view_column_new_with_attributes("Instructions",renderer,"text", 0, NULL);
   gtk_tree_view_append_column(GTK_TREE_VIEW(tree_view), column);
   GtkWidget *header_button = gtk_tree_view_column_get_button(column);
if (header_button) {
    gtk_widget_set_name(header_button, "instructions_header_button");
}
   gtk_box_pack_start(GTK_BOX(vbox),tree_view,TRUE,TRUE,0);

   GtkWidget *ok_button = gtk_button_new_with_label("OK");
   g_signal_connect(ok_button,"clicked", G_CALLBACK(destroy_scrolled_window) ,dialog_overlay);
   gtk_box_pack_start(GTK_BOX(vbox), ok_button, FALSE, FALSE, 0);
   gtk_container_add(GTK_CONTAINER(scrolled_window), vbox);

   gtk_widget_set_name(scrolled_window, "scrolled_window");
   gtk_widget_set_name(vbox, "full_scrolled_window");
   gtk_widget_set_name(tree_view, "tree_view");
   gtk_widget_set_name(ok_button, "ok_button");

   GtkWidget *close_button = gtk_button_new_from_icon_name("window-close", GTK_ICON_SIZE_INVALID);
   gtk_widget_set_size_request(close_button, 20, 20);
   gtk_widget_set_name(close_button, "close_button");
   gtk_widget_set_halign(close_button, GTK_ALIGN_END);
   gtk_widget_set_valign(close_button, GTK_ALIGN_START);
   gtk_overlay_add_overlay(GTK_OVERLAY(dialog_overlay), close_button);
   g_signal_connect(close_button, "clicked", G_CALLBACK(destroy_scrolled_window), dialog_overlay);


   gtk_container_add(GTK_CONTAINER(dialog_overlay), scrolled_window);
   // Make sure all the widgets in the dialog overlay are visible.
   gtk_widget_show_all(dialog_overlay);
   gtk_overlay_add_overlay(GTK_OVERLAY(overlay), dialog_overlay);
   gtk_overlay_set_overlay_pass_through(GTK_OVERLAY(overlay), dialog_overlay, False);
}


void drawPathHelper (double turn_penalty,IntersectionIdx start,IntersectionIdx end,ezgl::application *app){
   // *** NEW: Compute the optimal path using A* algorithm ***
   std::vector<StreetSegmentIdx> optimalPath = findPathBetweenIntersections(turn_penalty, {start, end});

   if (!optimalPath.empty()) {
      // Update the global path and clear old highlights.
      // *** NEW: Update the global route and clear any old drawing ***
      
      Path = optimalPath;
      Highlight.clear();

      // Draw the found path on the map.
      drawPath(app->get_renderer(), app, optimalPath);
      app->update_message("Path found. Drawing route...");
      app->refresh_drawing();  // Redraw the UI immediately.

      // Show route instructions in an overlay.
      showRouteInstructions(app, optimalPath);
   } else   app->update_message("No path found between the selected intersections.");

}

void TTS(const std::string& str){
auto tts_thread = std::thread([str]() {
        std::stringstream ss;
        ss << "echo  \" " << str << " \"  | festival --tts"; 
        system(ss.str().c_str());
    });

    // Detach the thread so it can run independently without blocking the UI
    tts_thread.detach();
}