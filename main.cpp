#include "Student.h"
#include "HistoryLog.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cctype>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
constexpr const char* DATA_FILE = "students.txt";
std::vector<Student> students;
HistoryLog history;

std::string timestamp() {
    const auto now = std::chrono::system_clock::now();
    const std::time_t timeNow = std::chrono::system_clock::to_time_t(now);
    std::tm localTime{};
#ifdef _WIN32
    localtime_s(&localTime, &timeNow);
#else
    localtime_r(&timeNow, &localTime);
#endif
    std::ostringstream output;
    output << std::put_time(&localTime, "%Y-%m-%d %H:%M:%S");
    return output.str();
}

void logAction(const std::string& action) {
    history.add("[" + timestamp() + "] " + action);
}

bool validName(const std::string& name) {
    bool hasLetter = false;
    for (unsigned char ch : name) {
        if (std::isalpha(ch)) {
            hasLetter = true;
        } else if (!std::isspace(ch) && ch != '-' && ch != '\'') {
            return false;
        }
    }
    return hasLetter;
}

std::string readLine(const std::string& prompt) {
    std::cout << prompt;
    std::string value;
    std::getline(std::cin, value);
    return value;
}

int readInt(const std::string& prompt) {
    while (true) {
        const std::string input = readLine(prompt);
        std::istringstream stream(input);
        int value{};
        char extra{};
        if (stream >> value && !(stream >> extra)) {
            return value;
        }
        std::cout << "Please enter a valid whole number.\n";
    }
}

double readDouble(const std::string& prompt) {
    while (true) {
        const std::string input = readLine(prompt);
        std::istringstream stream(input);
        double value{};
        char extra{};
        if (stream >> value && !(stream >> extra) && std::isfinite(value)) {
            return value;
        }
        std::cout << "Please enter a valid number.\n";
    }
}

bool rollExists(int roll, std::size_t exceptIndex = static_cast<std::size_t>(-1)) {
    for (std::size_t i = 0; i < students.size(); ++i) {
        if (i != exceptIndex && students[i].getRoll() == roll) {
            return true;
        }
    }
    return false;
}

std::string lowerCopy(std::string text) {
    std::transform(text.begin(), text.end(), text.begin(),
        [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
    return text;
}

void saveToFile(const std::string& path) {
    try {
        std::ofstream file;
        file.exceptions(std::ios::failbit | std::ios::badbit);
        file.open(path, std::ios::out | std::ios::trunc);

        for (const Student& student : students) {
            file << student.getName() << ','
                 << student.getRoll() << ','
                 << std::setprecision(12) << student.getMarks() << '\n';
        }
        file.close();
    } catch (const std::ios_base::failure& error) {
        std::cerr << "Friendly save error: Could not write '" << path
                  << "'. Check the folder and file permissions. Details: "
                  << error.what() << '\n';
    }
}

void loadFromFile(const std::string& path) {
    try {
        std::ifstream file;
        file.open(path);
        if (!file.is_open()) {
            std::ofstream createFile;
            createFile.exceptions(std::ios::failbit | std::ios::badbit);
            createFile.open(path);
            std::cout << "No existing database found. Created " << path << ".\n";
            return;
        }
        file.exceptions(std::ios::badbit);

        std::string line;
        std::size_t lineNumber = 0;
        while (std::getline(file, line)) {
            ++lineNumber;
            if (line.empty()) continue;

            std::stringstream parser(line);
            std::string name, rollText, marksText, extra;
            if (!std::getline(parser, name, ',') ||
                !std::getline(parser, rollText, ',') ||
                !std::getline(parser, marksText, ',') ||
                std::getline(parser, extra, ',')) {
                std::cerr << "Skipping malformed record at line "
                          << lineNumber << ".\n";
                continue;
            }

            try {
                std::size_t rollChars = 0, markChars = 0;
                int roll = std::stoi(rollText, &rollChars);
                double marks = std::stod(marksText, &markChars);

                if (rollChars != rollText.size() ||
                    markChars != marksText.size() ||
                    !validName(name) || roll <= 0 ||
                    marks < 0.0 || marks > 100.0 || rollExists(roll)) {
                    throw std::invalid_argument("Invalid or duplicate record");
                }
                students.emplace_back(name, roll, marks);
            } catch (const std::exception&) {
                std::cerr << "Skipping invalid record at line "
                          << lineNumber << ".\n";
            }
        }
        std::cout << students.size() << " record(s) loaded.\n";
    } catch (const std::ios_base::failure& error) {
        std::cerr << "Friendly load error while reading '" << path
                  << "'. Check the file and its permissions. Details: "
                  << error.what() << '\n';
    }
}

void displayStudents(const std::vector<Student>& records) {
    if (records.empty()) {
        std::cout << "No student records available.\n";
        return;
    }

    std::cout << "\n" << std::left << std::setw(24) << "Name"
              << std::setw(12) << "Roll" << "Marks\n";
    std::cout << std::string(46, '-') << '\n';
    for (const Student& student : records) {
        std::cout << std::left << std::setw(24) << student.getName()
                  << std::setw(12) << student.getRoll()
                  << std::fixed << std::setprecision(2)
                  << student.getMarks() << '\n';
    }
}

void addStudent() {
    const std::string name = readLine("Enter student name: ");
    if (!validName(name)) {
        std::cout << "Invalid name. Use letters, spaces, hyphens or apostrophes.\n";
        return;
    }

    const int roll = readInt("Enter roll number: ");
    if (roll <= 0 || rollExists(roll)) {
        std::cout << "Roll number must be positive and unique.\n";
        return;
    }

    const double marks = readDouble("Enter marks (0-100): ");
    if (marks < 0.0 || marks > 100.0) {
        std::cout << "Marks must be between 0 and 100.\n";
        return;
    }

    students.emplace_back(name, roll, marks);
    logAction("Added student '" + name + "' (roll " + std::to_string(roll) + ")");
    saveToFile(DATA_FILE);
    std::cout << "Student added.\n";
}

void editStudent() {
    const int roll = readInt("Enter roll number to edit: ");
    auto it = std::find_if(students.begin(), students.end(),
        [roll](const Student& s) { return s.getRoll() == roll; });

    if (it == students.end()) {
        std::cout << "Student not found.\n";
        return;
    }

    const std::string name = readLine("Enter new name: ");
    if (!validName(name)) {
        std::cout << "Invalid name. Edit cancelled.\n";
        return;
    }

    const double marks = readDouble("Enter new marks (0-100): ");
    if (marks < 0.0 || marks > 100.0) {
        std::cout << "Invalid marks. Edit cancelled.\n";
        return;
    }

    it->setName(name);
    it->setMarks(marks);
    logAction("Edited student with roll " + std::to_string(roll));
    saveToFile(DATA_FILE);
    std::cout << "Student updated.\n";
}

void deleteStudent() {
    const int roll = readInt("Enter roll number to delete: ");
    auto it = std::find_if(students.begin(), students.end(),
        [roll](const Student& s) { return s.getRoll() == roll; });

    if (it == students.end()) {
        std::cout << "Student not found.\n";
        return;
    }

    const std::string name = it->getName();
    students.erase(it);
    logAction("Deleted student '" + name + "' (roll " + std::to_string(roll) + ")");
    saveToFile(DATA_FILE);
    std::cout << "Student deleted.\n";
}

void showTopScorer() {
    if (students.empty()) {
        std::cout << "No records available.\n";
        return;
    }
    const auto it = std::max_element(students.begin(), students.end(),
        [](const Student& a, const Student& b) {
            return a.getMarks() < b.getMarks();
        });
    std::cout << "Top scorer: " << it->getName()
              << " | Roll: " << it->getRoll()
              << " | Marks: " << it->getMarks() << '\n';
}

void searchByName() {
    const std::string query = lowerCopy(readLine("Enter full or partial name: "));
    if (query.empty()) {
        std::cout << "Search text cannot be empty.\n";
        return;
    }

    auto it = std::find_if(students.begin(), students.end(),
        [&query](const Student& student) {
            return lowerCopy(student.getName()).find(query) != std::string::npos;
        });

    if (it == students.end()) {
        std::cout << "No matching student found.\n";
    } else {
        std::vector<Student> result{*it};
        displayStudents(result);
    }
}

void sortByMarksDescending() {
    std::sort(students.begin(), students.end(),
        [](const Student& a, const Student& b) {
            return a.getMarks() > b.getMarks();
        });
    saveToFile(DATA_FILE);
    std::cout << "Students sorted by marks (highest first) and saved.\n";
    displayStudents(students);
}

// Binary search for an exact mark in a vector sorted in DESCENDING order.
// Base case: low > high means the search interval is empty.
// Recursive case: compare the middle mark, then search only the possible half.
int recursiveBinarySearch(const std::vector<Student>& data, double target,
                          int low, int high) {
    if (low > high) return -1;

    const int mid = low + (high - low) / 2;
    const double middleMarks = data[static_cast<std::size_t>(mid)].getMarks();

    if (std::abs(middleMarks - target) < 1e-9) return mid;
    if (middleMarks > target) {
        return recursiveBinarySearch(data, target, mid + 1, high);
    }
    return recursiveBinarySearch(data, target, low, mid - 1);
}

int linearSearchByMarks(const std::vector<Student>& data, double target) {
    const auto it = std::find_if(data.begin(), data.end(),
        [target](const Student& s) {
            return std::abs(s.getMarks() - target) < 1e-9;
        });
    return it == data.end() ? -1 : static_cast<int>(it - data.begin());
}

double recursiveMarksSum(const std::vector<Student>& data, std::size_t index = 0) {
    // Base case: all records have been visited, so the remaining sum is zero.
    if (index >= data.size()) return 0.0;
    // Recursive case: add this student's marks to the sum of the remaining records.
    return data[index].getMarks() + recursiveMarksSum(data, index + 1);
}

void recursiveAverageDemo() {
    if (students.empty()) {
        std::cout << "No records available for an average.\n";
        return;
    }
    const double total = recursiveMarksSum(students);
    const double average = total / static_cast<double>(students.size());
    std::cout << "Average marks (recursive sum): "
              << std::fixed << std::setprecision(2) << average << '\n';
}

void binarySearchDemo() {
    if (students.empty()) {
        std::cout << "No records available.\n";
        return;
    }

    // Sorting is required: binary search discards half the search interval
    // based on whether the middle value is above or below the target.
    std::vector<Student> sorted = students;
    std::sort(sorted.begin(), sorted.end(),
        [](const Student& a, const Student& b) {
            return a.getMarks() > b.getMarks();
        });

    const double target = readDouble("Enter exact marks to find (0-100): ");
    if (target < 0.0 || target > 100.0) {
        std::cout << "Marks must be between 0 and 100.\n";
        return;
    }

    const int binaryResult = recursiveBinarySearch(
        sorted, target, 0, static_cast<int>(sorted.size()) - 1);
    const int linearResult = linearSearchByMarks(sorted, target);

    std::cout << "Recursive binary search: "
              << (binaryResult >= 0 ? "FOUND" : "NOT FOUND") << '\n';
    std::cout << "Linear search (find_if): "
              << (linearResult >= 0 ? "FOUND" : "NOT FOUND") << '\n';

    if ((binaryResult >= 0) == (linearResult >= 0)) {
        std::cout << "Correctness check: PASS (both searches agree).\n";
    } else {
        std::cout << "Correctness check: FAIL (results differ).\n";
    }

    if (binaryResult >= 0) {
        const Student& match = sorted[static_cast<std::size_t>(binaryResult)];
        std::cout << "Matched student: " << match.getName()
                  << " | Roll: " << match.getRoll()
                  << " | Marks: " << match.getMarks() << '\n';
    }
}

void benchmarkSearches() {
    std::vector<Student> sample;
    sample.reserve(100);
    for (int i = 0; i < 100; ++i) {
        sample.emplace_back("DemoStudent" + std::to_string(i + 1),
                            i + 1, static_cast<double>((i * 37) % 101));
    }
    std::sort(sample.begin(), sample.end(),
        [](const Student& a, const Student& b) {
            return a.getMarks() > b.getMarks();
        });

    constexpr int repetitions = 20000;
    volatile int resultSink = 0;

    const auto binaryStart = std::chrono::steady_clock::now();
    for (int i = 0; i < repetitions; ++i) {
        resultSink = resultSink + recursiveBinarySearch(
            sample, 73.0, 0, static_cast<int>(sample.size()) - 1);
    }
    const auto binaryEnd = std::chrono::steady_clock::now();

    const auto linearStart = std::chrono::steady_clock::now();
    for (int i = 0; i < repetitions; ++i) {
        resultSink = resultSink + linearSearchByMarks(sample, 73.0);
    }
    const auto linearEnd = std::chrono::steady_clock::now();

    const auto binaryNs = std::chrono::duration_cast<std::chrono::nanoseconds>(
        binaryEnd - binaryStart).count();
    const auto linearNs = std::chrono::duration_cast<std::chrono::nanoseconds>(
        linearEnd - linearStart).count();

    std::cout << "Benchmark dataset: 100 students; repetitions: "
              << repetitions << '\n';
    std::cout << "Recursive binary search: " << binaryNs
              << " ns total (" << binaryNs / repetitions << " ns/search)\n";
    std::cout << "Linear search: " << linearNs
              << " ns total (" << linearNs / repetitions << " ns/search)\n";
    std::cout << "Note: timings vary by machine and compiler optimization. "
                 "The benchmark is illustrative, not a universal performance proof.\n";
    (void)resultSink;
}

void showMenu() {
    std::cout << "\n========== AlgoCore Student Toolkit ==========\n"
              << "1. Add Student\n"
              << "2. Display All Students\n"
              << "3. Show Top Scorer\n"
              << "4. Search Student by Name\n"
              << "5. Sort Students by Marks (descending)\n"
              << "6. Edit Student\n"
              << "7. Delete Student\n"
              << "8. Show Action History\n"
              << "9. Recursive Binary Search by Marks\n"
              << "10. Recursive Average of Marks\n"
              << "11. Benchmark Binary vs Linear Search\n"
              << "12. Exit\n";
}
} // namespace

int main() {
    loadFromFile(DATA_FILE);

    while (true) {
        showMenu();
        const int choice = readInt("Enter your choice: ");

        switch (choice) {
        case 1: addStudent(); break;
        case 2: displayStudents(students); break;
        case 3: showTopScorer(); break;
        case 4: searchByName(); break;
        case 5: sortByMarksDescending(); break;
        case 6: editStudent(); break;
        case 7: deleteStudent(); break;
        case 8: history.display(); break;
        case 9: binarySearchDemo(); break;
        case 10: recursiveAverageDemo(); break;
        case 11: benchmarkSearches(); break;
        case 12:
            saveToFile(DATA_FILE);
            std::cout << "Records saved. Goodbye!\n";
            return 0;
        default:
            std::cout << "Invalid choice. Select 1-12.\n";
        }
    }
}
