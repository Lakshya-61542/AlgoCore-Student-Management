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
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>
#include <utility>

namespace {
constexpr const char* DATA_FILE = "students.txt";
std::vector<Student> students;
HistoryLog history;

struct ClassReport {
    double average = 0.0;
    const Student* highest = nullptr;
    const Student* lowest = nullptr;
    int gradeA = 0;
    int gradeB = 0;
    int gradeC = 0;
    int gradeD = 0;
};

// Returns the current local date and time in a readable format.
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

// Adds a timestamped action to the in-memory history list.
void logAction(const std::string& action) {
    history.add("[" + timestamp() + "] " + action);
}

// Validates names using letters, spaces, hyphens and apostrophes.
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

// Reads one complete line from standard input.
std::string readLine(const std::string& prompt) {
    std::cout << prompt;
    std::string value;
    std::getline(std::cin, value);
    return value;
}

// Reads an integer and repeats until the input is valid.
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

// Reads a finite floating-point number and repeats on invalid input.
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

// Checks whether a roll number is already present, optionally ignoring one index.
bool rollExists(const std::vector<Student>& records, int roll,
                std::size_t exceptIndex = std::numeric_limits<std::size_t>::max()) {
    for (std::size_t i = 0; i < records.size(); ++i) {
        if (i != exceptIndex && records[i].getRoll() == roll) {
            return true;
        }
    }
    return false;
}

// Converts text to lowercase for case-insensitive searching.
std::string lowerCopy(std::string text) {
    std::transform(text.begin(), text.end(), text.begin(),
        [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
    return text;
}

// Converts a CSV row with exactly three fields into a validated Student.
bool parseStudentCsvRow(const std::string& line, Student& student) {
    std::string cleanedLine = line;
    if (!cleanedLine.empty() && cleanedLine.back() == '\r') cleanedLine.pop_back();
    std::stringstream parser(cleanedLine);
    std::string name;
    std::string rollText;
    std::string marksText;
    std::string extra;

    if (!std::getline(parser, name, ',') ||
        !std::getline(parser, rollText, ',') ||
        !std::getline(parser, marksText) ||
        std::getline(parser, extra, ',')) {
        return false;
    }

    auto trim = [](std::string& value) {
        const std::size_t first = value.find_first_not_of(" \t");
        if (first == std::string::npos) {
            value.clear();
            return;
        }
        const std::size_t last = value.find_last_not_of(" \t\r");
        value = value.substr(first, last - first + 1);
    };
    trim(name);
    trim(rollText);
    trim(marksText);

    try {
        std::size_t rollChars = 0;
        std::size_t marksChars = 0;
        const int roll = std::stoi(rollText, &rollChars);
        const double marks = std::stod(marksText, &marksChars);
        if (rollChars != rollText.size() || marksChars != marksText.size() ||
            !validName(name) || roll <= 0 || !std::isfinite(marks) ||
            marks < 0.0 || marks > 100.0) {
            return false;
        }
        student = Student(name, roll, marks);
        return true;
    } catch (const std::exception&) {
        return false;
    }
}

// Saves all student records to the specified comma-separated data file.
void saveToFile(const std::string& path) {
    try {
        std::ofstream file;
        file.exceptions(std::ios::failbit | std::ios::badbit);
        file.open(path, std::ios::out | std::ios::trunc);
        for (const Student& student : students) {
            file << student.getName() << ',' << student.getRoll() << ','
                 << std::setprecision(12) << student.getMarks() << '\n';
        }
        file.close();
    } catch (const std::ios_base::failure& error) {
        std::cerr << "Save error: Could not write '" << path
                  << "'. Check the folder and file permissions. Details: "
                  << error.what() << '\n';
    }
}

// Loads existing student records and skips malformed, invalid or duplicate rows.
void loadFromFile(const std::string& path) {
    try {
        std::ifstream file(path);
        if (!file.is_open()) {
            std::ofstream createFile;
            createFile.exceptions(std::ios::failbit | std::ios::badbit);
            createFile.open(path);
            std::cout << "No existing database found. Created " << path << ".\n";
            return;
        }
        std::string line;
        std::size_t lineNumber = 0;
        while (std::getline(file, line)) {
            ++lineNumber;
            if (line.empty()) continue;
            if (lineNumber == 1 && lowerCopy(line) == "name,roll,marks") continue;
            Student parsed("Placeholder", 1, 0.0);
            if (!parseStudentCsvRow(line, parsed) || rollExists(students, parsed.getRoll())) {
                std::cerr << "Skipping invalid database row " << lineNumber << ".\n";
                continue;
            }
            students.push_back(parsed);
        }
        if (file.bad()) {
            throw std::ios_base::failure("Read failure");
        }
        std::cout << students.size() << " record(s) loaded.\n";
    } catch (const std::ios_base::failure& error) {
        std::cerr << "Load error for '" << path
                  << "'. Check the file and its permissions. Details: "
                  << error.what() << '\n';
    }
}

// Imports valid student rows from a CSV file and reports successful and skipped counts.
void importFromCSV(const std::string& path) {
    std::size_t imported = 0;
    std::size_t skipped = 0;
    try {
        std::ifstream file;
        file.exceptions(std::ios::badbit);
        file.open(path);
        if (!file.is_open()) {
            std::cerr << "Import error: Could not open '" << path
                      << "'. Check that the file exists and is readable.\n";
            return;
        }

        std::string line;
        std::size_t lineNumber = 0;
        while (std::getline(file, line)) {
            ++lineNumber;
            if (line.empty()) {
                ++skipped;
                continue;
            }
            if (lineNumber == 1 && lowerCopy(line) == "name,roll,marks") {
                continue;
            }

            Student parsed("Placeholder", 1, 0.0);
            if (!parseStudentCsvRow(line, parsed) || rollExists(students, parsed.getRoll())) {
                ++skipped;
                std::cout << "Skipped invalid/duplicate CSV row " << lineNumber << ".\n";
                continue;
            }
            students.push_back(parsed);
            ++imported;
            logAction("Imported student '" + parsed.getName() +
                      "' (roll " + std::to_string(parsed.getRoll()) + ") from CSV");
        }
        if (file.bad()) {
            throw std::ios_base::failure("Read failure");
        }
        saveToFile(DATA_FILE);
        std::cout << "\nCSV import complete. Imported: " << imported
                  << " | Skipped: " << skipped << '\n';
    } catch (const std::ios_base::failure& error) {
        std::cerr << "Import error while reading '" << path
                  << "'. Details: " << error.what() << '\n';
    }
}

// Displays student records in a formatted table.
void displayStudents(const std::vector<Student>& records) {
    if (records.empty()) {
        std::cout << "No student records available.\n";
        return;
    }
    std::cout << '\n' << std::left << std::setw(24) << "Name"
              << std::setw(12) << "Roll" << "Marks\n";
    std::cout << std::string(46, '-') << '\n';
    for (const Student& student : records) {
        std::cout << std::left << std::setw(24) << student.getName()
                  << std::setw(12) << student.getRoll()
                  << std::fixed << std::setprecision(2)
                  << student.getMarks() << '\n';
    }
}

// Adds a validated student, records the action and saves the database.
void addStudent() {
    const std::string name = readLine("Enter student name: ");
    if (!validName(name)) {
        std::cout << "Invalid name. Use letters, spaces, hyphens or apostrophes.\n";
        return;
    }
    const int roll = readInt("Enter roll number: ");
    if (roll <= 0 || rollExists(students, roll)) {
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

// Finds a student by roll number, updates the name and marks, and saves the change.
void editStudent() {
    const int roll = readInt("Enter roll number to edit: ");
    auto it = std::find_if(students.begin(), students.end(),
        [roll](const Student& student) { return student.getRoll() == roll; });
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

// Deletes a student selected by roll number and saves the updated database.
void deleteStudent() {
    const int roll = readInt("Enter roll number to delete: ");
    auto it = std::find_if(students.begin(), students.end(),
        [roll](const Student& student) { return student.getRoll() == roll; });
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

// Displays the student with the highest marks.
void showTopScorer() {
    if (students.empty()) {
        std::cout << "No records available.\n";
        return;
    }
    const auto it = std::max_element(students.begin(), students.end(),
        [](const Student& first, const Student& second) {
            return first.getMarks() < second.getMarks();
        });
    std::cout << "Top scorer: " << it->getName() << " | Roll: " << it->getRoll()
              << " | Marks: " << it->getMarks() << '\n';
}

// Searches for a full or partial student name without case sensitivity.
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
        displayStudents(std::vector<Student>{*it});
    }
}

// Sorts all students by marks in descending order and persists the new order.
void sortByMarksDescending() {
    std::sort(students.begin(), students.end(),
        [](const Student& first, const Student& second) {
            return first.getMarks() > second.getMarks();
        });
    saveToFile(DATA_FILE);
    std::cout << "Students sorted by marks (highest first) and saved.\n";
    displayStudents(students);
}

// Performs recursive binary search on records sorted by marks descending.
int recursiveBinarySearch(const std::vector<Student>& data, double target,
                          int low, int high) {
    if (low > high) return -1; // Base case: no candidates remain.
    const int middle = low + (high - low) / 2;
    const double middleMarks = data[static_cast<std::size_t>(middle)].getMarks();
    if (std::abs(middleMarks - target) < 1e-9) return middle;
    // Recursive case: discard the half that cannot contain the target.
    if (middleMarks > target) return recursiveBinarySearch(data, target, middle + 1, high);
    return recursiveBinarySearch(data, target, low, middle - 1);
}

// Finds an exact marks value with a linear search and returns its index or -1.
int linearSearchByMarks(const std::vector<Student>& data, double target) {
    const auto it = std::find_if(data.begin(), data.end(),
        [target](const Student& student) {
            return std::abs(student.getMarks() - target) < 1e-9;
        });
    return it == data.end() ? -1 : static_cast<int>(it - data.begin());
}

// Calculates the total marks recursively; the empty suffix contributes zero.
double recursiveMarksSum(const std::vector<Student>& data, std::size_t index = 0) {
    if (index >= data.size()) return 0.0; // Base case: all students were visited.
    return data[index].getMarks() + recursiveMarksSum(data, index + 1); // Recursive case.
}

// Displays the average marks using the recursive sum function.
void recursiveAverageDemo() {
    if (students.empty()) {
        std::cout << "No records available for an average.\n";
        return;
    }
    const double average = recursiveMarksSum(students) / static_cast<double>(students.size());
    std::cout << "Average marks (recursive sum): " << std::fixed
              << std::setprecision(2) << average << '\n';
}

// Runs recursive binary search and compares whether linear search finds the same target.
void binarySearchDemo() {
    if (students.empty()) {
        std::cout << "No records available.\n";
        return;
    }
    std::vector<Student> sorted = students;
    std::sort(sorted.begin(), sorted.end(),
        [](const Student& first, const Student& second) {
            return first.getMarks() > second.getMarks();
        });
    const double target = readDouble("Enter exact marks to find (0-100): ");
    if (target < 0.0 || target > 100.0) {
        std::cout << "Marks must be between 0 and 100.\n";
        return;
    }
    const int binaryResult = recursiveBinarySearch(sorted, target, 0,
        static_cast<int>(sorted.size()) - 1);
    const int linearResult = linearSearchByMarks(sorted, target);
    std::cout << "Recursive binary search: " << (binaryResult >= 0 ? "FOUND" : "NOT FOUND") << '\n'
              << "Linear search (find_if): " << (linearResult >= 0 ? "FOUND" : "NOT FOUND") << '\n'
              << "Correctness check: "
              << (((binaryResult >= 0) == (linearResult >= 0)) ? "PASS" : "FAIL") << '\n';
    if (binaryResult >= 0) {
        const Student& match = sorted[static_cast<std::size_t>(binaryResult)];
        std::cout << "Matched student: " << match.getName() << " | Roll: "
                  << match.getRoll() << " | Marks: " << match.getMarks() << '\n';
    }
}

// Benchmarks binary and linear search using a generated 100-student dataset.
void benchmarkSearches() {
    std::vector<Student> sample;
    sample.reserve(100);
    for (int i = 0; i < 100; ++i) {
        sample.emplace_back("DemoStudent" + std::to_string(i + 1), i + 1,
                            static_cast<double>((i * 37) % 101));
    }
    std::sort(sample.begin(), sample.end(),
        [](const Student& first, const Student& second) {
            return first.getMarks() > second.getMarks();
        });
    constexpr int repetitions = 20000;
    volatile int resultSink = 0;
    const auto binaryStart = std::chrono::steady_clock::now();
    for (int i = 0; i < repetitions; ++i) {
        resultSink = resultSink + recursiveBinarySearch(sample, 73.0, 0,
            static_cast<int>(sample.size()) - 1);
    }
    const auto binaryEnd = std::chrono::steady_clock::now();
    const auto linearStart = std::chrono::steady_clock::now();
    for (int i = 0; i < repetitions; ++i) {
        resultSink = resultSink + linearSearchByMarks(sample, 73.0);
    }
    const auto linearEnd = std::chrono::steady_clock::now();
    const auto binaryNs = std::chrono::duration_cast<std::chrono::nanoseconds>(binaryEnd - binaryStart).count();
    const auto linearNs = std::chrono::duration_cast<std::chrono::nanoseconds>(linearEnd - linearStart).count();
    std::cout << "Benchmark dataset: 100 students; repetitions: " << repetitions << '\n'
              << "Recursive binary search: " << binaryNs << " ns total ("
              << binaryNs / repetitions << " ns/search)\n"
              << "Linear search: " << linearNs << " ns total ("
              << linearNs / repetitions << " ns/search)\n"
              << "Timings vary by machine and compiler settings.\n";
    (void)resultSink;
}

// Assigns a grade using the documented AlgoCore thresholds: A 90+, B 80+, C 70+, otherwise D.
char gradeForMarks(double marks) {
    if (marks >= 90.0) return 'A';
    if (marks >= 80.0) return 'B';
    if (marks >= 70.0) return 'C';
    return 'D';
}

// Calculates average, highest/lowest scorers and grade counts for a set of records.
ClassReport calculateReport(const std::vector<Student>& records) {
    ClassReport report;
    if (records.empty()) return report;
    double total = 0.0;
    report.highest = &records.front();
    report.lowest = &records.front();
    for (const Student& student : records) {
        total += student.getMarks();
        if (student.getMarks() > report.highest->getMarks()) report.highest = &student;
        if (student.getMarks() < report.lowest->getMarks()) report.lowest = &student;
        switch (gradeForMarks(student.getMarks())) {
        case 'A': ++report.gradeA; break;
        case 'B': ++report.gradeB; break;
        case 'C': ++report.gradeC; break;
        default: ++report.gradeD; break;
        }
    }
    report.average = total / static_cast<double>(records.size());
    return report;
}

// Prints a class summary report with average, highest/lowest scorers and grade distribution.
void generateReport() {
    if (students.empty()) {
        std::cout << "Cannot generate a report: no student records are available.\n";
        return;
    }
    const ClassReport report = calculateReport(students);
    std::cout << "\n================ CLASS PERFORMANCE REPORT ================\n"
              << "Total students : " << students.size() << '\n'
              << "Class average  : " << std::fixed << std::setprecision(2) << report.average << '\n'
              << "Highest scorer : " << report.highest->getName() << " ("
              << report.highest->getMarks() << ")\n"
              << "Lowest scorer  : " << report.lowest->getName() << " ("
              << report.lowest->getMarks() << ")\n"
              << "-----------------------------------------------------------\n"
              << "Grade distribution (A: 90-100, B: 80-89.99, C: 70-79.99, D: below 70)\n"
              << "A: " << report.gradeA << "\nB: " << report.gradeB
              << "\nC: " << report.gradeC << "\nD: " << report.gradeD << '\n'
              << "===========================================================\n";
}

// Tests recursive binary search against known present and absent values.
bool testBinarySearch() {
    const std::vector<Student> sample{
        Student("Asha", 1, 95.0), Student("Bala", 2, 80.0), Student("Chetan", 3, 65.0)};
    return recursiveBinarySearch(sample, 80.0, 0, 2) == 1 &&
           recursiveBinarySearch(sample, 100.0, 0, 2) == -1;
}

// Tests descending sorting against the expected order.
bool testSort() {
    std::vector<Student> sample{
        Student("Asha", 1, 60.0), Student("Bala", 2, 95.0), Student("Chetan", 3, 80.0)};
    std::sort(sample.begin(), sample.end(),
        [](const Student& first, const Student& second) {
            return first.getMarks() > second.getMarks();
        });
    return sample[0].getMarks() == 95.0 && sample[1].getMarks() == 80.0 &&
           sample[2].getMarks() == 60.0;
}

// Tests recursive sum and average calculations with a known three-record dataset.
bool testRecursiveAverage() {
    const std::vector<Student> sample{
        Student("Asha", 1, 60.0), Student("Bala", 2, 90.0), Student("Chetan", 3, 75.0)};
    const double average = recursiveMarksSum(sample) / static_cast<double>(sample.size());
    return std::abs(average - 75.0) < 1e-9;
}

// Tests CSV parsing for one valid row and rejects malformed or out-of-range rows.
bool testCsvParser() {
    Student parsed("Temp", 999, 0.0);
    return parseStudentCsvRow("Asha,12,88.5", parsed) &&
           parsed.getName() == "Asha" && parsed.getRoll() == 12 &&
           std::abs(parsed.getMarks() - 88.5) < 1e-9 &&
           !parseStudentCsvRow("BadRow,abc,88", parsed) &&
           !parseStudentCsvRow("TooHigh,13,120", parsed);
}

// Tests class report calculations and the A/B/C/D grade distribution.
bool testClassReport() {
    const std::vector<Student> sample{
        Student("Asha", 1, 95.0), Student("Bala", 2, 85.0),
        Student("Chetan", 3, 75.0), Student("Diya", 4, 55.0)};
    const ClassReport report = calculateReport(sample);
    return std::abs(report.average - 77.5) < 1e-9 &&
           report.highest->getRoll() == 1 && report.lowest->getRoll() == 4 &&
           report.gradeA == 1 && report.gradeB == 1 &&
           report.gradeC == 1 && report.gradeD == 1;
}

// Runs all standalone checks and returns zero only when every test passes.
int runTests() {
    const std::vector<std::pair<std::string, bool>> results{
        {"testBinarySearch", testBinarySearch()},
        {"testSort", testSort()},
        {"testRecursiveAverage", testRecursiveAverage()},
        {"testCsvParser", testCsvParser()},
        {"testClassReport", testClassReport()}
    };
    int failures = 0;
    std::cout << "\n========== AlgoCore Automated Tests ==========\n";
    for (const auto& result : results) {
        std::cout << result.first << ": " << (result.second ? "PASS" : "FAIL") << '\n';
        if (!result.second) ++failures;
    }
    std::cout << "----------------------------------------------\n"
              << "Passed: " << results.size() - static_cast<std::size_t>(failures)
              << " | Failed: " << failures << '\n';
    return failures == 0 ? 0 : 1;
}

// Displays the complete application menu, including Week 4 import and reporting features.
void showMenu() {
    std::cout << "\n================ AlgoCore Student Toolkit ================\n"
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
              << "12. Import Students from CSV\n"
              << "13. Generate Class Report\n"
              << "14. Exit\n";
}
} // namespace

// Starts the program, handles --test mode, loads records and dispatches menu actions.
int main(int argc, char* argv[]) {
    if (argc == 2 && std::string(argv[1]) == "--test") {
        return runTests();
    }
    if (argc > 1) {
        std::cerr << "Usage: " << argv[0] << " [--test]\n";
        return 2;
    }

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
        case 12: {
            const std::string path = readLine("Enter CSV path (e.g. import.csv): ");
            if (!path.empty()) importFromCSV(path);
            else std::cout << "CSV path cannot be empty.\n";
            break;
        }
        case 13: generateReport(); break;
        case 14:
            saveToFile(DATA_FILE);
            std::cout << "Records saved. Goodbye!\n";
            return 0;
        default:
            std::cout << "Invalid choice. Select 1-14.\n";
        }
    }
}
