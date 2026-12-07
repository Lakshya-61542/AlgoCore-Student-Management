#ifndef STUDENT_H
#define STUDENT_H

#include <string>

class Student {
private:
    std::string name;
    int roll;
    double marks;

public:
    Student(const std::string& name, int roll, double marks);

    const std::string& getName() const noexcept;
    int getRoll() const noexcept;
    double getMarks() const noexcept;
    void setName(const std::string& newName);
    void setMarks(double newMarks);
};

#endif
