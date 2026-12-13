#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <optional>
#include <functional>
#include <cstdio>

struct Student {
    std::string name;
    int age;
    std::string grade;
    int rollNumber;
    std::string admissionDate;

    void print() const {
        std::cout << name << "\t" << age << "\t" << grade << "\t" 
                  << rollNumber << "\t" << admissionDate << "\n";
    }
};

// Using a Predicate alias so we can search/delete by ANY condition
using StudentPredicate = std::function<bool(const Student&)>;

// 1. Slimmer Repository Interface: Only 4 core operations instead of one per field!
class IStudentRepository {
public:
    virtual ~IStudentRepository() = default;
    virtual void add(const Student& student) = 0;
    virtual std::vector<Student> getAll() const = 0;
    virtual std::optional<Student> findFirst(StudentPredicate predicate) const = 0;
    virtual bool removeIf(StudentPredicate predicate) = 0;
};

// 2. Concrete Repository: No repeated loops for name vs. roll number
class FileStudentRepository : public IStudentRepository {
private:
    std::string filename;

public:
    explicit FileStudentRepository(const std::string& file) : filename(file) {}

    void add(const Student& student) override {
        std::ofstream outFile(filename, std::ios::app);
        if (outFile) {
            outFile << student.name << "\t" << student.age << "\t" 
                    << student.grade << "\t" << student.rollNumber << "\t" 
                    << student.admissionDate << "\n";
        }
    }

    std::vector<Student> getAll() const override {
        std::vector<Student> students;
        std::ifstream inFile(filename);
        Student s;
        while (inFile >> s.name >> s.age >> s.grade >> s.rollNumber >> s.admissionDate) {
            students.push_back(s);
        }
        return students;
    }

    std::optional<Student> findFirst(StudentPredicate predicate) const override {
        for (const auto& student : getAll()) {
            if (predicate(student)) {
                return student;
            }
        }
        return std::nullopt;
    }

    bool removeIf(StudentPredicate predicate) override {
        auto students = getAll();
        bool deleted = false;
        std::ofstream tempFile("temp.dat");
        if (!tempFile) return false;

        for (const auto& s : students) {
            if (!predicate(s)) {
                tempFile << s.name << "\t" << s.age << "\t" << s.grade << "\t" 
                         << s.rollNumber << "\t" << s.admissionDate << "\n";
            } else {
                deleted = true;
            }
        }
        tempFile.close();
        std::remove(filename.c_str());
        std::rename("temp.dat", filename.c_str());
        return deleted;
    }
};

// 3. Slimmer UI Layer: Uses lambdas to eliminate duplicate display logic
class CollegeConsoleUI {
private:
    IStudentRepository& repository;

    // Single helper handles printing for ANY search type
    void executeSearch(StudentPredicate predicate) const {
        auto result = repository.findFirst(predicate);
        if (result) {
            result->print();
        } else {
            std::cout << "\nRecord not found in database...\n";
        }
    }

public:
    explicit CollegeConsoleUI(IStudentRepository& repo) : repository(repo) {}

    void run() {
        int choice;
        while (true) {
            std::cout << "\n1. Add  2. List  3. Search Name  4. Search Roll  5. Delete  6. Exit\nChoice: ";
            if (!(std::cin >> choice)) {
                std::cin.clear();
                std::cin.ignore(10000, '\n');
                continue;
            }

            if (choice == 1) {
                Student s;
                std::cout << "Enter Name, Age, Class, Roll, Date: ";
                std::cin >> s.name >> s.age >> s.grade >> s.rollNumber >> s.admissionDate;
                repository.add(s);
            } else if (choice == 2) {
                for (const auto& s : repository.getAll()) s.print();
            } else if (choice == 3) {
                std::string name;
                std::cout << "Enter Name: ";
                std::cin >> name;
                executeSearch([&](const Student& s) { return s.name == name; });
            } else if (choice == 4) {
                int roll;
                std::cout << "Enter Roll Number: ";
                std::cin >> roll;
                executeSearch([&](const Student& s) { return s.rollNumber == roll; });
            } else if (choice == 5) {
                std::string name;
                std::cout << "Enter Name to delete: ";
                std::cin >> name;
                bool ok = repository.removeIf([&](const Student& s) { return s.name == name; });
                std::cout << (ok ? "Record deleted...\n" : "Record not found...\n");
            } else if (choice == 6) {
                return;
            }
        }
    }
};

int main() {
    FileStudentRepository fileRepo("college.txt");
    CollegeConsoleUI app(fileRepo);
    app.run();
    return 0;
}
