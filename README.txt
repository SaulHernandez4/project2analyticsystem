================================================================================
CAMPUS FACILITY LOCATOR SYSTEM
Project 2 - C++ CLI Project (Final)
================================================================================

OVERVIEW
--------------------------------------------------------------------------------
A console-based campus navigation program that loads campus data from plain-text
files. Users can look up facilities by ID, name, or category, view how campus
buildings are connected, find reachable buildings and shortest routes, browse
the academic department hierarchy, and view summary reports.

The project applies three core data structures to a realistic problem:
a custom hash table (facility lookup by ID), an undirected graph with
Breadth-First Search (buildings and walkways), and a general tree (academic
departments), with all data loaded from text files.


TEAM / AUTHORS
--------------------------------------------------------------------------------
Course:      CSCE 2110
Instructor:  Mokarram
Semester:    Fall 2026
Team:        Saul Hernandez, Cooper Gounah, Colin Segovia

FEATURES
--------------------------------------------------------------------------------
File Loading
  - Loads buildings.txt, connections.txt, facilities.txt, and departments.txt
    from the data folder, in that order
  - Skips blank lines and comment lines (first non-whitespace character is #)
  - Trims whitespace (spaces, tabs, and Windows \r line endings) around fields
  - Rejects invalid records with a warning showing the filename, line number,
    and reason, then continues loading
  - A missing file prints an error naming the file; the file is treated as
    empty and the program keeps running
  - Prints a load summary line after each file (accepted and rejected counts);
    the facilities summary also reports hash capacity, entries, and collisions

Facility Records and Hash Table
  - Facilities are stored in a custom hash table keyed by facility ID
  - IDs are normalized to uppercase (f004 becomes F004) before validation,
    hashing, storing, and display
  - Duplicate IDs (ignoring case) are rejected and the first record is kept; a
    rejected duplicate does not change the collision count
  - View all facilities in the order they appear in facilities.txt, with the
    total
  - Search by ID (uses the hash table, never a scan): invalid format, not found,
    or found
  - Search by complete facility name (ignoring case and outer whitespace);
    every match is shown in file order with the match count
  - Search by complete category (ignoring case and outer whitespace); matching
    facilities are shown with the count
  - Facility category report: count and percentage (one decimal) for each
    category, grouped ignoring capitalization, with the total

Campus Graph and BFS
  - Buildings and walkways are loaded into an undirected graph
  - View the campus graph (each building and its neighbors, in the order the
    connections were accepted; "(no connections)" for isolated buildings)
  - Display total buildings, total connections, and the degree of each building
  - Find all buildings reachable from a chosen building using BFS, with visit
    order, distances, and a reachable count
  - Find the shortest path between two buildings using BFS
  - Graph connectivity report: totals, highest-degree buildings, isolated
    buildings, and number of connected components

Department Hierarchy (General Tree)
  - Departments are loaded into a general tree; siblings keep insertion order
  - Add a department from the menu (the first department becomes the root
    without a parent prompt; later departments require an existing parent)
  - Search for a department by name (shows parent, child count, and depth)
  - Display the department hierarchy, indented four spaces per level
  - Preorder, postorder, and level-order traversals
  - Department statistics: total departments, leaves, and tree height

Input Handling
  - Invalid menu input (blank, text, out-of-range) and text typed at numeric
    prompts are rejected with a message, and the menu is shown again
  - Names containing spaces are supported; blank names are rejected
  - Empty data structures display a clear message instead of failing


PROJECT STRUCTURE
--------------------------------------------------------------------------------
Project2/
|
|-- include/                    Header files (empty; all classes currently live
|                               in src/main.cpp. Kept with a .gitkeep file)
|
|-- src/                        Source files
|     |-- main.cpp              Menu loop, file loading, facility hash table,
|                               campus graph, and department tree
|
|-- data/                       The four starter input files (unchanged)
|     |-- buildings.txt
|     |-- connections.txt
|     |-- facilities.txt
|     |-- departments.txt
|
|-- testdata/                   Our own test files (including the hash
|                               collision test data)
|
|-- README.txt
|-- CONTRIBUTIONS.txt
|-- design_document.txt
|-- test_results.txt
|-- .gitignore


CLASSES AND DATA STRUCTURES
--------------------------------------------------------------------------------
Facility
  Stores facility ID, name, building name, and category.

FacilityHashTable
  Custom hash table keyed by facility ID (stored in uppercase). Uses separate
  chaining, so the table never fills up and has no fixed maximum number of
  facilities. Tracks capacity, entry count, and collision count.

FacilityManager
  Owns the hash table and the list of accepted facilities (kept in file order
  for display and scanning). Handles adding facilities, ID lookup, name and
  category search, and the list of categories (first accepted spelling).

CampusGraph
  Undirected, unweighted graph of buildings stored as an adjacency list.
  Provides display, counts and degrees, BFS reachability, shortest path, and the
  connectivity report. Neighbors are kept in accepted connection order and are
  never sorted, so BFS order is predictable.

DepartmentTree / DeptNode
  General tree of departments. Each node holds a vector of child pointers.
  The first accepted department is the root, and siblings keep insertion order.
  The destructor releases all nodes.

Data structure summary:
  Structure            Used for                          Behavior
  -------------------  --------------------------------  ----------------------
  Hash table           Facility lookup by ID             Chaining, O(1) average
  Undirected graph     Buildings and walkways            BFS, shortest path
  General tree         Department hierarchy              Pre/post/level-order


HASH FUNCTION AND COLLISION STRATEGY
--------------------------------------------------------------------------------
Hash function (custom, does not use std::hash). The key is the uppercase ID:

  h = 5381
  for each character c in the key:
      h = (h * 33 + c) mod 4294967291
  index = h mod capacity

Calculations use 64-bit integers so results are identical on every platform.

Collision strategy: separate chaining. Each bucket holds a linked chain of
entries, and a new entry is added to the end of its chain. Chaining was chosen
because chains can grow, so there is no arbitrary limit on the number of
facilities and the table can never be full.

A collision is counted when a NEW key is inserted into a bucket that already
holds at least one entry. Rejected duplicate keys are not counted.

Capacity: the default is 11 buckets, set in one place in main.cpp. It can be
overridden from the command line (see HOW TO RUN).


GRAPH REPRESENTATION
--------------------------------------------------------------------------------
The campus graph is an adjacency list: a std::vector of neighbor lists indexed
by building position in buildings.txt. Each accepted connection is added to both
endpoints but counted once. An adjacency list was chosen because the graph is
sparse, it grows dynamically with no fixed limit, and it keeps neighbors in the
order the connections were accepted. The same representation is used for
display, statistics, BFS, shortest path, and the connectivity report.


REQUIREMENTS
--------------------------------------------------------------------------------
  - A C++ compiler with C++11 or newer support (g++ recommended)
  - Works on Windows, Linux (including the UNT CSE CELL machines), or macOS


HOW TO BUILD
--------------------------------------------------------------------------------
From the project's root folder (the one containing include/, src/, and data/):

  g++ -std=c++11 -Wall -Wextra -I include src/main.cpp -o main

If more .cpp files are added to src/, list each of them in the command.
Visual Studio users can instead add the files from src/ and include/ to a
project and set "include" as an additional include directory.


HOW TO RUN
--------------------------------------------------------------------------------
Run the program from the project's ROOT folder so it can find the data files
(it looks for the data folder relative to the working directory):

  Windows:        main.exe
  Linux / macOS:  ./main

Optional command-line arguments:

  main [dataDirectory] [hashCapacity]

  dataDirectory   Folder containing the four input files (default: data)
  hashCapacity    Number of hash table buckets (default: 11)

Examples:

  Windows:        main.exe testdata\case1
  Linux / macOS:  ./main testdata/case1

  Linux / macOS:  ./main testdata/collision 7     (small table, more collisions)


USING THE PROGRAM
--------------------------------------------------------------------------------
Main menu:

   1. View all facilities
   2. Search facility by ID          Enter an ID such as F004 (case-insensitive)
   3. Search facility by name        Enter a complete name, e.g. Room 101
   4. Search facility by category    Enter a complete category, e.g. Classroom
   5. View campus graph
   6. Display graph counts and degrees
   7. Find reachable buildings (BFS) Enter a starting building name
   8. Find shortest path (BFS)       Enter a start and a destination building
   9. Add department                 Enter a name and a parent department
  10. Search department
  11. Display department hierarchy   One department per line, indented
  12. Preorder traversal             Departments as a sequence
  13. Postorder traversal
  14. Level-order traversal
  15. Department statistics
  16. Facility category report
  17. Graph connectivity report
   0. Exit

Facility ID search examples:
  Input   Result
  F004    Found: Computer Lab A | Science Building | Computer Lab
  f004    Same result as F004 (input normalized to uppercase)
  004     Invalid format: an ID is F followed by exactly three digits
  F999    Not found: no facility with ID F999

Example load summary on startup:
  buildings.txt: 7 accepted, 0 rejected
  connections.txt: 6 accepted, 0 rejected
  facilities.txt: 10 accepted, 0 rejected (hash capacity 11, entries 10,
  collisions 0)
  departments.txt: 7 accepted, 0 rejected


MATCHING RULES
--------------------------------------------------------------------------------
  - Names are matched without regard to capitalization (ASCII letters).
  - Whitespace around fields and typed names is trimmed; spaces inside names
    are preserved and must match exactly.
  - The spelling from the first accepted record is kept for buildings,
    categories, and departments.
  - Facility IDs are normalized to uppercase before validation. A valid ID is
    F followed by exactly three digits (for example F001).
  - A line is a comment only if its first non-whitespace character is #.
  - Order: buildings follow buildings.txt, neighbors follow accepted connection
    order, facilities follow facilities.txt, and tree siblings follow
    insertion order.


DATA FILE FORMATS
--------------------------------------------------------------------------------
Fields are separated by the pipe character ( | ), one record per line.
Blank lines and comment lines are skipped.

data/buildings.txt
  BuildingName
  Example:  Library
  Names must be unique ignoring capitalization.

data/connections.txt
  BuildingA|BuildingB
  Example:  Library|Student Union
  Both buildings must already be accepted. Self-connections and duplicates
  (including reversed duplicates such as A|B and B|A) are rejected.

data/facilities.txt
  FacilityID|FacilityName|BuildingName|Category
  Example:  F004|Computer Lab A|Science Building|Computer Lab
  The ID must be unique and the building must already be accepted. Facility
  names may repeat.

data/departments.txt
  DepartmentName|ParentName
  Example:  Computer Science|College of Engineering
  The first valid record is the root and uses NONE as its parent. Every later
  department must name a parent accepted on an earlier line.
  Departments added from the menu exist in memory only; the file is never
  modified.


VERSION CONTROL
--------------------------------------------------------------------------------
Developed collaboratively using Git and GitHub. Build outputs (*.exe, *.o) and
IDE folders (.vs/, .vscode/) are excluded through .gitignore.
https://github.com/SaulHernandez4/project2analyticsystem/tree/main
================================================================================
