# AlgoCore — Student Record Management System

AlgoCore is a menu-driven C++17 student record manager developed as the SkillMe C++ / DSA internship project. It combines object-oriented programming, file persistence, STL algorithms, a linked-list action history, recursive algorithms, CSV bulk import, class reporting and a small automated test suite.

## Features

### Student management
- Add, display, search, edit and delete student records.
- Validate names, positive unique roll numbers and marks from 0 to 100.
- Show the top scorer and sort students by marks in descending order.
- Save and reload records automatically using `students.txt`.

### CSV bulk import
- Select menu option **12** and enter a CSV file path.
- Expected columns: `name,roll,marks` (a header row is optional).
- Valid records are imported; malformed rows, invalid names, out-of-range marks and duplicate roll numbers are skipped.
- The program reports imported and skipped row counts and saves successful imports to `students.txt`.
- Names may contain letters, spaces, hyphens and apostrophes; commas are not allowed in names because this project uses a simple three-column CSV format.

Example `import.csv`:

```csv
name,roll,marks
Aarav,201,91.5
Diya,202,84
Kabir,203,76.5
Meera,204,62
Invalid Row,abc,80
Out Of Range,205,120
```

### Class performance report
- Select menu option **13** to display the number of students, class average, highest scorer, lowest scorer and grade distribution.
- Grade bands: **A = 90–100**, **B = 80–89.99**, **C = 70–79.99**, **D = below 70**.
- The average is the arithmetic mean of all currently loaded student marks.

### Data structures and algorithms
- `Student` encapsulates student data in private members.
- `HistoryLog` is a singly linked list. Each `HistoryNode` owns its next node using `std::unique_ptr`; the history shows add, edit, delete and CSV import actions in chronological order during the current run.
- Recursive binary search operates on marks sorted in descending order. Binary search requires sorted data because each comparison eliminates half of the remaining search range.
- A `std::find_if` linear search is used as a correctness comparison.
- A recursive sum calculates the average in the Week 3 demonstration.
- A benchmark compares binary and linear search on a generated 100-student dataset. Timings depend on the machine and compiler settings.

### Automated tests
Run the program with `--test` to execute five small checks:
- `testBinarySearch`
- `testSort`
- `testRecursiveAverage`
- `testCsvParser`
- `testClassReport`

The test mode prints PASS/FAIL for each test and returns a non-zero exit code if any test fails.

## Build and run

Requires a C++17-compatible compiler such as GCC.

```bash
g++ -std=c++17 -Wall -Wextra -Wpedantic main.cpp Student.cpp HistoryLog.cpp -o toolkit
```

Run the interactive application from the project directory:

```powershell
.\toolkit.exe
```

Run automated tests:

```powershell
.\toolkit.exe --test
```

Linux/macOS:

```bash
./toolkit
./toolkit --test
```

Run from the project directory so the application can locate `students.txt` and any CSV files you import.

## Menu

1. Add Student
2. Display All Students
3. Show Top Scorer
4. Search Student by Name
5. Sort Students by Marks (descending)
6. Edit Student
7. Delete Student
8. Show Action History
9. Recursive Binary Search by Marks
10. Recursive Average of Marks
11. Benchmark Binary vs Linear Search
12. Import Students from CSV
13. Generate Class Report
14. Exit

## Screenshots

The `screenshots/` folder contains application screenshots from earlier development stages. Include fresh Week 4 captures of the CSV import summary, generated class report and passing automated tests in the final internship presentation/demo.

![AlgoCore main menu](screenshots/main-menu.png)

![Student records table](screenshots/student-records.png)

![Input validation example](screenshots/input-validation.png)

## Memory safety and error handling

The history list uses `std::unique_ptr` ownership; no raw `new` or manual `delete` is used. File operations check open/read/write failures and display friendly messages. CSV parsing validates each row before adding it to the database.

## Internship

**Organization:** SkillMe  
**Domain:** C++ / Data Structures and Algorithms  
**Project:** AlgoCore — Student Record Management System

## Author

Lakshya Padhan
