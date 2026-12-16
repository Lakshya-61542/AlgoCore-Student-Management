#include "Student.h"

#include <stdexcept>

// Constructs a student after validating the roll number and marks range.
Student::Student(const std::string& name, int roll, double marks)
    : name(name), roll(roll), marks(marks) {
    if (roll <= 0) {
        throw std::invalid_argument("Roll number must be positive.");
    }
    if (marks < 0.0 || marks > 100.0) {
        throw std::invalid_argument("Marks must be between 0 and 100.");
    }
}

// Returns the student's name without modifying the object.
const std::string& Student::getName() const noexcept {
    return name;
}

// Returns the student's roll number without modifying the object.
int Student::getRoll() const noexcept {
    return roll;
}

// Returns the student's marks without modifying the object.
double Student::getMarks() const noexcept {
    return marks;
}

// Updates the student's name.
void Student::setName(const std::string& newName) {
    name = newName;
}

// Updates marks after checking that they remain between 0 and 100.
void Student::setMarks(double newMarks) {
    if (newMarks < 0.0 || newMarks > 100.0) {
        throw std::invalid_argument("Marks must be between 0 and 100.");
    }
    marks = newMarks;
}
