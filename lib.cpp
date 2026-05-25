#include <iostream>
#include <string>
#include <fstream>
#include <sstream>
#include <unordered_map>
#include <queue>
#include <ctime>
#include <iomanip>
#include <algorithm>
#include <cctype>

using namespace std;

const string RESET  = "\033[0m";
const string RED    = "\033[31m";
const string GREEN  = "\033[32m";
const string YELLOW = "\033[33m";
const string CYAN   = "\033[36m";

string toLower(string s) {
    transform(s.begin(), s.end(), s.begin(), [](unsigned char c) {
        return static_cast<char>(tolower(c));
    });
    return s;
}

struct Student {
    int id;
    string name;
    string email;
    string phone;

    Student() : id(0), name(""), email(""), phone("") {}
    Student(int id, string name, string email, string phone)
        : id(id), name(name), email(email), phone(phone) {}
};

struct WaitUser {
    int priority;
    Student student;

    WaitUser() : priority(0), student() {}
    WaitUser(int priority, const Student& s) : priority(priority), student(s) {}

    bool operator<(const WaitUser& other) const {
        return priority < other.priority;
    }
};

class Book {
private:
    int id;
    string title;
    string author;
    bool issued;
    Student issuedTo;
    time_t issueDate;
    time_t dueDate;
    priority_queue<WaitUser> waitlist;

public:
    Book() : id(0), title("Unknown"), author("Unknown"), issued(false), issuedTo(), issueDate(0), dueDate(0) {}
    Book(int id, string title, string author)
        : id(id), title(title), author(author), issued(false), issuedTo(), issueDate(0), dueDate(0) {}

    int getId() const { return id; }
    string getTitle() const { return title; }
    string getAuthor() const { return author; }
    bool isAvailable() const { return !issued; }
    string getIssuedName() const { return issuedTo.name; }
    int getIssuedStudentId() const { return issuedTo.id; }
    string getIssuedEmail() const { return issuedTo.email; }
    string getIssuedPhone() const { return issuedTo.phone; }
    time_t getIssueDate() const { return issueDate; }
    time_t getDueDate() const { return dueDate; }
    int getWaitlistSize() const { return (int)waitlist.size(); }

    void setIssueData(const Student& s, time_t issue, time_t due) {
        issued = true;
        issuedTo = s;
        issueDate = issue;
        dueDate = due;
    }

    void clearIssueData() {
        issued = false;
        issuedTo = Student();
        issueDate = 0;
        dueDate = 0;
    }

    void issueBook(const Student& s) {
        issued = true;
        issuedTo = s;
        issueDate = time(nullptr);
        dueDate = issueDate + (14LL * 24 * 60 * 60);
    }

    void addToWaitlist(const Student& s, int priority) {
        waitlist.push(WaitUser(priority, s));
    }

    int getRemainingDays() const {
        if (!issued || dueDate == 0) return 0;
        time_t now = time(nullptr);
        double diff = difftime(dueDate, now);
        return (int)(diff / (60 * 60 * 24));
    }

    double calculateFine() const {
        if (!issued || issueDate == 0) return 0.0;
        time_t now = time(nullptr);
        double days = difftime(now, issueDate) / (60 * 60 * 24);
        if (days > 14) return (days - 14) * 1.50;
        return 0.0;
    }

    string formatDate(time_t t) const {
        if (t == 0) return "-";
        tm *lt = localtime(&t);
        char buf[20];
        strftime(buf, sizeof(buf), "%d-%m-%Y", lt);
        return string(buf);
    }

    string getWaitlistString() const {
        if (waitlist.empty()) return "";

        priority_queue<WaitUser> temp = waitlist;
        string res;
        bool first = true;

        while (!temp.empty()) {
            WaitUser w = temp.top();
            temp.pop();

            if (!first) res += ";";
            first = false;

            res += to_string(w.priority) + "," +
                   to_string(w.student.id) + "," +
                   w.student.name + "," +
                   w.student.email + "," +
                   w.student.phone;
        }
        return res;
    }

    void loadWaitlistFromString(const string& data) {
        waitlist = priority_queue<WaitUser>();
        if (data.empty()) return;

        stringstream ss(data);
        string token;
        while (getline(ss, token, ';')) {
            stringstream item(token);
            string pr, id, name, email, phone;

            getline(item, pr, ',');
            getline(item, id, ',');
            getline(item, name, ',');
            getline(item, email, ',');
            getline(item, phone, ',');

            if (!pr.empty() && !id.empty()) {
                Student s(stoi(id), name, email, phone);
                waitlist.push(WaitUser(stoi(pr), s));
            }
        }
    }

    void returnBook() {
        double fine = calculateFine();
        if (fine > 0) {
            cout << RED << "Late return! " << issuedTo.name << " owes $"
                 << fixed << setprecision(2) << fine << RESET << "\n";
        } else {
            cout << GREEN << "Book returned on time. No fines." << RESET << "\n";
        }

        clearIssueData();

        if (!waitlist.empty()) {
            WaitUser next = waitlist.top();
            waitlist.pop();
            issueBook(next.student);
            cout << YELLOW << "Book automatically issued to waitlist student: "
                 << next.student.name << " (Priority: " << next.priority << ")" << RESET << "\n";
        }
    }

    void displayRow() const {
        cout << left << setw(5) << id
             << setw(28) << title.substr(0, 26)
             << setw(22) << author.substr(0, 20);

        if (issued) {
            string status = "Issued: " + issuedTo.name;
            cout << RED << setw(22) << status.substr(0, 20) << RESET;
            cout << setw(14) << formatDate(dueDate).substr(0, 12);
            cout << setw(12) << getRemainingDays();
        } else {
            cout << GREEN << setw(22) << "Available" << RESET;
            cout << setw(14) << "-" << setw(12) << "-";
        }

        cout << setw(10) << getWaitlistSize() << "\n";
    }
};

class Library {
private:
    unordered_map<int, Book> books;
    const string filename = "library_data.txt";

    void printHeader() const {
        cout << "\n" << string(95, '-') << "\n";
        cout << left
             << setw(5)  << "ID"
             << setw(28) << "Title"
             << setw(22) << "Author"
             << setw(22) << "Status"
             << setw(14) << "Due Date"
             << setw(12) << "Days Left"
             << setw(10) << "Waitlist" << "\n";
        cout << string(95, '-') << "\n";
    }

    void saveToFile() {
        ofstream out(filename);
        if (!out.is_open()) return;

        for (auto& pair : books) {
            Book& b = pair.second;
            out << b.getId() << "|"
                << b.getTitle() << "|"
                << b.getAuthor() << "|"
                << (b.isAvailable() ? "0" : "1") << "|";

            if (b.isAvailable()) {
                out << "|" << "|" << "|" << "|" << 0 << "|" << 0 << "|";
            } else {
                out << b.getIssuedStudentId() << "|"
                    << b.getIssuedName() << "|"
                    << b.getIssuedEmail() << "|"
                    << b.getIssuedPhone() << "|"
                    << b.getIssueDate() << "|"
                    << b.getDueDate() << "|";
            }

            out << b.getWaitlistString() << "\n";
        }
    }

    void loadFromFile() {
        ifstream in(filename);
        if (!in.is_open()) return;

        string line;
        while (getline(in, line)) {
            stringstream ss(line);
            string idStr, title, author, issuedStr, sidStr, sname, semail, sphone, issueStr, dueStr, waitStr;

            getline(ss, idStr, '|');
            getline(ss, title, '|');
            getline(ss, author, '|');
            getline(ss, issuedStr, '|');
            getline(ss, sidStr, '|');
            getline(ss, sname, '|');
            getline(ss, semail, '|');
            getline(ss, sphone, '|');
            getline(ss, issueStr, '|');
            getline(ss, dueStr, '|');
            getline(ss, waitStr);

            if (idStr.empty()) continue;

            Book b(stoi(idStr), title, author);

            if (issuedStr == "1" && !sidStr.empty() && !issueStr.empty() && !dueStr.empty()) {
                Student s(stoi(sidStr), sname, semail, sphone);
                time_t issueTime = static_cast<time_t>(stoll(issueStr));
                time_t dueTime = static_cast<time_t>(stoll(dueStr));
                b.setIssueData(s, issueTime, dueTime);
            }

            if (!waitStr.empty()) {
                b.loadWaitlistFromString(waitStr);
            }

            books[stoi(idStr)] = b;
        }
        in.close();
    }

public:
    Library() { loadFromFile(); }
    ~Library() { saveToFile(); }

    void addBook() {
        int id;
        string title, author;

        cout << "\nEnter Book ID: ";
        cin >> id;
        cin.ignore(10000, '\n');

        if (books.find(id) != books.end()) {
            cout << RED << "Book with this ID already exists.\n" << RESET;
            return;
        }

        cout << "Enter Book Title: ";
        getline(cin, title);

        cout << "Enter Book Author: ";
        getline(cin, author);

        books[id] = Book(id, title, author);
        cout << GREEN << "Book added successfully.\n" << RESET;
    }

    void displayAllBooks() const {
        if (books.empty()) {
            cout << YELLOW << "\nLibrary is empty.\n" << RESET;
            return;
        }

        printHeader();
        for (const auto& pair : books) {
            pair.second.displayRow();
        }
        cout << string(95, '-') << "\n";
    }

    void searchBooks() const {
        if (books.empty()) {
            cout << YELLOW << "\nLibrary is empty.\n" << RESET;
            return;
        }

        cout << "\n1. Search by Title\n2. Search by Author\n3. Show Available Only\nChoice: ";
        int choice;
        cin >> choice;
        cin.ignore(10000, '\n');

        string query;
        if (choice == 1 || choice == 2) {
            cout << "Enter search term: ";
            getline(cin, query);
            query = toLower(query);
        }

        bool found = false;
        printHeader();

        for (const auto& pair : books) {
            const Book& b = pair.second;
            bool match = false;

            if (choice == 1 && toLower(b.getTitle()).find(query) != string::npos) match = true;
            else if (choice == 2 && toLower(b.getAuthor()).find(query) != string::npos) match = true;
            else if (choice == 3 && b.isAvailable()) match = true;

            if (match) {
                b.displayRow();
                found = true;
            }
        }

        if (!found) cout << RED << "No matching books found.\n" << RESET;
        cout << string(95, '-') << "\n";
    }

    void issueBook() {
        int id;
        cout << "\nEnter Book ID to issue: ";
        cin >> id;
        cin.ignore(10000, '\n');

        if (books.find(id) == books.end()) {
            cout << RED << "Book ID not found.\n" << RESET;
            return;
        }

        int studentId, priority;
        string name, email, phone;

        cout << "Enter Student ID: ";
        cin >> studentId;
        cin.ignore(10000, '\n');

        cout << "Enter Student Name: ";
        getline(cin, name);

        cout << "Enter Student Email: ";
        getline(cin, email);

        cout << "Enter Student Phone: ";
        getline(cin, phone);

        cout << "Enter Priority (higher number = higher priority): ";
        cin >> priority;
        cin.ignore(10000, '\n');

        Student s(studentId, name, email, phone);
        Book& b = books[id];

        if (!b.isAvailable()) {
            cout << YELLOW << "Book is already issued.\n";
            cout << "Join waitlist? (y/n): " << RESET;
            char ch;
            cin >> ch;
            cin.ignore(10000, '\n');

            if (tolower(ch) == 'y') {
                b.addToWaitlist(s, priority);
                cout << GREEN << "Added to waitlist successfully.\n" << RESET;
            }
        } else {
            b.issueBook(s);
            cout << GREEN << "Book issued successfully to " << name << ".\n" << RESET;
        }
    }

    void returnBook() {
        int id;
        cout << "\nEnter Book ID to return: ";
        cin >> id;
        cin.ignore(10000, '\n');

        if (books.find(id) == books.end()) {
            cout << RED << "Book ID not found.\n" << RESET;
            return;
        }

        Book& b = books[id];
        if (b.isAvailable()) {
            cout << YELLOW << "This book is already available.\n" << RESET;
        } else {
            b.returnBook();
            cout << GREEN << "Book returned successfully.\n" << RESET;
        }
    }
};

bool adminLogin() {
    string user, pass;
    cout << "Admin Username: ";
    getline(cin, user);
    cout << "Admin Password: ";
    getline(cin, pass);
    return user == "admin" && pass == "1234";
}

int main() {
    cout << CYAN << "===== LIBRARY MANAGEMENT SYSTEM =====\n" << RESET;

    if (!adminLogin()) {
        cout << RED << "Invalid admin login.\n" << RESET;
        return 0;
    }

    Library myLibrary;
    int choice;
    string input;

    do {
        cout << CYAN << "\n===== MAIN MENU =====\n" << RESET;
        cout << "1. Add New Book\n";
        cout << "2. Display All Books\n";
        cout << "3. Search & Filter\n";
        cout << "4. Issue a Book / Join Waitlist\n";
        cout << "5. Return a Book / Pay Fine\n";
        cout << "0. Exit\n";
        cout << "Enter your choice: ";

        getline(cin, input);

        try {
            choice = stoi(input);
        } catch (...) {
            choice = -1;
        }

        switch (choice) {
            case 1: myLibrary.addBook(); break;
            case 2: myLibrary.displayAllBooks(); break;
            case 3: myLibrary.searchBooks(); break;
            case 4: myLibrary.issueBook(); break;
            case 5: myLibrary.returnBook(); break;
            case 0: cout << GREEN << "Saving data... Goodbye!\n" << RESET; break;
            default: cout << RED << "Invalid choice.\n" << RESET;
        }
    } while (choice != 0);

    return 0;
}                                   