#ifndef PIXELFORGEGAMECOLLECTION_GAME_COLLECTION_H
#define PIXELFORGEGAMECOLLECTION_GAME_COLLECTION_H

#include <cstddef>
#include <string>
#include <utility>
#include <vector>

// Value object grouping a single game's attributes. Default member initialisers
// prevent uninitialised numeric values if a record is default-constructed.
struct GameRecord {
    int id{};
    std::string title;
    std::string platform;
    int releaseYear{};
    int hoursPlayed{};

    GameRecord() = default;

    GameRecord(int recordId,
               std::string gameTitle,
               std::string gamePlatform,
               int year,
               int hours)
        : id(recordId),
          title(std::move(gameTitle)),
          platform(std::move(gamePlatform)),
          releaseYear(year),
          hoursPlayed(hours) {}
};

// Encapsulates collection storage, unique ID generation, and validation rules
// so callers cannot corrupt internal state or bypass record invariants.
class GameCollection {
public:
    // Named domain bounds avoid hard-coded magic numbers across implementation and tests.
    static constexpr int kMinReleaseYear = 1950;
    static constexpr int kMaxReleaseYear = 2030;

    GameCollection() = default;

    // Validates and trims input before mutating state so failed additions leave
    // the collection unchanged (REQ-GCT-001, REQ-GCT-006).
    bool addGame(const std::string& title,
                 const std::string& platform,
                 int releaseYear,
                 int hoursPlayed,
                 std::string& errorMessage);

    // Returns a const reference to avoid copying records on read-only views
    // whilst preventing external callers from mutating storage directly (REQ-GCT-002).
    [[nodiscard]] const std::vector<GameRecord>& getAllGames() const noexcept;

    // Allows the UI layer to verify an ID exists before prompting for replacement
    // fields, keeping console behaviour aligned with the UML state machine diagram.
    [[nodiscard]] bool containsId(int id) const noexcept;

    // Returns indices of records whose title or platform contains the trimmed query
    // (case-insensitive). Returns empty on blank queries rather than dumping all records (REQ-GCT-003).
    [[nodiscard]] std::vector<std::size_t> searchGames(const std::string& query) const;

    // Verifies the target ID before validating replacement fields so a missing ID
    // reports a lookup error rather than a field validation error (REQ-GCT-004, REQ-GCT-006).
    bool updateGame(int id,
                    const std::string& newTitle,
                    const std::string& newPlatform,
                    int newReleaseYear,
                    int newHoursPlayed,
                    std::string& errorMessage);

    // Deletes the matching record without shifting or reassigning other record IDs (REQ-GCT-005).
    bool removeGame(int id, std::string& errorMessage);

private:
    std::vector<GameRecord> records_;

    // Monotonic counter ensures deleted IDs are never reused, preventing ambiguity
    // when referencing earlier records.
    int nextId_{1};

    [[nodiscard]] bool findIndexById(int id, std::size_t& outIndex) const noexcept;
};

#endif //PIXELFORGEGAMECOLLECTION_GAME_COLLECTION_H
