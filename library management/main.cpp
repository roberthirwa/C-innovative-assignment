
#include <iostream>
#include <string>
#include <vector>
using namespace std;

// ==========================================
// 1. BOOK CLASS
// ==========================================

enum class Genre {
    fiction,
    nonfiction,
    periodical,
    biography,
    children
};

string genreToString(Genre genre) {
    switch (genre) {
        case Genre::fiction: return "Fiction";
        case Genre::nonfiction: return "Nonfiction";
        case Genre::periodical: return "Periodical";
        case Genre::biography: return "Biography";
        case Genre::children: return "Children";
    }
    return "Unknown";
}

class Book {
private:
    string ISBN;
    string title;
    string author;
    int copyrightDate;
    bool checked_out;
    Genre genre;

public:
    // Constructor
    Book(string isbn, string t, string a,
         int date, Genre g) {

        ISBN = isbn;
        title = t;
        author = a;
        copyrightDate = date;
        genre = g;
        checked_out = false;
    }

    // Getters
    string getISBN() const {
        return ISBN;
    }

    string getTitle() const {
        return title;
    }

    string getAuthor() const {
        return author;
    }

    int getCopyrightDate() const {
        return copyrightDate;
    }

    bool isCheckedOut() const {
        return checked_out;
    }

    Genre getGenre() const {
        return genre;
    }

    // Check out a book
    bool checkOut() {
        if (checked_out) {
            return false;
        }

        checked_out = true;
        return true;
    }

    // Check in a book
    bool checkIn() {
        if (!checked_out) {
            return false;
        }

        checked_out = false;
        return true;
    }

    // Overload == operator
    bool operator==(const Book& other) const {
        return ISBN == other.ISBN;
    }

    // Overload != operator
    bool operator!=(const Book& other) const {
        return !(*this == other);
    }

    // Overload << operator
    friend ostream& operator<<(ostream& out,
                               const Book& book) {
        out << "Title: " << book.title << endl;
        out << "Author: " << book.author << endl;
        out << "ISBN: " << book.ISBN << endl;
        out << "Genre: " << genreToString(book.genre) << endl;

        return out;
    }
};


// ==========================================
// 2. PATRON CLASS
// ==========================================

class Patron {
private:
    string username;
    string cardNumber;
    int owedFees;

public:
    // Constructor
    Patron(string name, string card, int fees = 0) {
        username = name;
        cardNumber = card;
        owedFees = fees;
    }

    // Getters
    string getUsername() const {
        return username;
    }

    string getCardNumber() const {
        return cardNumber;
    }

    int getOwedFees() const {
        return owedFees;
    }

    // Check whether patron owes fees
    bool owesFees() const {
        return owedFees > 0;
    }

    // Setter for fees
    void setFees(int fees) {
        if (fees >= 0) {
            owedFees = fees;
        }
    }
};


// ==========================================
// 3. TRANSACTION CLASS
// ==========================================

enum class Activity {
    checkout,
    checkin
};

struct Date {
    int day;
    int month;
    int year;
};

class Transaction {
private:
    Book book;
    Patron patron;
    Activity activity;
    Date date;

public:
    // Constructor
    Transaction(Book b, Patron p,
                Activity act, Date d)
        : book(b), patron(p), activity(act), date(d) {
    }

    // Display transaction
    void display() const {
        cout << "\nTransaction Details\n";

        cout << "Book: " << book.getTitle() << endl;
        cout << "Patron: " << patron.getUsername() << endl;

        cout << "Activity: ";

        if (activity == Activity::checkout) {
            cout << "Check Out";
        } else {
            cout << "Check In";
        }

        cout << endl;

        cout << "Date: " << date.day << "/"
             << date.month << "/"
             << date.year << endl;
    }
};


// ==========================================
// 4. LIBRARY CLASS
// ==========================================

class Library {
private:
    vector<Book> books;
    vector<Patron> patrons;
    vector<Transaction> transactions;

public:

    // Add a book
    void addBook(Book book) {
        for (const Book& b : books) {
            if (b == book) {
                cout << "Book already exists!\n";
                return;
            }
        }

        books.push_back(book);
        cout << "Book added successfully!\n";
    }

    // Add a patron
    void addPatron(Patron patron) {
        for (const Patron& p : patrons) {
            if (p.getCardNumber() == patron.getCardNumber()) {
                cout << "Patron already exists!\n";
                return;
            }
        }

        patrons.push_back(patron);
        cout << "Patron added successfully!\n";
    }

    // Check out a book
    void checkOutBook(string isbn, string card,
                      Date date) {

        // Find the book
        int bookIndex = -1;

        for (int i = 0; i < books.size(); i++) {
            if (books[i].getISBN() == isbn) {
                bookIndex = i;
                break;
            }
        }

        if (bookIndex == -1) {
            cout << "Error: Book not found!\n";
            return;
        }

        // Find the patron
        int patronIndex = -1;

        for (int i = 0; i < patrons.size(); i++) {
            if (patrons[i].getCardNumber() == card) {
                patronIndex = i;
                break;
            }
        }

        if (patronIndex == -1) {
            cout << "Error: Patron not found!\n";
            return;
        }

        // Check outstanding fees
        if (patrons[patronIndex].owesFees()) {
            cout << "Error: Patron owes library fees!\n";
            return;
        }

        // Check book availability
        if (!books[bookIndex].checkOut()) {
            cout << "Error: Book is already checked out!\n";
            return;
        }

        // Create transaction
        Transaction t(
            books[bookIndex],
            patrons[patronIndex],
            Activity::checkout,
            date
        );

        transactions.push_back(t);

        cout << "Book checked out successfully!\n";
    }


    // Check in a book
    void checkInBook(string isbn, string card,
                     Date date) {

        int bookIndex = -1;
        int patronIndex = -1;

        // Find book
        for (int i = 0; i < books.size(); i++) {
            if (books[i].getISBN() == isbn) {
                bookIndex = i;
                break;
            }
        }

        if (bookIndex == -1) {
            cout << "Error: Book not found!\n";
            return;
        }

        // Find patron
        for (int i = 0; i < patrons.size(); i++) {
            if (patrons[i].getCardNumber() == card) {
                patronIndex = i;
                break;
            }
        }

        if (patronIndex == -1) {
            cout << "Error: Patron not found!\n";
            return;
        }

        // Check book status
        if (!books[bookIndex].checkIn()) {
            cout << "Error: Book was not checked out!\n";
            return;
        }

        // Record transaction
        Transaction t(
            books[bookIndex],
            patrons[patronIndex],
            Activity::checkin,
            date
        );

        transactions.push_back(t);

        cout << "Book checked in successfully!\n";
    }


    // Display all books
    void displayBooks() const {
        cout << "\n===== LIBRARY BOOKS =====\n";

        for (const Book& book : books) {
            cout << book;

            cout << "Status: ";

            if (book.isCheckedOut()) {
                cout << "Borrowed\n";
            } else {
                cout << "Available\n";
            }

            cout << "------------------\n";
        }
    }


    // Return names of patrons who owe fees
    vector<string> patronsWithFees() const {
        vector<string> names;

        for (const Patron& p : patrons) {
            if (p.owesFees()) {
                names.push_back(p.getUsername());
            }
        }

        return names;
    }


    // Display all transactions
    void displayTransactions() const {
        cout << "\n===== TRANSACTION HISTORY =====\n";

        for (const Transaction& t : transactions) {
            t.display();
        }
    }


    // Update patron fees
    void updateFees(string card, int fees) {
        for (Patron& p : patrons) {
            if (p.getCardNumber() == card) {
                p.setFees(fees);
                cout << "Fees updated successfully!\n";
                return;
            }
        }

        cout << "Patron not found!\n";
    }
};


// ==========================================
// 5. MAIN FUNCTION
// ==========================================

int main() {

    Library library;

    // Create sample books
    Book book1(
        "ISBN001",
        "Introduction to C++",
        "John Smith",
        2022,
        Genre::nonfiction
    );

    Book book2(
        "ISBN002",
        "The Great Adventure",
        "James Brown",
        2020,
        Genre::fiction
    );

    // Create sample patrons
    Patron patron1("Robert", "CARD001", 0);
    Patron patron2("Alice", "CARD002", 500);

    // Add books and patrons
    library.addBook(book1);
    library.addBook(book2);

    library.addPatron(patron1);
    library.addPatron(patron2);

    // Display books
    library.displayBooks();

    // Define transaction date
    Date today = {3, 12, 2026};

    // Test checkout
    cout << "\n--- CHECKOUT TEST ---\n";

    library.checkOutBook("ISBN001", "CARD001", today);

    // Test patron who owes fees
    library.checkOutBook("ISBN002", "CARD002", today);

    // Display books after checkout
    library.displayBooks();

    // Test check-in
    cout << "\n--- CHECK-IN TEST ---\n";

    library.checkInBook("ISBN001", "CARD001", today);

    // Show patrons who owe fees
    cout << "\n--- PATRONS WITH FEES ---\n";

    vector<string> debtors = library.patronsWithFees();

    for (const string& name : debtors) {
        cout << name << endl;
    }

    // Show transaction history
    library.displayTransactions();

    return 0;
}
