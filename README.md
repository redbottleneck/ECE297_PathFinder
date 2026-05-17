# GIS Project: Advanced Map Visualization and Routing 🗺️

This project is a high-performance Geographic Information System (GIS) application built with C++ and `ezgl`. It offers robust map visualization, efficient pathfinding, and advanced routing solutions for complex real-world scenarios.


This project was made with 2 other collaborators Nickel Ghante and Rehan Bhatii


Here are 2 in depth presentation of the project to get a visual understanding of the project

Presntation 1 : this presentation shows the initial design before complex path finding algorithm and TSP problem and is the basic GIS program
https://docs.google.com/presentation/d/1ypom075zxjEXQV9cPKn9bSfTsP8T2UHpk06oty-prK4/edit?usp=sharing


Presentation 2: this is the final project showcasing the complete project and the updated styling and complex algorithms and optimizations in place
https://docs.google.com/presentation/d/1WBm8TftP9tYHTJNT_Sxiy1vj3qpKFVZGqMVPiZkh9f8/edit?usp=sharing


## ✨ Key Features

| Feature Category | Specific Features | Unique Aspects & Impact |
| --- | --- | --- |
| **Map Visualization** 🌍 | - Interactive map rendering with **dynamic styles** | Dynamic rendering of streets (with varying line widths/dash styles based on type), features (parks, buildings), and Points of Interest (POIs) with **custom category icons** and **start/end point markers**. |
| | - Dynamic map styling (Light/Dark Mode) | Seamless switching between light and dark themes, enhancing readability with distinct color palettes for all map elements. |
| | - Display of subway stations | Integrated display of subway stations using OpenStreetMap (OSM) data for comprehensive urban navigation, with **custom icons and labels**. |
| | - **Zoom-adaptive detail & labels** | Dynamically adjusts visibility of street names, one-way arrows, and POI labels based on zoom level for optimal map clarity. |
| | - **Interactive highlighting & zoom-to-fit** | Highlights selected intersections and features, with auto-zoom functionality to focus on points of interest or computed paths. |
| | - **Gradient path visualization** | Draws computed paths with an **interpolated color gradient** for visual flow, enhanced with directional arrows. |
| | - **Dynamic distance scale** | Provides a real-time, adaptive distance scale on the map for accurate spatial context. |
| **Optimized Pathfinding** 🛣️ | - Multi-target Dijkstra for shortest paths | **Parallelized shortest path computation** across multiple destinations using OpenMP, building a highly efficient travel matrix for subsequent routing. |
| | - A\* search with turn penalties | Employs the A\* algorithm with an **optimized heuristic** for optimal pathfinding, incorporating **realistic turn penalties** to generate practical and efficient routes. |
| **Advanced Routing** 📦 | - Traveling Courier Problem (TCP) solver | Solves the **complex Traveling Courier Problem** (TSP with pickups/dropoffs) to optimize multi-delivery routes from depots, handling real-world constraints. |
| | - Greedy algorithm with **robust 2-Opt improvement** | Combines a randomized greedy heuristic for initial solutions with an **advanced 2-Opt local search** that includes **perturbations to escape local optima** and explores various segment permutations/reversals for robust route optimization. |
| **Performance & UI** ⚡ | - Multi-threading with OpenMP | **Significant performance gains** through OpenMP parallelization for computationally intensive routing and matrix generation, ensuring responsiveness. |
| | - Custom Timer for performance profiling & control | Integrated custom timing for precise performance analysis and **enforcing strict time limits** on complex algorithms (e.g., 2-Opt) to prevent timeouts. |
| | - **Optimized data structures** | Extensive use of `unordered_map` and `unordered_set` with pre-allocated `reserve` capacity for **near O(1) average-time lookups**, drastically speeding up graph traversals and data management. |
| | - Interactive search & TTS navigation | User-friendly search for intersections, visual path drawing, detailed turn-by-turn instructions, and **Text-to-Speech (TTS) for hands-free navigation**. |
| | - Formatted travel time and distance display | Clear, human-readable display of travel times and distances, adapting units for optimal clarity. |

## 🛠️ Technologies Used

  * **C++**: Core programming language for all logic and algorithms, emphasizing performance, memory management, and low-level control.
  * **`ezgl`**: Custom graphics library for efficient and interactive map rendering, providing a responsive visual experience.
  * **OpenMP**: Utilized for parallel computing to drastically improve the speed of complex algorithmic operations, demonstrating expertise in high-performance computing.

This project demonstrates strong capabilities in C++ programming, advanced algorithm design (graph theory, combinatorial optimization), parallel computing, and intuitive GUI development.
