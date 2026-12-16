#ifndef STUDENT_H
#define STUDENT_H

#include <string>

// Represents one student and protects its data through private members and public methods.
class Student {
private:
    std::string name;
    int roll;
    double marks;

public:
    // Constructs a student after validating the roll number and marks range.
    Student(const std::string& name, int roll, double marks);

    // Returns the student's name without modifying the object.
    const std::string& getName() const noexcept;

    // Returns the student's roll number without modifying the object.
    int getRoll() const noexcept;

    // Returns the student's marks without modifying the object.
    double getMarks() const noexcept;

    // Updates the student's name.
    void setName(const std::string& newName);

    // Updates marks after checking that they remain between 0 and 100.
    void setMarks(double newMarks);
};

#endif
