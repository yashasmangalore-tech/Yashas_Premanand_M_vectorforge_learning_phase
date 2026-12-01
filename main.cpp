// The command-line interface (CLI). It reads one command per line from the
// keyboard (standard input), and calls the Engine.
// Run it like:   ./vectorforge <dimension> <logfile> <metric>
// Example:       ./vectorforge 3 my.log l2

#include <algorithm>
#include <cctype>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include "engine.h"

static bool readNumbers(std::istringstream& iss, Vector& out) {
    double x;
    while (iss >> x) {
        out.push_back(x);
    }
    return iss.eof();
}

static void printHelp() {
    std::cout << "Commands:\n"
              << "  INSERT <id> <v1> ... <vn>   add or update a vector\n"
              << "  DELETE <id>                 remove a vector\n"
              << "  SEARCH <k> <q1> ... <qn>    find the k closest vectors\n"
              << "  LIST [limit]                show stored vectors (optionally only the first <limit>)\n"
              << "  RECOVER                     rebuild memory from the log file\n"
              << "  METRIC <l2|cosine|dot|manhattan>  change the distance formula\n"
              << "  TRACE <ON|OFF>              show every vector visited by SEARCH\n"
              << "  QUIT                        exit\n";
}

static void handleInsert(Engine& engine, std::istringstream& args) {
    int id;
    Vector v;
    if (!(args >> id) || !readNumbers(args, v)) {
        std::cout << "Usage: INSERT <id> <v1> <v2> ... <vn>\n";
        return;
    }
    engine.insert(id, v);
    std::cout << "OK inserted id " << id << "\n";
}

static void handleDelete(Engine& engine, std::istringstream& args) {
    int id;
    if (!(args >> id)) {
        std::cout << "Usage: DELETE <id>\n";
        return;
    }
    if (engine.remove(id)) {
        std::cout << "OK deleted id " << id << "\n";
    } else {
        std::cout << "No vector with id " << id << "\n";
    }
}

static void handleSearch(Engine& engine, std::istringstream& args) {
    long k;
    Vector query;
    if (!(args >> k) || k < 0 || !readNumbers(args, query)) {
        std::cout << "Usage: SEARCH <k> <q1> <q2> ... <qn>\n";
        return;
    }
    std::vector<SearchResult> results = engine.search(query, static_cast<size_t>(k));
    if (results.empty()) {
        std::cout << "(no results)\n";
    }
    for (const SearchResult& r : results) {
        std::cout << "id=" << r.id << "  distance=" << r.distance << "\n";
    }
}

static void handleList(const Engine& engine, std::istringstream& args) {
    long limit = -1;
    if (args >> limit) {
        if (limit < 0) {
            std::cout << "Usage: LIST [limit]   (limit must be 0 or more)\n";
            return;
        }
    } else if (!args.eof()) {
        std::cout << "Usage: LIST [limit]\n";
        return;
    }

    const std::map<int, Vector>& all = engine.allVectors();
    if (all.empty()) {
        std::cout << "(no vectors stored)\n";
        return;
    }

    size_t shown = 0;
    for (const auto& entry : all) {
        if (limit >= 0 && shown >= static_cast<size_t>(limit)) {
            break;
        }
        std::cout << "id=" << entry.first << "  [";
        const Vector& v = entry.second;
        for (size_t i = 0; i < v.size(); ++i) {
            if (i > 0) std::cout << ", ";
            std::cout << v[i];
        }
        std::cout << "]\n";
        ++shown;
    }
    if (shown < all.size()) {
        std::cout << "... showing " << shown << " of " << all.size() << " vectors\n";
    }
}

static void handleTrace(Engine& engine, std::istringstream& args) {
    std::string mode;
    args >> mode;
    std::transform(mode.begin(), mode.end(), mode.begin(),
                   [](unsigned char c) { return std::toupper(c); });
    if (mode == "ON") {
        engine.setVisitCallback([](int id, double d) {
            std::cout << "  visited id=" << id << "  distance=" << d << "\n";
        });
        std::cout << "Trace is ON\n";
    } else if (mode == "OFF") {
        engine.setVisitCallback(nullptr);
        std::cout << "Trace is OFF\n";
    } else {
        std::cout << "Usage: TRACE <ON|OFF>\n";
    }
}

int main(int argc, char* argv[]) {
    try {
        size_t dimension = 3;
        std::string logPath = "vectorforge.log";
        std::string metricName = "l2";
        if (argc > 1) dimension = std::stoul(argv[1]);
        if (argc > 2) logPath = argv[2];
        if (argc > 3) metricName = argv[3];

        Engine engine(dimension, logPath, makeMetric(metricName),
                      std::make_unique<BruteForceSearch>());

        std::cout << "Mini-VectorForge  (dimension=" << dimension << ", metric="
                  << engine.metricName() << ", log=" << logPath << ")\n";
        printHelp();

        std::string line;
        while (std::getline(std::cin, line)) {
            std::istringstream iss(line);
            std::string cmd;
            if (!(iss >> cmd)) {
                continue;
            }
            std::transform(cmd.begin(), cmd.end(), cmd.begin(),
                           [](unsigned char c) { return std::toupper(c); });
            try {
                if (cmd == "INSERT") {
                    handleInsert(engine, iss);
                } else if (cmd == "DELETE") {
                    handleDelete(engine, iss);
                } else if (cmd == "SEARCH") {
                    handleSearch(engine, iss);
                } else if (cmd == "LIST") {
                    handleList(engine, iss);
                } else if (cmd == "RECOVER") {
                    engine.recover();
                    std::cout << "OK recovered " << engine.size() << " vectors\n";
                } else if (cmd == "METRIC") {
                    std::string name;
                    iss >> name;
                    engine.setMetric(makeMetric(name));
                    std::cout << "Metric is now " << engine.metricName() << "\n";
                } else if (cmd == "TRACE") {
                    handleTrace(engine, iss);
                } else if (cmd == "QUIT") {
                    break;
                } else {
                    std::cout << "Unknown command '" << cmd << "'\n";
                    printHelp();
                }
            } catch (const std::exception& e) {
                std::cout << "Error: " << e.what() << "\n";
            }
        }
    } catch (const std::exception& e) {
        std::cerr << "Fatal error: " << e.what() << "\n";
        return 1;
    }
    return 0;
}