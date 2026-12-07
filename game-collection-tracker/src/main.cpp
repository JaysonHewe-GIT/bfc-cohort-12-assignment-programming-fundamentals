#include "game_collection.h"

#include <charconv>
#include <iostream>
#include <string>
#include <system_error>

namespace {

// Keeps menu presentation separate from control dispatch so wording changes stay localised.
void displayMenu() {
    std::cout << "\n=== Game Collection Tracker ===\n"
              << "1. Add game\n"
              << "2. View all games\n"
              << "3. Search games\n"
              << "4. Update game\n"
              << "5. Remove game\n"
              << "0. Exit\n";
}

// Local whitespace helper keeps UI input parsing decoupled from GameCollection internals.
std::string trimInput(const std::string& text) {
    const auto first = text.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) {
        return {};
    }
    const auto last = text.find_last_not_of(" \t\r\n");
    return text.substr(first, last - first + 1);
}

// Reads a full line and parses strictly with std::from_chars. Using line-based
// input prevents leftover newlines from skipping subsequent std::getline calls
// and rejects partial numbers (such as "2020abc"), blank lines, and overflow.
bool readInt(const std::string& prompt, int& outValue) {
    while (true) {
        std::cout << prompt;
        std::string line;
        if (!std::getline(std::cin, line)) {
            return false; // Handles EOF cleanly without looping indefinitely.
        }

        const std::string cleaned = trimInput(line);
        if (cleaned.empty()) {
            std::cout << "Invalid numeric input. Please enter a whole number.\n";
            continue;
        }

        int parsedValue = 0;
        const char* begin = cleaned.data();
        const char* end = cleaned.data() + cleaned.size();
        const auto [ptr, ec] = std::from_chars(begin, end, parsedValue);

        if (ec == std::errc{} && ptr == end) {
            outValue = parsedValue;
            return true;
        }

        std::cout << "Invalid numeric input. Please enter a whole number.\n";
    }
}

bool readLine(const std::string& prompt, std::string& outLine) {
    std::cout << prompt;
    return static_cast<bool>(std::getline(std::cin, outLine));
}

void printRecord(const GameRecord& game) {
    std::cout << "[ID: " << game.id << "] "
              << game.title << " (" << game.releaseYear << ") - "
              << game.platform << " | Hours: " << game.hoursPlayed << '\n';
}

} // namespace

int main() {
    GameCollection collection;
    bool running = true;

    while (running) {
        displayMenu();

        int choice = -1;
        if (!readInt("Select an option: ", choice)) {
            break;
        }

        std::string error;
        switch (choice) {
            case 1: {
                std::string title;
                std::string platform;
                int year = 0;
                int hours = 0;
                if (!readLine("Enter title: ", title) ||
                    !readLine("Enter platform: ", platform) ||
                    !readInt("Enter release year: ", year) ||
                    !readInt("Enter hours played: ", hours)) {
                    running = false;
                    break;
                }
                if (collection.addGame(title, platform, year, hours, error)) {
                    std::cout << "Game added successfully.\n";
                } else {
                    std::cout << "Error: " << error << '\n';
                }
                break;
            }
            case 2: {
                const auto& games = collection.getAllGames();
                if (games.empty()) {
                    std::cout << "No games in collection.\n";
                } else {
                    for (const auto& game : games) {
                        printRecord(game);
                    }
                }
                break;
            }
            case 3: {
                std::string query;
                if (!readLine("Enter title or platform keyword: ", query)) {
                    running = false;
                    break;
                }
                const auto matches = collection.searchGames(query);
                const auto& games = collection.getAllGames();
                if (matches.empty()) {
                    std::cout << "No matching games found.\n";
                } else {
                    for (std::size_t idx : matches) {
                        printRecord(games[idx]);
                    }
                }
                break;
            }
            case 4: {
                int id = 0;
                if (!readInt("Enter ID to update: ", id)) {
                    running = false;
                    break;
                }
                // Check ID existence up front so users are not prompted for four fields
                // when the target record does not exist (matches Figure 1 LookupRecord).
                if (!collection.containsId(id)) {
                    std::cout << "Error: No game record found with ID " << id << ".\n";
                    break;
                }
                std::string title;
                std::string platform;
                int year = 0;
                int hours = 0;
                if (!readLine("Enter new title: ", title) ||
                    !readLine("Enter new platform: ", platform) ||
                    !readInt("Enter new release year: ", year) ||
                    !readInt("Enter new hours played: ", hours)) {
                    running = false;
                    break;
                }
                if (collection.updateGame(id, title, platform, year, hours, error)) {
                    std::cout << "Game updated successfully.\n";
                } else {
                    std::cout << "Error: " << error << '\n';
                }
                break;
            }
            case 5: {
                int id = 0;
                if (!readInt("Enter ID to remove: ", id)) {
                    running = false;
                    break;
                }
                if (collection.removeGame(id, error)) {
                    std::cout << "Game removed successfully.\n";
                } else {
                    std::cout << "Error: " << error << '\n';
                }
                break;
            }
            case 0:
                running = false;
                break;
            default:
                // Explicit fallback handles unexpected integer choices defensively.
                std::cout << "Unknown option. Please choose a number from 0 to 5.\n";
                break;
        }
    }

    return 0;
}