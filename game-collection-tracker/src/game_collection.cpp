#include "game_collection.h"

#include <cctype>
#include <iterator>
#include <utility>

namespace {

// Converts ASCII characters to lowercase safely. Casting to unsigned char avoids
// undefined behaviour if plain char is signed and holds a negative byte value.
std::string toLower(const std::string& text) {
    std::string result = text;
    for (char& ch : result) {
        ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    }
    return result;
}

// Strips leading and trailing whitespace so space-only entries fail validation
// and stored titles or platforms remain consistently formatted.
std::string trim(const std::string& text) {
    const auto first = text.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) {
        return {};
    }
    const auto last = text.find_last_not_of(" \t\r\n");
    return text.substr(first, last - first + 1);
}

// Centralises all domain validation rules in one authoritative helper (DRY) so
// addGame and updateGame always enforce identical constraints (REQ-GCT-006).
bool isValidRecord(const std::string& trimmedTitle,
                   const std::string& trimmedPlatform,
                   int releaseYear,
                   int hoursPlayed,
                   std::string& errorMessage) {
    if (trimmedTitle.empty()) {
        errorMessage = "Title cannot be blank.";
        return false;
    }
    if (trimmedPlatform.empty()) {
        errorMessage = "Platform cannot be blank.";
        return false;
    }
    if (releaseYear < GameCollection::kMinReleaseYear ||
        releaseYear > GameCollection::kMaxReleaseYear) {
        errorMessage = "Release year must be between " +
                       std::to_string(GameCollection::kMinReleaseYear) + " and " +
                       std::to_string(GameCollection::kMaxReleaseYear) + ".";
        return false;
    }
    if (hoursPlayed < 0) {
        errorMessage = "Hours played cannot be negative.";
        return false;
    }
    return true;
}

} // namespace

bool GameCollection::addGame(const std::string& title,
                             const std::string& platform,
                             int releaseYear,
                             int hoursPlayed,
                             std::string& errorMessage) {
    std::string cleanedTitle = trim(title);
    std::string cleanedPlatform = trim(platform);

    if (!isValidRecord(cleanedTitle, cleanedPlatform, releaseYear, hoursPlayed, errorMessage)) {
        return false;
    }

    errorMessage.clear();
    records_.emplace_back(nextId_++,
                          std::move(cleanedTitle),
                          std::move(cleanedPlatform),
                          releaseYear,
                          hoursPlayed);
    return true;
}

const std::vector<GameRecord>& GameCollection::getAllGames() const noexcept {
    return records_;
}

bool GameCollection::containsId(int id) const noexcept {
    std::size_t unusedIndex = 0;
    return findIndexById(id, unusedIndex);
}

std::vector<std::size_t> GameCollection::searchGames(const std::string& query) const {
    const std::string cleanedQuery = trim(query);
    // An empty substring matches every string in std::string::find; returning early
    // prevents blank queries from returning the entire collection unintentionally.
    if (cleanedQuery.empty()) {
        return {};
    }

    std::vector<std::size_t> matches;
    const std::string lowerQuery = toLower(cleanedQuery);

    for (std::size_t i = 0; i < records_.size(); ++i) {
        const std::string lowerTitle = toLower(records_[i].title);
        const std::string lowerPlatform = toLower(records_[i].platform);
        if (lowerTitle.find(lowerQuery) != std::string::npos ||
            lowerPlatform.find(lowerQuery) != std::string::npos) {
            matches.push_back(i);
        }
    }
    return matches;
}

bool GameCollection::updateGame(int id,
                                const std::string& newTitle,
                                const std::string& newPlatform,
                                int newReleaseYear,
                                int newHoursPlayed,
                                std::string& errorMessage) {
    std::size_t index = 0;
    if (!findIndexById(id, index)) {
        errorMessage = "No game record found with ID " + std::to_string(id) + ".";
        return false;
    }

    std::string cleanedTitle = trim(newTitle);
    std::string cleanedPlatform = trim(newPlatform);

    if (!isValidRecord(cleanedTitle, cleanedPlatform, newReleaseYear, newHoursPlayed, errorMessage)) {
        return false;
    }

    errorMessage.clear();
    records_[index].title = std::move(cleanedTitle);
    records_[index].platform = std::move(cleanedPlatform);
    records_[index].releaseYear = newReleaseYear;
    records_[index].hoursPlayed = newHoursPlayed;
    return true;
}

bool GameCollection::removeGame(int id, std::string& errorMessage) {
    std::size_t index = 0;
    if (!findIndexById(id, index)) {
        errorMessage = "No game record found with ID " + std::to_string(id) + ".";
        return false;
    }

    errorMessage.clear();
    records_.erase(std::next(records_.begin(), static_cast<std::ptrdiff_t>(index)));
    return true;
}

bool GameCollection::findIndexById(int id, std::size_t& outIndex) const noexcept {
    for (std::size_t i = 0; i < records_.size(); ++i) {
        if (records_[i].id == id) {
            outIndex = i;
            return true;
        }
    }
    return false;
}