# AlgoCore — Student Record Management System

A menu-driven C++17 student record manager developed for the SkillMe C++ / DSA virtual internship. The project progresses from basic records and validation to classes, persistence, STL algorithms, a hand-built linked-list history, and recursive searching.

## Features

### Week 1 — Core record management
- Add, display and validate student records.
- Positive, unique roll numbers and marks in the range 0–100.
- Show the top scorer.

### Week 2 — OOP, files and STL
- `Student` is a class with private data members, a constructor, getters and controlled setters.
- `Student.h` contains the class declaration; `Student.cpp` contains method definitions.
- Records load from and save to `students.txt` in `name,roll,marks` CSV format.
- Missing database file is handled as a first-run case; malformed records are skipped.
- Search by partial, case-insensitive name using `std::find_if`.
- Sort by marks descending using `std::sort`.

### Week 3 — Data structures and algorithms
- `HistoryLog` is a singly linked list built from `HistoryNode` objects. Each node owns its next node with `std::unique_ptr`, and each add/edit/delete action is timestamped.
- The history list is traversed from head to tail to show actions in the order they occurred during the current program session (the history is in-memory, not persisted between runs).
- Recursive binary search searches the marks-descending vector. Its base case is an empty interval (`low > high`); its recursive case searches only the half that can contain the target.
- A `std::find_if` linear search runs on the same sorted data so the two search results can be compared.
- A recursive sum computes the average marks.
- A benchmark compares recursive binary and linear search over a generated 100-student dataset.
- File operations report friendly errors if opening or writing the database fails.

## Complexity notes

- Linear search: **O(n)** in the worst case because it may inspect every student.
- Binary search: **O(log n)** in the worst case because each comparison halves the remaining search interval. The data must be sorted in the same order assumed by the binary-search comparisons.
- Linked-list append is **O(1)** because the list maintains a tail pointer; displaying the history is **O(h)** for `h` history entries.

## Project structure

```text
AlgoCore/
├── main.cpp
├── Student.h
├── Student.cpp
├── HistoryLog.h
├── HistoryLog.cpp
├── students.txt
├── .gitignore
├── README.md
└── screenshots/
```

## Build and run

Requires a C++17-compatible compiler such as GCC.

```bash
g++ -std=c++17 -Wall -Wextra -Wpedantic main.cpp Student.cpp HistoryLog.cpp -o toolkit
```

Windows:

```powershell
.\toolkit.exe
```

Linux/macOS:

```bash
./toolkit
```

Run the executable from the project directory so `students.txt` is read and written there.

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
12. Exit

## Data file format

Each student occupies one line:

```text
Lakshya,101,92.5
Rahul,102,85
```

Names are restricted to letters, spaces, hyphens and apostrophes so commas remain safe as CSV separators.

## Memory management

The history list uses `std::unique_ptr` ownership for each node's `next` pointer. No raw `new` or manual `delete` is used. The nodes are automatically destroyed when the `HistoryLog` is destroyed.

## Internship

**Organization:** SkillMe  
**Domain:** C++ / Data Structures and Algorithms  
**Project:** AlgoCore — Student Record Management System

## Author

Lakshya Padhan
