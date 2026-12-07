#include "game_collection.h"

#include <iostream>
#include <string>
#include <vector>

namespace {

// Tracks assertion outcomes for a single test case. Replacing <cassert> ensures
// every verification check executes in both Debug and Release (NDEBUG) builds.
struct TestContext {
    bool passed{true};

    void expect(bool condition, const std::string& failureDetail) {
        if (!condition) {
            passed = false;
            std::cerr << "       Assertion failed: " << failureDetail << '\n';
        }
    }
};

using TestFunction = void (*)(TestContext&);

struct TestCase {
    const char* id;
    const char* reqTrace;
    const char* description;
    TestFunction run;
};

// Creates a fresh, predictable fixture so tests that need pre-existing records
// stay DRY without sharing mutable state across test cases.
GameCollection createSeededCollection() {
    GameCollection collection;
    std::string error;
    collection.addGame("Celeste", "Switch", 2018, 25, error);       // ID 1
    collection.addGame("Pong", "Arcade", 1950, 0, error);           // ID 2
    collection.addGame("Future Title", "PC", 2030, 1, error);       // ID 3
    return collection;
}

// TC-00: Verify a newly constructed collection starts empty and handles queries safely.
void testEmptyCollectionStartsClean(TestContext& ctx) {
    GameCollection collection;

    ctx.expect(collection.getAllGames().empty(),
               "New collection should start empty.");
    ctx.expect(collection.searchGames("Celeste").empty(),
               "Searching an empty collection should return no matches.");
    ctx.expect(!collection.containsId(1),
               "Empty collection should not report any existing ID.");
}

// TC-01: Verify valid additions assign ID 1, trim outer whitespace, and clear stale errors.
void testAddValidGameRecord(TestContext& ctx) {
    GameCollection collection;
    std::string error = "stale error";

    const bool added = collection.addGame("  Celeste  ", " Switch ", 2018, 25, error);

    ctx.expect(added, "Valid record should be accepted.");
    ctx.expect(error.empty(), "Error message should clear after a successful add.");
    ctx.expect(collection.getAllGames().size() == 1, "Collection size should be 1.");

    if (!collection.getAllGames().empty()) {
        const GameRecord& first = collection.getAllGames()[0];
        ctx.expect(first.id == 1, "First record should receive ID 1.");
        ctx.expect(first.title == "Celeste", "Stored title should be trimmed.");
        ctx.expect(first.platform == "Switch", "Stored platform should be trimmed.");
        ctx.expect(first.releaseYear == 2018, "Stored release year should be 2018.");
        ctx.expect(first.hoursPlayed == 25, "Stored hours played should be 25.");
    }
}

// TC-02: Verify inclusive lower/upper release-year boundaries and zero play hours pass.
void testAddBoundaryValues(TestContext& ctx) {
    GameCollection collection;
    std::string error;

    ctx.expect(collection.addGame("Pong", "Arcade", GameCollection::kMinReleaseYear, 0, error),
               "Lower boundary year (1950) and 0 play hours should be accepted.");
    ctx.expect(collection.addGame("Future Title", "PC", GameCollection::kMaxReleaseYear, 1, error),
               "Upper boundary year (2030) should be accepted.");
    ctx.expect(collection.getAllGames().size() == 2,
               "Both boundary records should be stored.");
}

// TC-03: Verify invalid additions fail with error feedback whilst leaving stored data intact.
void testRejectInvalidInputsOnAdd(TestContext& ctx) {
    GameCollection collection = createSeededCollection();
    const std::size_t initialSize = collection.getAllGames().size();
    std::string error;

    ctx.expect(!collection.addGame("   ", "PC", 2020, 5, error) && !error.empty(),
               "Whitespace-only title should be rejected.");
    ctx.expect(!collection.addGame("Hades", " \t ", 2020, 5, error) && !error.empty(),
               "Whitespace-only platform should be rejected.");
    ctx.expect(!collection.addGame("Hades", "PC", GameCollection::kMinReleaseYear - 1, 5, error) &&
                   !error.empty(),
               "Release year below minimum (1949) should be rejected.");
    ctx.expect(!collection.addGame("Hades", "PC", GameCollection::kMaxReleaseYear + 1, 5, error) &&
                   !error.empty(),
               "Release year above maximum (2031) should be rejected.");
    ctx.expect(!collection.addGame("Hades", "PC", 2020, -2, error) && !error.empty(),
               "Negative play hours (-2) should be rejected.");
    ctx.expect(collection.getAllGames().size() == initialSize,
               "Collection size must remain unchanged after rejected additions.");
}

// TC-05: Verify case-insensitive, trimmed, unknown, and blank search queries.
void testSearchKeywordsAndEdgeQueries(TestContext& ctx) {
    const GameCollection collection = createSeededCollection();

    const auto platformMatches = collection.searchGames("switch");
    ctx.expect(platformMatches.size() == 1 &&
                   collection.getAllGames()[platformMatches[0]].title == "Celeste",
               "Lowercase platform search 'switch' should match Celeste.");

    const auto paddedTitleMatches = collection.searchGames("  CELESTE  ");
    ctx.expect(paddedTitleMatches.size() == 1 &&
                   collection.getAllGames()[paddedTitleMatches[0]].id == 1,
               "Padded uppercase search should match Celeste.");

    ctx.expect(collection.searchGames("unknown").empty(),
               "Unknown keyword should return no matches.");
    ctx.expect(collection.searchGames("   ").empty(),
               "Whitespace-only search query should return no matches.");
}

// TC-06a: Verify valid updates modify only the target record and trim replacement text.
void testUpdateExistingRecord(TestContext& ctx) {
    GameCollection collection = createSeededCollection();
    std::string error = "stale error";

    ctx.expect(collection.containsId(1), "Seeded collection should contain ID 1.");

    const bool updated = collection.updateGame(1, "  Celeste  ", " PC ", 2018, 30, error);
    ctx.expect(updated, "Updating existing ID 1 with valid fields should succeed.");
    ctx.expect(error.empty(), "Error message should clear after a successful update.");
    ctx.expect(collection.getAllGames()[0].title == "Celeste",
               "Updated title should be stored trimmed.");
    ctx.expect(collection.getAllGames()[0].platform == "PC",
               "Updated platform should be stored trimmed.");
    ctx.expect(collection.getAllGames()[0].hoursPlayed == 30,
               "Updated hours played should be 30.");
}

// TC-06b: Verify invalid edits leave existing state unchanged and missing IDs fail cleanly.
void testUpdateRejectsInvalidFieldsAndMissingId(TestContext& ctx) {
    GameCollection collection = createSeededCollection();
    std::string error;

    ctx.expect(!collection.containsId(999), "Missing ID 999 should report false.");

    ctx.expect(!collection.updateGame(1, "   ", "PC", 2018, 30, error) && !error.empty(),
               "Invalid replacement fields on ID 1 should fail.");
    ctx.expect(collection.getAllGames()[0].title == "Celeste" &&
                   collection.getAllGames()[0].platform == "Switch",
               "Failed update must leave original record fields unchanged.");

    ctx.expect(!collection.updateGame(999, "Test", "PC", 2020, 1, error) && !error.empty(),
               "Updating missing ID 999 should fail with an error message.");
}

// TC-07: Verify removal deletes the target record, rejects missing IDs, and never reuses IDs.
void testRemoveRecordAndPreserveMonotonicIds(TestContext& ctx) {
    GameCollection collection = createSeededCollection();
    std::string error = "stale error";

    ctx.expect(collection.removeGame(2, error), "Removing existing ID 2 should succeed.");
    ctx.expect(error.empty(), "Error message should clear after a successful removal.");
    ctx.expect(!collection.containsId(2), "ID 2 should no longer exist after removal.");
    ctx.expect(collection.getAllGames().size() == 2, "Collection size should decrease to 2.");

    ctx.expect(!collection.removeGame(999, error) && !error.empty(),
               "Removing missing ID 999 should fail with an error message.");

    // Adding a new record after deleting ID 2 must assign ID 4 rather than reusing ID 2.
    ctx.expect(collection.addGame("Hades", "PC", 2020, 45, error),
               "Adding a new record after deletion should succeed.");
    ctx.expect(collection.getAllGames().back().id == 4,
               "New record after deleting ID 2 should receive monotonic ID 4.");
}

} // namespace

int main() {
    // Centralised test registry makes adding, reordering, or disabling cases a single-line change.
    const std::vector<TestCase> suite = {
        {"TC-00", "REQ-GCT-002, 003", "Empty collection starts clean and handles search safely",
         testEmptyCollectionStartsClean},
        {"TC-01", "REQ-GCT-001", "Add valid game record with sequential ID and trimmed text",
         testAddValidGameRecord},
        {"TC-02", "REQ-GCT-001, 006", "Accept boundary years (1950, 2030) and 0 play hours",
         testAddBoundaryValues},
        {"TC-03", "REQ-GCT-006", "Reject blank text, out-of-range years, and negative hours",
         testRejectInvalidInputsOnAdd},
        {"TC-05", "REQ-GCT-003", "Case-insensitive search, trimmed, unknown, and blank queries",
         testSearchKeywordsAndEdgeQueries},
        {"TC-06a", "REQ-GCT-004", "Update existing ID cleanly and trim replacement text",
         testUpdateExistingRecord},
        {"TC-06b", "REQ-GCT-004, 006", "Protect state on invalid edit and reject missing ID",
         testUpdateRejectsInvalidFieldsAndMissingId},
        {"TC-07", "REQ-GCT-005", "Remove existing ID, reject missing ID, preserve monotonic IDs",
         testRemoveRecordAndPreserveMonotonicIds},
    };

    std::cout << "=== PixelForge Game Collection Tracker: Automated Unit Tests ===\n";

    int passedCount = 0;
    for (const TestCase& test : suite) {
        TestContext ctx;
        test.run(ctx);

        if (ctx.passed) {
            ++passedCount;
            std::cout << "[PASS] " << test.id << " (" << test.reqTrace << "): "
                      << test.description << '\n';
        } else {
            std::cout << "[FAIL] " << test.id << " (" << test.reqTrace << "): "
                      << test.description << '\n';
        }
    }

    std::cout << "----------------------------------------------------------------\n";
    std::cout << "Summary: " << passedCount << "/" << suite.size()
              << " automated test cases passed.\n";

    return (passedCount == static_cast<int>(suite.size())) ? 0 : 1;
}