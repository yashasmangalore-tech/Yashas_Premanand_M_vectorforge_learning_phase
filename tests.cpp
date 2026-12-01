// tests.cpp
// Automated tests. No test library is needed: we use three tiny macros.
//   CHECK(cond)          -> passes if cond is true
//   CHECK_NEAR(a, b)     -> passes if a and b are almost equal (for doubles)
//   CHECK_THROWS(expr)   -> passes if expr throws an exception
// Run it, and it prints FAIL lines for anything wrong plus a summary.

#include <cmath>
#include <cstdio>
#include <iostream>
#include <string>
#include <type_traits>

#include "engine.h"

static int checks = 0;
static int failures = 0;

#define CHECK(cond)                                                          \
    do {                                                                     \
        ++checks;                                                            \
        if (!(cond)) {                                                       \
            ++failures;                                                      \
            std::cout << "FAIL (line " << __LINE__ << "): " #cond "\n";      \
        }                                                                    \
    } while (0)

#define CHECK_NEAR(a, b) CHECK(std::fabs((a) - (b)) < 1e-6)

#define CHECK_THROWS(expr)                                                   \
    do {                                                                     \
        ++checks;                                                            \
        bool threw = false;                                                  \
        try {                                                                \
            expr;                                                            \
        } catch (const std::exception&) {                                    \
            threw = true;                                                    \
        }                                                                    \
        if (!threw) {                                                        \
            ++failures;                                                      \
            std::cout << "FAIL (line " << __LINE__                           \
                      << "): expected an exception from " #expr "\n";        \
        }                                                                    \
    } while (0)

// Deletes any old log file so every test starts clean, and returns its name.
static std::string freshLog(const std::string& name) {
    std::remove(name.c_str());
    return name;
}

// Returns a pointer to a new Engine. (An Engine cannot be copied because its log
// file cannot be copied, so we hand it back inside a unique_ptr instead.)
static std::unique_ptr<Engine> makeEngine(size_t dim, const std::string& logName,
                                          const std::string& metric = "l2") {
    return std::make_unique<Engine>(dim, freshLog(logName), makeMetric(metric),
                                    std::make_unique<BruteForceSearch>());
}

// ---------------------------------------------------------------------------
// a) The three formulas against values worked out by hand
// ---------------------------------------------------------------------------
static void testDistances() {
    L2Distance l2;
    CosineDistance cosine;
    DotProductDistance dot;

    // L2: (0,0) to (3,4) is the classic 3-4-5 triangle -> 5
    CHECK_NEAR(l2.distance({0, 0}, {3, 4}), 5.0);
    CHECK_NEAR(l2.distance({1, 2, 3}, {1, 2, 3}), 0.0);

    // Cosine: same direction -> 0, perpendicular -> 1, opposite -> 2
    CHECK_NEAR(cosine.distance({1, 0}, {2, 0}), 0.0);
    CHECK_NEAR(cosine.distance({1, 0}, {0, 1}), 1.0);
    CHECK_NEAR(cosine.distance({1, 0}, {-1, 0}), 2.0);
    // (1,2,3).(4,5,6) = 32, |a|=sqrt(14), |b|=sqrt(77) -> 1 - 32/sqrt(1078) = 0.0253681
    CHECK_NEAR(cosine.distance({1, 2, 3}, {4, 5, 6}), 0.0253681);

    // Dot: (1,2,3).(4,5,6) = 32, we return the negative -> -32
    CHECK_NEAR(dot.distance({1, 2, 3}, {4, 5, 6}), -32.0);
    // A bigger dot product must give a SMALLER score (closer)
    CHECK(dot.distance({1, 1}, {5, 5}) < dot.distance({1, 1}, {2, 2}));

    // Bad inputs
    // Manhattan: |0-3| + |0-4| = 7 (L2 gave 5 for the same points)
    ManhattanDistance manhattan;
    CHECK_NEAR(manhattan.distance({0, 0}, {3, 4}), 7.0);
    CHECK_NEAR(manhattan.distance({1, -2}, {-1, 2}), 6.0);  // |1-(-1)| + |-2-2| = 2 + 4
    CHECK_NEAR(manhattan.distance({5, 5, 5}, {5, 5, 5}), 0.0);
    CHECK_THROWS(manhattan.distance({1, 2}, {1, 2, 3}));
    CHECK_THROWS(manhattan.distance({}, {}));

    CHECK_THROWS(l2.distance({1, 2}, {1, 2, 3}));  // different dimensions
    CHECK_THROWS(l2.distance({}, {}));             // empty
    CHECK_THROWS(cosine.distance({0, 0}, {1, 1})); // zero vector
    CHECK_THROWS(makeMetric("banana"));            // unknown name
}

// ---------------------------------------------------------------------------
// b) 25 vectors, top-3 and top-5 must be in the right order
// ---------------------------------------------------------------------------
static void testTopK() {
    std::unique_ptr<Engine> enginePtr = makeEngine(2, "test_topk.log");
    Engine& engine = *enginePtr;
    for (int i = 1; i <= 25; ++i) {
        engine.insert(i, {static_cast<double>(i), 0.0});  // vector i sits at (i, 0)
    }

    // Query at x = 10.2. Distances: 10->0.2, 11->0.8, 9->1.2, 12->1.8, 8->2.2
    std::vector<SearchResult> top3 = engine.search({10.2, 0.0}, 3);
    CHECK(top3.size() == 3);
    CHECK(top3[0].id == 10);
    CHECK(top3[1].id == 11);
    CHECK(top3[2].id == 9);

    std::vector<SearchResult> top5 = engine.search({10.2, 0.0}, 5);
    CHECK(top5.size() == 5);
    CHECK(top5[0].id == 10);
    CHECK(top5[1].id == 11);
    CHECK(top5[2].id == 9);
    CHECK(top5[3].id == 12);
    CHECK(top5[4].id == 8);
    CHECK_NEAR(top5[0].distance, 0.2);

    // Same data, different formula chosen at runtime
    engine.setMetric(makeMetric("dot"));
    std::vector<SearchResult> byDot = engine.search({1.0, 0.0}, 1);
    CHECK(byDot[0].id == 25);  // biggest dot product = closest

    engine.setMetric(makeMetric("manhattan"));
    CHECK(engine.metricName() == "manhattan");
    std::vector<SearchResult> byManhattan = engine.search({10.2, 0.0}, 2);
    CHECK(byManhattan[0].id == 10);
    CHECK_NEAR(byManhattan[0].distance, 0.2);
    CHECK(byManhattan[1].id == 11);
}

// ---------------------------------------------------------------------------
// c) Update uses the new values, delete removes from results
// ---------------------------------------------------------------------------
static void testUpdateAndDelete() {
    std::unique_ptr<Engine> enginePtr = makeEngine(2, "test_update.log");
    Engine& engine = *enginePtr;
    engine.insert(1, {0, 0});
    engine.insert(2, {5, 5});

    CHECK(engine.search({0, 0}, 1)[0].id == 1);

    engine.insert(1, {100, 100});  // same ID -> update
    CHECK(engine.size() == 2);     // still 2 vectors, not 3
    CHECK(engine.search({0, 0}, 1)[0].id == 2);
    CHECK(engine.search({100, 100}, 1)[0].id == 1);
    CHECK_NEAR(engine.search({100, 100}, 1)[0].distance, 0.0);

    // allVectors() (used by the LIST command) shows exactly what is in memory
    CHECK(engine.allVectors().size() == 2);
    CHECK(engine.allVectors().at(1)[0] == 100.0);  // the updated value
    CHECK(engine.allVectors().at(2)[0] == 5.0);

    CHECK(engine.remove(1) == true);
    CHECK(engine.allVectors().count(1) == 0);      // gone from the listing too
    std::vector<SearchResult> after = engine.search({100, 100}, 5);
    CHECK(after.size() == 1);
    CHECK(after[0].id == 2);
}

// ---------------------------------------------------------------------------
// d) Edge cases
// ---------------------------------------------------------------------------
static void testEdgeCases() {
    std::unique_ptr<Engine> enginePtr = makeEngine(2, "test_edge.log");
    Engine& engine = *enginePtr;

    CHECK(engine.search({1, 1}, 3).empty());  // empty engine

    engine.insert(1, {1, 1});
    engine.insert(2, {2, 2});

    CHECK(engine.search({1, 1}, 0).empty());   // k = 0
    CHECK(engine.search({1, 1}, 10).size() == 2);  // k bigger than stored count

    CHECK_THROWS(engine.insert(3, {1, 2, 3}));  // wrong dimension
    CHECK_THROWS(engine.insert(3, {}));         // empty vector
    CHECK_THROWS(engine.search({1, 2, 3}, 1));  // wrong-sized query
    CHECK(engine.size() == 2);                  // failed inserts changed nothing

    CHECK(engine.remove(999) == false);         // deleting a missing ID
    CHECK(engine.size() == 2);
}

// ---------------------------------------------------------------------------
// e) Crash recovery
// ---------------------------------------------------------------------------
static void testCrashRecovery() {
    std::string logName = freshLog("test_recovery.log");
    std::vector<SearchResult> before;

    {   // Everything inside these braces dies at the closing brace ("crash")
        Engine engine(2, logName, makeMetric("l2"), std::make_unique<BruteForceSearch>());
        engine.insert(1, {1, 1});
        engine.insert(2, {2, 2});
        engine.insert(3, {3, 3});
        engine.insert(4, {4, 4});
        engine.insert(5, {5, 5});
        engine.remove(2);
        engine.remove(4);
        before = engine.search({0, 0}, 5);
        CHECK(before.size() == 3);
    }

    // A brand new engine using the same log file
    Engine engine2(2, logName, makeMetric("l2"), std::make_unique<BruteForceSearch>());
    CHECK(engine2.size() == 0);  // nothing in memory until we recover
    engine2.recover();
    CHECK(engine2.size() == 3);

    std::vector<SearchResult> after = engine2.search({0, 0}, 5);
    CHECK(after.size() == before.size());
    for (size_t i = 0; i < before.size() && i < after.size(); ++i) {
        CHECK(after[i].id == before[i].id);
        CHECK_NEAR(after[i].distance, before[i].distance);
    }

    // Sequence numbers keep increasing after a restart: 5 inserts + 2 deletes = 7,
    // so the next entry must be number 8.
    engine2.insert(9, {9, 9});
    WriteAheadLog reader(logName);
    std::vector<LogRecord> records = reader.readAll();
    CHECK(records.size() == 8);
    CHECK(records.back().seq == 8);
    CHECK(records.back().id == 9);
}

// ---------------------------------------------------------------------------
// Other checks: log cannot be copied, bonus trace works
// ---------------------------------------------------------------------------
static void testLogAndTrace() {
    // This is checked while compiling: if someone makes WriteAheadLog
    // copyable, this line stops compiling.
    static_assert(!std::is_copy_constructible<WriteAheadLog>::value, "log must not be copyable");
    static_assert(!std::is_copy_assignable<WriteAheadLog>::value, "log must not be copyable");

    std::unique_ptr<Engine> enginePtr = makeEngine(2, "test_trace.log");
    Engine& engine = *enginePtr;
    for (int i = 1; i <= 4; ++i) {
        engine.insert(i, {static_cast<double>(i), 0.0});
    }
    int visited = 0;
    engine.setVisitCallback([&visited](int, double) { ++visited; });
    engine.search({0, 0}, 1);
    CHECK(visited == 4);  // the search looked at every vector
}

int main() {
    testDistances();
    testTopK();
    testUpdateAndDelete();
    testEdgeCases();
    testCrashRecovery();
    testLogAndTrace();

    // Clean up the temporary log files
    for (const char* f : {"test_topk.log", "test_update.log", "test_edge.log",
                          "test_recovery.log", "test_trace.log"}) {
        std::remove(f);
    }

    std::cout << checks - failures << " / " << checks << " checks passed\n";
    return failures == 0 ? 0 : 1;
}