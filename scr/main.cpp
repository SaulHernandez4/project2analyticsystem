#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <cctype>
#include <cstdlib>
#include <climits>
#include <queue>
#include <iomanip>

struct Facility {
    std::string id;
    std::string name;
    std::string building;
    std::string category;
};

static std::string trim(const std::string& s) {
    const std::string ws = " \t\r\n\f\v";
    std::size_t b = s.find_first_not_of(ws);
    if (b == std::string::npos) return "";
    std::size_t e = s.find_last_not_of(ws);
    return s.substr(b, e - b + 1);
}

static std::string toUpper(std::string s) {
    for (std::size_t i = 0; i < s.size(); ++i)
        s[i] = static_cast<char>(std::toupper(static_cast<unsigned char>(s[i])));
    return s;
}

static std::string toLower(std::string s) {
    for (std::size_t i = 0; i < s.size(); ++i)
        s[i] = static_cast<char>(std::tolower(static_cast<unsigned char>(s[i])));
    return s;
}

static bool equalsIgnoreCase(const std::string& a, const std::string& b) {
    return toLower(a) == toLower(b);
}

static bool isCommentLine(const std::string& line) {
    std::string t = trim(line);
    return !t.empty() && t[0] == '#';
}

static std::vector<std::string> splitFields(const std::string& line) {
    std::vector<std::string> fields;
    std::string cur;
    for (std::size_t i = 0; i < line.size(); ++i) {
        if (line[i] == '|') {
            fields.push_back(trim(cur));
            cur.clear();
        } else {
            cur += line[i];
        }
    }
    fields.push_back(trim(cur));
    return fields;
}

static bool isValidFacilityId(const std::string& id) {
    if (id.size() != 4 || id[0] != 'F') return false;
    for (int i = 1; i < 4; ++i)
        if (!std::isdigit(static_cast<unsigned char>(id[i]))) return false;
    return true;
}

static void warn(const std::string& file, int lineNo, const std::string& reason) {
    std::cout << "Warning: " << file << " line " << lineNo << ": " << reason << std::endl;
}

class FacilityHashTable {
public:
    explicit FacilityHashTable(std::size_t cap)
        : buckets_(cap == 0 ? 1 : cap, static_cast<Node*>(0)), entries_(0), collisions_(0) {}

    ~FacilityHashTable() {
        for (std::size_t i = 0; i < buckets_.size(); ++i) {
            Node* n = buckets_[i];
            while (n) {
                Node* next = n->next;
                delete n;
                n = next;
            }
        }
    }

    bool insert(const std::string& key, int index) {
        std::size_t b = hash(key);
        Node* n = buckets_[b];
        Node* tail = 0;
        while (n) {
            if (n->key == key) return false;
            tail = n;
            n = n->next;
        }
        Node* fresh = new Node(key, index);
        if (tail) {
            tail->next = fresh;
            ++collisions_;
        } else {
            buckets_[b] = fresh;
        }
        ++entries_;
        return true;
    }

    int find(const std::string& key) const {
        Node* n = buckets_[hash(key)];
        while (n) {
            if (n->key == key) return n->index;
            n = n->next;
        }
        return -1;
    }

    std::size_t capacity() const { return buckets_.size(); }
    std::size_t entries() const { return entries_; }
    std::size_t collisions() const { return collisions_; }

private:
    struct Node {
        std::string key;
        int index;
        Node* next;
        Node(const std::string& k, int i) : key(k), index(i), next(0) {}
    };

    FacilityHashTable(const FacilityHashTable&);
    FacilityHashTable& operator=(const FacilityHashTable&);

    std::size_t hash(const std::string& key) const {
        unsigned long long h = 5381ULL;
        for (std::size_t i = 0; i < key.size(); ++i)
            h = (h * 33ULL + static_cast<unsigned char>(key[i])) % 4294967291ULL;
        return static_cast<std::size_t>(h % buckets_.size());
    }

    std::vector<Node*> buckets_;
    std::size_t entries_;
    std::size_t collisions_;
};

class FacilityManager {
public:
    explicit FacilityManager(std::size_t hashCapacity) : table_(hashCapacity) {}

    bool add(const Facility& f) {
        int idx = static_cast<int>(records_.size());
        if (!table_.insert(f.id, idx)) return false;
        records_.push_back(f);
        return true;
    }

    const Facility* findById(const std::string& id) const {
        int idx = table_.find(id);
        return idx < 0 ? 0 : &records_[idx];
    }

    const std::vector<Facility>& all() const { return records_; }
    const FacilityHashTable& table() const { return table_; }

    std::vector<const Facility*> findByName(const std::string& name) const {
        std::vector<const Facility*> matches;
        for (std::size_t i = 0; i < records_.size(); ++i)
            if (equalsIgnoreCase(records_[i].name, name)) matches.push_back(&records_[i]);
        return matches;
    }

    std::vector<const Facility*> findByCategory(const std::string& category) const {
        std::vector<const Facility*> matches;
        for (std::size_t i = 0; i < records_.size(); ++i)
            if (equalsIgnoreCase(records_[i].category, category)) matches.push_back(&records_[i]);
        return matches;
    }

    const std::vector<std::string>& categories() const { return categories_; }

    std::size_t countInCategory(const std::string& category) const {
        std::size_t count = 0;
        for (std::size_t i = 0; i < records_.size(); ++i)
            if (equalsIgnoreCase(records_[i].category, category)) ++count;
        return count;
    }

    std::string canonicalCategory(const std::string& cat) const {
        for (std::size_t i = 0; i < categories_.size(); ++i)
            if (equalsIgnoreCase(categories_[i], cat)) return categories_[i];
        return cat;
    }

    void recordCategory(const std::string& cat) {
        for (std::size_t i = 0; i < categories_.size(); ++i)
            if (equalsIgnoreCase(categories_[i], cat)) return;
        categories_.push_back(cat);
    }

private:
    FacilityHashTable table_;
    std::vector<Facility> records_;
    std::vector<std::string> categories_;
};

static int findBuilding(const std::vector<std::string>& buildings, const std::string& name) {
    for (std::size_t i = 0; i < buildings.size(); ++i)
        if (equalsIgnoreCase(buildings[i], name)) return static_cast<int>(i);
    return -1;
}

class CampusGraph {
public:
    explicit CampusGraph(std::size_t buildingCount)
        : adjacency_(buildingCount) {}

    void loadConnections(const std::string& path,
                         const std::string& fileName,
                         const std::vector<std::string>& buildings) {
        int accepted = 0;
        int rejected = 0;

        std::ifstream in(path.c_str());

        if (!in) {
            std::cout << "Error: cannot open file "
                      << fileName << std::endl;

            std::cout << fileName << ": 0 accepted, 0 rejected"
                      << std::endl;
            return;
        }

        std::string line;
        int lineNo = 0;

        while (std::getline(in, line)) {
            ++lineNo;

            if (trim(line).empty() || isCommentLine(line))
                continue;

            std::vector<std::string> fields = splitFields(line);

            if (fields.size() != 2) {
                warn(fileName, lineNo,
                     "wrong field count (expected 2 fields)");
                ++rejected;
                continue;
            }

            std::string buildingA = fields[0];
            std::string buildingB = fields[1];

            if (buildingA.empty() || buildingB.empty()) {
                warn(fileName, lineNo,
                     "building names cannot be empty");
                ++rejected;
                continue;
            }

            int first = findBuilding(buildings, buildingA);
            int second = findBuilding(buildings, buildingB);

            if (first < 0) {
                warn(fileName, lineNo,
                     "unknown building '" + buildingA + "'");
                ++rejected;
                continue;
            }

            if (second < 0) {
                warn(fileName, lineNo,
                     "unknown building '" + buildingB + "'");
                ++rejected;
                continue;
            }

            if (first == second) {
                warn(fileName, lineNo,
                     "a building cannot be connected to itself");
                ++rejected;
                continue;
            }

            if (hasConnection(first, second)) {
                warn(fileName, lineNo,
                     "duplicate connection between '" +
                     buildings[first] + "' and '" +
                     buildings[second] + "'");
                ++rejected;
                continue;
            }

            adjacency_[first].push_back(second);
            adjacency_[second].push_back(first);

            ++accepted;
        }

        std::cout << fileName << ": "
                  << accepted << " accepted, "
                  << rejected << " rejected"
                  << std::endl;
    }

    void displayGraph(
        const std::vector<std::string>& buildings
    ) const {

        if (buildings.empty()) {
            std::cout << "No buildings are loaded." << std::endl;
            return;
        }

        std::cout << "\nCampus Graph:" << std::endl;

        for (std::size_t i = 0; i < buildings.size(); ++i) {
            std::cout << buildings[i] << ": ";

            if (adjacency_[i].empty()) {
                std::cout << "(no connections)";
            }
            else {
                for (std::size_t j = 0;
                     j < adjacency_[i].size(); ++j) {

                    if (j > 0)
                        std::cout << ", ";

                    std::cout << buildings[adjacency_[i][j]];
                }
            }

            std::cout << std::endl;
        }
    }

    void displayStats(
        const std::vector<std::string>& buildings
    ) const {

        std::size_t totalEdges = 0;

        for (std::size_t i = 0;
             i < adjacency_.size(); ++i) {

            totalEdges += adjacency_[i].size();
        }

        totalEdges /= 2;

        std::cout << "\nCampus Graph Statistics:" << std::endl;

        std::cout << "Total buildings: "
                  << buildings.size() << std::endl;

        std::cout << "Total connections: "
                  << totalEdges << std::endl;

        std::cout << "Building degrees:" << std::endl;

        for (std::size_t i = 0;
             i < buildings.size(); ++i) {

            std::cout << "  " << buildings[i] << ": "
                      << adjacency_[i].size() << std::endl;
        }
    }

    void BFS(const std::string& startName,
             const std::vector<std::string>& buildings) const {

        int start = findBuilding(buildings, startName);

        if (start < 0) {
            std::cout << "Unknown building: '"
                      << startName << "'." << std::endl;
            return;
        }

        std::vector<bool> visited(buildings.size(), false);
        std::vector<int> distance(buildings.size(), -1);

        std::queue<int> pending;

        visited[start] = true;
        distance[start] = 0;
        pending.push(start);

        std::cout << "\nBFS reachable buildings from "
                  << buildings[start] << ":" << std::endl;

        while (!pending.empty()) {

            int current = pending.front();
            pending.pop();

            std::cout << "  " << buildings[current]
                      << " (distance "
                      << distance[current] << ")"
                      << std::endl;

            for (std::size_t i = 0;
                 i < adjacency_[current].size(); ++i) {

                int neighbor = adjacency_[current][i];

                if (!visited[neighbor]) {

                    visited[neighbor] = true;

                    distance[neighbor] =
                        distance[current] + 1;

                    pending.push(neighbor);
                }
            }
        }

        int reachable = 0;

        for (std::size_t i = 0;
             i < visited.size(); ++i) {

            if (visited[i])
                ++reachable;
        }

        std::cout << "Reachable buildings: "
                  << reachable << " out of "
                  << buildings.size() << std::endl;
    }

    // Final feature: find shortest route using BFS.
    void shortestPath(const std::string& startName,
                      const std::string& destinationName,
                      const std::vector<std::string>& buildings) const {

        int start = findBuilding(buildings, trim(startName));
        int destination = findBuilding(buildings, trim(destinationName));

        if (start < 0) {
            std::cout << "Unknown starting building: '"
                      << startName << "'." << std::endl;
            return;
        }

        if (destination < 0) {
            std::cout << "Unknown destination building: '"
                      << destinationName << "'." << std::endl;
            return;
        }

        std::vector<bool> visited(buildings.size(), false);
        std::vector<int> parent(buildings.size(), -1);

        std::queue<int> pending;

        visited[start] = true;
        pending.push(start);

        while (!pending.empty() && !visited[destination]) {

            int current = pending.front();
            pending.pop();

            for (std::size_t i = 0;
                 i < adjacency_[current].size(); ++i) {

                int next = adjacency_[current][i];

                if (!visited[next]) {
                    visited[next] = true;
                    parent[next] = current;
                    pending.push(next);
                }
            }
        }

        if (!visited[destination]) {
            std::cout << "No path exists from "
                      << buildings[start] << " to "
                      << buildings[destination] << "."
                      << std::endl;
            return;
        }

        std::vector<int> path;

        for (int at = destination; at != -1; at = parent[at])
            path.push_back(at);

        std::cout << "Shortest path from "
                  << buildings[start] << " to "
                  << buildings[destination] << ":"
                  << std::endl;

        for (std::size_t i = path.size(); i > 0; --i)
            std::cout << buildings[path[i - 1]] << std::endl;

        std::cout << "Connections: "
                  << (path.size() - 1) << std::endl;
    }

    // Final feature: graph connectivity report.
    void connectivityReport(
        const std::vector<std::string>& buildings
    ) const {

        if (buildings.empty()) {
            std::cout << "Graph connectivity report: no buildings loaded."
                      << std::endl;

            std::cout << "Total buildings: 0\n"
                      << "Total connections: 0\n"
                      << "Highest degree: 0\n"
                      << "Isolated buildings: None\n"
                      << "Connected components: 0"
                      << std::endl;
            return;
        }

        std::size_t edges = 0;
        std::size_t highest = 0;

        for (std::size_t i = 0; i < adjacency_.size(); ++i) {
            edges += adjacency_[i].size();

            if (adjacency_[i].size() > highest)
                highest = adjacency_[i].size();
        }

        edges /= 2;

        std::cout << "\nGraph Connectivity Report" << std::endl;
        std::cout << "Total buildings: "
                  << buildings.size() << std::endl;

        std::cout << "Total connections: "
                  << edges << std::endl;

        std::cout << "Highest degree (" << highest << "):"
                  << std::endl;

        for (std::size_t i = 0; i < buildings.size(); ++i) {
            if (adjacency_[i].size() == highest)
                std::cout << "  " << buildings[i] << std::endl;
        }

        std::cout << "Isolated buildings: ";

        bool foundIsolated = false;

        for (std::size_t i = 0; i < buildings.size(); ++i) {
            if (adjacency_[i].empty()) {
                if (foundIsolated)
                    std::cout << ", ";

                std::cout << buildings[i];
                foundIsolated = true;
            }
        }

        if (!foundIsolated)
            std::cout << "None";

        std::cout << std::endl;

        std::vector<bool> visited(buildings.size(), false);
        std::size_t components = 0;

        for (std::size_t i = 0; i < buildings.size(); ++i) {

            if (visited[i])
                continue;

            ++components;

            std::queue<int> pending;

            visited[i] = true;
            pending.push(static_cast<int>(i));

            while (!pending.empty()) {

                int current = pending.front();
                pending.pop();

                for (std::size_t j = 0;
                     j < adjacency_[current].size(); ++j) {

                    int next = adjacency_[current][j];

                    if (!visited[next]) {
                        visited[next] = true;
                        pending.push(next);
                    }
                }
            }
        }

        std::cout << "Connected components: "
                  << components << std::endl;
    }

private:

    bool hasConnection(int first, int second) const {

        for (std::size_t i = 0;
             i < adjacency_[first].size(); ++i) {

            if (adjacency_[first][i] == second)
                return true;
        }

        return false;
    }

    std::vector<std::vector<int> > adjacency_;
};

static void loadBuildings(const std::string& path, const std::string& fileName,
                          std::vector<std::string>& buildings) {
    int accepted = 0, rejected = 0;
    std::ifstream in(path.c_str());
    if (!in) {
        std::cout << "Error: cannot open file " << fileName << std::endl;
    } else {
        std::string line;
        int lineNo = 0;
        while (std::getline(in, line)) {
            ++lineNo;
            if (trim(line).empty() || isCommentLine(line)) continue;
            std::string name = trim(line);
            if (name.find('|') != std::string::npos) {
                warn(fileName, lineNo, "wrong field count (expected 1 field)");
                ++rejected;
                continue;
            }
            if (findBuilding(buildings, name) >= 0) {
                warn(fileName, lineNo, "duplicate building name '" + name + "'");
                ++rejected;
                continue;
            }
            buildings.push_back(name);
            ++accepted;
        }
    }
    std::cout << fileName << ": " << accepted << " accepted, " << rejected << " rejected" << std::endl;
}

static void loadFacilities(const std::string& path, const std::string& fileName,
                           const std::vector<std::string>& buildings, FacilityManager& mgr) {
    int accepted = 0, rejected = 0;
    std::ifstream in(path.c_str());
    if (!in) {
        std::cout << "Error: cannot open file " << fileName << std::endl;
    } else {
        std::string line;
        int lineNo = 0;
        while (std::getline(in, line)) {
            ++lineNo;
            if (trim(line).empty() || isCommentLine(line)) continue;
            std::vector<std::string> f = splitFields(line);
            if (f.size() != 4) {
                warn(fileName, lineNo, "wrong field count (expected 4 fields)");
                ++rejected;
                continue;
            }
            if (f[0].empty() || f[1].empty() || f[2].empty() || f[3].empty()) {
                warn(fileName, lineNo, "empty required field");
                ++rejected;
                continue;
            }
            std::string id = toUpper(f[0]);
            if (!isValidFacilityId(id)) {
                warn(fileName, lineNo, "invalid facility ID '" + f[0] + "'");
                ++rejected;
                continue;
            }
            int b = findBuilding(buildings, f[2]);
            if (b < 0) {
                warn(fileName, lineNo, "unknown building '" + f[2] + "'");
                ++rejected;
                continue;
            }
            if (mgr.findById(id)) {
                warn(fileName, lineNo, "duplicate facility ID " + id);
                ++rejected;
                continue;
            }
            Facility fac;
            fac.id = id;
            fac.name = f[1];
            fac.building = buildings[b];
            mgr.recordCategory(f[3]);
            fac.category = mgr.canonicalCategory(f[3]);
            mgr.add(fac);
            ++accepted;
        }
    }
    std::cout << fileName << ": " << accepted << " accepted, " << rejected << " rejected"
              << " (hash capacity " << mgr.table().capacity()
              << ", entries " << mgr.table().entries()
              << ", collisions " << mgr.table().collisions() << ")" << std::endl;
}

static void viewAllFacilities(const FacilityManager& mgr) {
    const std::vector<Facility>& all = mgr.all();
    if (all.empty()) {
        std::cout << "No facilities loaded." << std::endl;
        return;
    }
    std::cout << "ID   | Name | Building | Category" << std::endl;
    for (std::size_t i = 0; i < all.size(); ++i)
        std::cout << all[i].id << " | " << all[i].name << " | "
                  << all[i].building << " | " << all[i].category << std::endl;
    std::cout << "Total facilities: " << all.size() << std::endl;
}

static bool readLine(const std::string& prompt, std::string& out) {
    std::cout << prompt;
    if (!std::getline(std::cin, out)) return false;
    out = trim(out);
    return true;
}

static void searchFacilityById(const FacilityManager& mgr) {
    std::string input;
    if (!readLine("Enter facility ID: ", input)) return;
    std::string id = toUpper(input);
    if (!isValidFacilityId(id)) {
        std::cout << "Invalid format: an ID is F followed by exactly three digits" << std::endl;
        return;
    }
    const Facility* f = mgr.findById(id);
    if (!f) {
        std::cout << "Not found: no facility with ID " << id << std::endl;
        return;
    }
    std::cout << "Found: " << f->name << " | " << f->building << " | " << f->category << std::endl;
}

static void printFacilityMatches(const std::vector<const Facility*>& matches) {
    for (std::size_t i = 0; i < matches.size(); ++i)
        std::cout << matches[i]->id << " | " << matches[i]->name << " | "
                  << matches[i]->building << " | " << matches[i]->category << std::endl;
    std::cout << "Matches: " << matches.size() << std::endl;
}

static void searchFacilityByName(const FacilityManager& mgr) {
    if (mgr.all().empty()) {
        std::cout << "No facilities loaded." << std::endl;
        return;
    }
    std::string name;
    if (!readLine("Enter facility name: ", name)) return;
    if (name.empty()) {
        std::cout << "Error: facility name cannot be blank." << std::endl;
        return;
    }
    std::vector<const Facility*> matches = mgr.findByName(name);
    if (matches.empty()) {
        std::cout << "No facilities named '" << name << "' were found." << std::endl;
        std::cout << "Matches: 0" << std::endl;
        return;
    }
    printFacilityMatches(matches);
}

static void searchFacilityByCategory(const FacilityManager& mgr) {
    if (mgr.all().empty()) {
        std::cout << "No facilities loaded." << std::endl;
        return;
    }
    std::string category;
    if (!readLine("Enter facility category: ", category)) return;
    if (category.empty()) {
        std::cout << "Error: category cannot be blank." << std::endl;
        return;
    }
    std::vector<const Facility*> matches = mgr.findByCategory(category);
    if (matches.empty()) {
        std::cout << "No facilities in category '" << category << "' were found." << std::endl;
        std::cout << "Matches: 0" << std::endl;
        return;
    }
    printFacilityMatches(matches);
}

static void printCategoryReport(const FacilityManager& mgr) {
    const std::size_t total = mgr.all().size();
    std::cout << "\nFacility Category Report" << std::endl;
    if (total == 0) {
        std::cout << "No facilities are available." << std::endl;
        std::cout << "Total: 0" << std::endl;
        return;
    }
    const std::vector<std::string>& cats = mgr.categories();
    std::size_t width = 8;
    for (std::size_t i = 0; i < cats.size(); ++i)
        if (cats[i].size() > width) width = cats[i].size();

    std::cout << std::left << std::setw(static_cast<int>(width) + 2) << "Category"
              << std::setw(8) << "Count" << "Percentage" << std::endl;
    std::ios_base::fmtflags oldFlags = std::cout.flags();
    std::streamsize oldPrecision = std::cout.precision();
    for (std::size_t i = 0; i < cats.size(); ++i) {
        std::size_t count = mgr.countInCategory(cats[i]);
        double pct = 100.0 * static_cast<double>(count) / static_cast<double>(total);
        std::cout << std::left << std::setw(static_cast<int>(width) + 2) << cats[i]
                  << std::setw(8) << count
                  << std::fixed << std::setprecision(1) << pct << "%" << std::endl;
        std::cout.flags(oldFlags);
        std::cout.precision(oldPrecision);
    }
    std::cout << std::left << std::setw(static_cast<int>(width) + 2) << "Total"
              << std::setw(8) << total << "100.0%" << std::endl;
    std::cout.flags(oldFlags);
}

static void printMenu() {
    std::cout << "\n===== Campus Navigator =====" << std::endl;
    std::cout << " 1. View all facilities" << std::endl;
    std::cout << " 2. Search facility by ID" << std::endl;
    std::cout << " 3. Search facility by name" << std::endl;
    std::cout << " 4. Search facility by category" << std::endl;
    std::cout << " 5. View campus graph" << std::endl;
    std::cout << " 6. Display graph counts and degrees" << std::endl;
    std::cout << " 7. Find reachable buildings (BFS)" << std::endl;
    std::cout << " 8. Find shortest path (BFS)" << std::endl;
    std::cout << " 9. Add department" << std::endl;
    std::cout << "10. Search department" << std::endl;
    std::cout << "11. Display department hierarchy" << std::endl;
    std::cout << "12. Preorder traversal" << std::endl;
    std::cout << "13. Postorder traversal" << std::endl;
    std::cout << "14. Level-order traversal" << std::endl;
    std::cout << "15. Department statistics" << std::endl;
    std::cout << "16. Facility category report" << std::endl;
    std::cout << "17. Graph connectivity report" << std::endl;
    std::cout << " 0. Exit" << std::endl;
}

static bool parseMenuChoice(const std::string& s, int& value) {
    if (s.empty() || s.size() > 6) return false;
    for (std::size_t i = 0; i < s.size(); ++i)
        if (!std::isdigit(static_cast<unsigned char>(s[i]))) return false;
    value = std::atoi(s.c_str());
    return true;
}

//member c stuff
struct DeptNode {
    std::string name;
    DeptNode* parent;
    std::vector<DeptNode*> children;
    explicit DeptNode(const std::string& n) : name(n), parent(0) {}

};

class DepartmentTree {
public:
    DepartmentTree() : root_(0), size_(0) {}
    ~DepartmentTree() { destroy(root_); }

    bool empty() const { return root_ == 0; }
    std::size_t size() const { return size_; }

    const DeptNode* find(const std::string& name) const { return findIn(root_, name); }

    int add(const std::string& name, const std::string& parentName) {
        if (findIn(root_, name)) return 1;
        if (!root_) {
            root_ = new DeptNode(name);
            ++size_;
            return 0;
        }
        DeptNode* p = findIn(root_, parentName);
        if (!p) return 2;
        DeptNode* n = new DeptNode(name);
        n->parent = p;
        p->children.push_back(n);
        ++size_;
        return 0;
    }

    static int depthOf(const DeptNode* n) {
        int d = 0;
        while (n && n->parent) {
            ++d;
            n = n->parent;
        }
        return d;
    }

    void printHierarchy() const { printNode(root_, 0); }

    std::vector<std::string> preorder() const {
        std::vector<std::string> out;
        preOrderCollect(root_, out);
        return out;
    }

    std::vector<std::string> postorder() const {
        std::vector<std::string> out;
        postOrderCollect(root_, out);
        return out;
    }
    std::vector<std::string> levelorder() const {
        std::vector<std::string> out;
        levelOrderCollect(root_, out);
        return out;
    }

    void displayStats() {
        if (!root_) {
            std::cout << "\nThe tree is empty.\n";
            std::cout << "Total departments: 0\n";
            std::cout << "Leaves: 0\n";
            std::cout << "Height: N/A\n";
            return;
        }
        TreeStats s = computeStats(root_);
        std::cout << "\nTotal departments: " << s.total << std::endl;
        std::cout << "Leaves: " << s.leaves << std::endl;
        std::cout << "Height: " << s.height << std::endl;
    }

private:
    DepartmentTree(const DepartmentTree&);
    DepartmentTree& operator=(const DepartmentTree&);

    struct TreeStats {
        std::size_t total = 0;
        std::size_t leaves = 0;
        int height = -1;
    };

    static void destroy(DeptNode* n) {
        if (!n) return;
        for (std::size_t i = 0; i < n->children.size(); ++i) destroy(n->children[i]);
        delete n;
    }

    static DeptNode* findIn(DeptNode* n, const std::string& name) {
        if (!n) return 0;
        if (equalsIgnoreCase(n->name, name)) return n;
        for (std::size_t i = 0; i < n->children.size(); ++i) {
            DeptNode* r = findIn(n->children[i], name);
            if (r) return r;
        }
        return 0;
    }

    static void printNode(const DeptNode* n, int depth) {
        if (!n) return;
        std::cout << std::string(static_cast<std::size_t>(depth) * 4, ' ') << n->name << std::endl;
        for (std::size_t i = 0; i < n->children.size(); ++i)
            printNode(n->children[i], depth + 1);
    }

    static void preOrderCollect(const DeptNode* n, std::vector<std::string>& out) {
        if (!n) return;
        out.push_back(n->name);
        for (std::size_t i = 0; i < n->children.size(); ++i)
            preOrderCollect(n->children[i], out);
    }

    static void postOrderCollect(const DeptNode* n, std::vector<std::string>& out) {
        if (!n) return;
        for (std::size_t i = 0; i < n->children.size(); ++i)
            postOrderCollect(n->children[i], out);
        out.push_back(n->name);
    }

    static void levelOrderCollect(const DeptNode* n, std::vector<std::string>& out) {
        if (!n) return;
        std::queue<const DeptNode*> q;
        q.push(n);

        while (!q.empty()) {
            const DeptNode* n = q.front();
            q.pop();

            out.push_back(n->name);
            for (std::size_t i = 0; i < n->children.size();++i)
                if (n->children[i])
                    q.push(n->children[i]);

        }
    }

    static TreeStats computeStats(const DeptNode* n) {
        TreeStats s;
        if (!n) return s;

        s.total = 1;
        bool hasChild = false;
        int maxChildHeight = -1;

        for (std::size_t i = 0; i < n->children.size(); ++i) {
            if (!n->children[i]) continue;
            hasChild = true;

            TreeStats c = computeStats(n->children[i]);
            s.total += c.total;
            s.leaves += c.leaves;
            maxChildHeight = std::max(maxChildHeight, c.height);
        }
        if (!hasChild) s.leaves = 1;
        s.height = maxChildHeight + 1;
        return s;
    }

    DeptNode* root_;
    std::size_t size_;
};

static void loadDepartments(const std::string& path, const std::string& fileName, DepartmentTree& tree) {
    int accepted = 0, rejected = 0;
    std::ifstream in(path.c_str());
    if (!in) {
        std::cout << "Error: cannot open file " << fileName << std::endl;
    }
    else {
        std::string line;
        int lineNo = 0;
        while (std::getline(in, line)) {
            ++lineNo;
            if (trim(line).empty() || isCommentLine(line)) continue;
            std::vector<std::string> f = splitFields(line);
            if (f.size() != 2) {
                warn(fileName, lineNo, "wrong field count (expected 2 fields)");
                ++rejected;
                continue;
            }
            const std::string& name = f[0];
            const std::string& parent = f[1];
            if (name.empty() || parent.empty()) {
                warn(fileName, lineNo, "empty required field");
                ++rejected;
                continue;
            }
            bool parentIsNone = equalsIgnoreCase(parent, "NONE");
            if (tree.empty()) {
                if (!parentIsNone) {
                    warn(fileName, lineNo,
                        "first department must be the root with parent NONE (got '" + parent + "')");
                    ++rejected;
                    continue;
                }
            }
            else {
                if (tree.find(name)) {
                    warn(fileName, lineNo, "duplicate department '" + name + "'");
                    ++rejected;
                    continue;
                }
                if (!tree.find(parent)) {
                    if (parentIsNone)
                        warn(fileName, lineNo, "root already exists; only the first department may use NONE");
                    else
                        warn(fileName, lineNo, "unknown parent '" + parent + "'");
                    ++rejected;
                    continue;
                }
            }
            tree.add(name, parent);
            ++accepted;
        }
    }
    std::cout << fileName << ": " << accepted << " accepted, " << rejected << " rejected" << std::endl;
}

static void addDepartment(DepartmentTree& tree) {
    std::string name, parent;
    if (!readLine("Enter department name: ", name)) return;
    if (name.empty()) {
        std::cout << "Error: department name cannot be blank" << std::endl;
        return;
    }
    if (tree.find(name)) {
        std::cout << "Error: department '" << name << "' already exists" << std::endl;
        return;
    }
    if (tree.empty()) {
        tree.add(name, "");
        std::cout << "Added '" << name << "' as the root department" << std::endl;
        return;
    }
    if (!readLine("Enter parent department: ", parent)) return;
    if (parent.empty()) {
        std::cout << "Error: parent name cannot be blank" << std::endl;
        return;
    }
    const DeptNode* p = tree.find(parent);
    if (!p) {
        std::cout << "Error: parent department '" << parent << "' does not exist" << std::endl;
        return;
    }
    tree.add(name, p->name);
    std::cout << "Added '" << name << "' under '" << p->name << "'." << std::endl;
}

static void searchDepartment(const DepartmentTree& tree) {
    if (tree.empty()) {
        std::cout << "No departments are loaded." << std::endl;
        return;
    }
    std::string name;
    if (!readLine("Enter department name: ", name)) return;
    if (name.empty()) {
        std::cout << "Error: department name cannot be blank." << std::endl;
        return;
    }
    const DeptNode* n = tree.find(name);
    if (!n) {
        std::cout << "Not found: no department named '" << name << "'." << std::endl;
        return;
    }
    std::cout << "Name: " << n->name << std::endl;
    std::cout << "Parent: " << (n->parent ? n->parent->name : std::string("None")) << std::endl;
    std::cout << "Direct children: " << n->children.size() << std::endl;
    std::cout << "Depth: " << tree.depthOf(n) << std::endl;
    return;
}

static void displayDepartmentHierarchy(const DepartmentTree& tree) {
    if (tree.empty()) {
        std::cout << "No departments are loaded." << std::endl;
        return;
    }
    tree.printHierarchy();
    return;
}

static void runPreorderTraversal(const DepartmentTree& tree) {
    if (tree.empty()) {
        std::cout << "No departments are loaded." << std::endl;
        return;
    }
    std::vector<std::string> seq = tree.preorder();
    std::cout << "Preorder: ";
    for (std::size_t i = 0; i < seq.size(); ++i) {
        if (i) std::cout << " -> ";
        std::cout << seq[i];
    }
    std::cout << std::endl;
}

static void runPostorderTraversal(const DepartmentTree& tree) {
    if (tree.empty()) {
        std::cout << "No departments are loaded." << std::endl;
        return;
    }
    std::vector<std::string> seq = tree.postorder();
    std::cout << "Postorder: ";
    for (std::size_t i = 0; i < seq.size(); ++i) {
        if (i) std::cout << " -> ";
        std::cout << seq[i];
    }
    std::cout << std::endl;
}
static void runLevelorderTraversal(const DepartmentTree& tree) {
    if (tree.empty()) {
        std::cout << "No departments are loaded." << std::endl;
        return;
    }
    std::vector<std::string> seq = tree.levelorder();
    std::cout << "Level order: ";
    for (std::size_t i = 0; i < seq.size(); ++i) {
        if (i) std::cout << " -> ";
        std::cout << seq[i];
    }
    std::cout << std::endl;
}

int main(int argc, char* argv[]) {
    std::string dataDir = "data";
    std::size_t hashCapacity = 11;
    if (argc > 1) dataDir = argv[1];
    if (argc > 2) {
        long c = std::atol(argv[2]);
        if (c > 0) hashCapacity = static_cast<std::size_t>(c);
        else std::cout << "Invalid hash capacity; using " << hashCapacity << std::endl;
    }
    if (!dataDir.empty() && dataDir[dataDir.size() - 1] != '/' && dataDir[dataDir.size() - 1] != '\\')
        dataDir += "/";

    std::vector<std::string> buildings;
    FacilityManager facilities(hashCapacity);
    DepartmentTree departments;

    loadBuildings(dataDir + "buildings.txt", "buildings.txt", buildings);

    // MEMBER B: load connections.txt here (after buildings, before facilities) and print its load summary.

    CampusGraph campusGraph(buildings.size());
    campusGraph.loadConnections(
        dataDir + "connections.txt",
        "connections.txt",
        buildings
    );

    loadFacilities(dataDir + "facilities.txt", "facilities.txt", buildings, facilities);

    // MEMBER C: load departments.txt here and print its load summary.

    
    loadDepartments(dataDir + "departments.txt", "departments.txt", departments);

    bool running = true;
    while (running) {
        printMenu();
        std::string line;
        if (!readLine("Enter choice: ", line)) break;
        int choice = 0;
        if (!parseMenuChoice(line, choice)) {
            std::cout << "Invalid input: please enter a number from 0 to 17." << std::endl;
            continue;
        }
        switch (choice) {
            case 1:
                viewAllFacilities(facilities);
                break;
            case 2:
                searchFacilityById(facilities);
                break;
            case 3:
                searchFacilityByName(facilities);
                break;
            case 4:
                searchFacilityByCategory(facilities);
                break;
            case 5:
                // MEMBER B: call the "view campus graph" function here.
                campusGraph.displayGraph(buildings);
                break;
            case 6:
                // MEMBER B: call the "display graph counts and degrees" function here.
                campusGraph.displayStats(buildings);
                break;
            case 7: {
                std::string startBuilding;

                if (!readLine("Enter starting building: ", startBuilding))
                    break;

                startBuilding = trim(startBuilding);

                if (startBuilding.empty()) {
                    std::cout << "Error: building name cannot be blank."
                    << std::endl;
                    break;
                }

                campusGraph.BFS(startBuilding, buildings);
                break;
            }
            case 8: {
                // MEMBER B: prompt for a start and destination building and call the shortest path (BFS) function here (BFS-4, BFS-5).
                std::string startBuilding;
                std::string destinationBuilding;

                if (!readLine("Enter starting building: ", startBuilding))
                    break;

                if (!readLine("Enter destination building: ", destinationBuilding))
                    break;

                if (trim(startBuilding).empty() ||
                    trim(destinationBuilding).empty()) {

                    std::cout << "Error: building names cannot be blank."
                        << std::endl;
                    break;
                }

                campusGraph.shortestPath(
                    startBuilding,
                    destinationBuilding,
                    buildings
                );

                break;
            }
            case 9:
                addDepartment(departments);
                break;
            case 10:
                searchDepartment(departments);
                break;
            case 11:
                displayDepartmentHierarchy(departments);
                break;
            case 12:
                runPreorderTraversal(departments);
                break;
            case 13:
                runPostorderTraversal(departments);
                break;
            case 14:
                runLevelorderTraversal(departments);
                break;
            case 15:
                departments.displayStats();
                break;
            case 16:
                printCategoryReport(facilities);
                break;
            case 17:
                // MEMBER B: call the graph connectivity report function here (RPT-2).
                campusGraph.connectivityReport(buildings);
                break;
            case 0:
                std::cout << "Goodbye." << std::endl;
                running = false;
                break;
            default:
                std::cout << "Invalid input: please enter a number from 0 to 17." << std::endl;
                break;
        }
    }
    return 0;
}
