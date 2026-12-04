#include <iostream>
#include <iomanip>
#include <string>
#include <vector>
#include <limits>
#include <sstream>
using namespace std;

// ---------- Display helpers ----------
const int W = 76;
void line(char c='=') { cout << string(W, c) << '\n'; }

void header(const string& title) {
    cout << '\n'; line();
    cout << setw((W + static_cast<int>(title.size())) / 2) << title << '\n';
    line();
}
void success(const string& s) { cout << "\n[SUCCESS] " << s << '\n'; line('-'); }
void error(const string& s)   { cout << "\n[ERROR]   " << s << '\n'; line('-'); }
void warning(const string& s) { cout << "\n[WARNING] " << s << '\n'; line('-'); }
void info(const string& s)    { cout << "\n[INFO]    " << s << '\n'; line('-'); }

string inputText(const string& prompt) {
    string s;
    while (true) {
        cout << prompt;
        getline(cin, s);
        if (!s.empty()) return s;
        warning("Please enter a value.");
    }
}
int inputInt(const string& prompt, int minValue=0) {
    int n;
    while (true) {
        cout << prompt;
        if (cin >> n && n >= minValue) {
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            return n;
        }
        error("Please enter a valid number.");
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
    }
}
string fit(const string& s, size_t width) {
    if (s.size() <= width) return s;
    if (width < 4) return s.substr(0, width);
    return s.substr(0, width - 3) + "...";
}

// ---------- Book ----------
enum class Genre { Fiction=1, Nonfiction, Periodical, Biography, Children };
string genreName(Genre g) {
    switch (g) {
        case Genre::Fiction: return "Fiction";
        case Genre::Nonfiction: return "Nonfiction";
        case Genre::Periodical: return "Periodical";
        case Genre::Biography: return "Biography";
        case Genre::Children: return "Children";
    }
    return "Unknown";
}

class Book {
private:
    string ISBN, title, author;
    int copyrightDate;
    bool checked_out;
    Genre genre;
public:
    Book(string isbn, string t, string a, int year, Genre g)
        : ISBN(isbn), title(t), author(a), copyrightDate(year),
          checked_out(false), genre(g) {}

    string getISBN() const { return ISBN; }
    string getTitle() const { return title; }
    string getAuthor() const { return author; }
    int getCopyrightDate() const { return copyrightDate; }
    bool isCheckedOut() const { return checked_out; }
    Genre getGenre() const { return genre; }

    bool checkOut() {
        if (checked_out) return false;
        checked_out = true;
        return true;
    }
    bool checkIn() {
        if (!checked_out) return false;
        checked_out = false;
        return true;
    }
    bool operator==(const Book& other) const { return ISBN == other.ISBN; }
    bool operator!=(const Book& other) const { return !(*this == other); }

    friend ostream& operator<<(ostream& out, const Book& b) {
        out << "Title: " << b.title << '\n'
            << "Author: " << b.author << '\n'
            << "ISBN: " << b.ISBN << '\n'
            << "Genre: " << genreName(b.genre) << '\n';
        return out;
    }
};

// ---------- Patron ----------
class Patron {
private:
    string username, cardNumber;
    int owedFees;
public:
    Patron(string name, string card, int fees=0)
        : username(name), cardNumber(card), owedFees(fees) {}
    string getUsername() const { return username; }
    string getCardNumber() const { return cardNumber; }
    int getOwedFees() const { return owedFees; }
    bool owesFees() const { return owedFees > 0; }
    void setFees(int fees) { if (fees >= 0) owedFees = fees; }
};

// ---------- Transaction ----------
enum class Activity { Checkout, Checkin };
struct Date {
    int day, month, year;
    string toString() const {
        ostringstream out;
        out << setfill('0') << setw(2) << day << '/'
            << setw(2) << month << '/' << year;
        return out.str();
    }
};

class Transaction {
private:
    int id;
    Book book;
    Patron patron;
    Activity activity;
    Date date;
public:
    Transaction(int number, Book b, Patron p, Activity a, Date d)
        : id(number), book(b), patron(p), activity(a), date(d) {}
    int getID() const { return id; }
    string getTitle() const { return book.getTitle(); }
    string getPatronName() const { return patron.getUsername(); }
    string getDate() const { return date.toString(); }
    Activity getActivity() const { return activity; }

    void printReceipt() const {
        header("TRANSACTION RECEIPT");
        cout << left << setw(20) << "Transaction ID" << ": " << id << '\n'
             << setw(20) << "Activity" << ": "
             << (activity == Activity::Checkout ? "CHECK OUT" : "CHECK IN") << '\n'
             << setw(20) << "Book" << ": " << book.getTitle() << '\n'
             << setw(20) << "ISBN" << ": " << book.getISBN() << '\n'
             << setw(20) << "Patron" << ": " << patron.getUsername() << '\n'
             << setw(20) << "Card number" << ": " << patron.getCardNumber() << '\n'
             << setw(20) << "Date" << ": " << date.toString() << '\n';
        line('-');
        cout << "[SUCCESS] Transaction recorded.\n";
        line();
    }
};

// ---------- Library ----------
class Library {
private:
    vector<Book> books;
    vector<Patron> patrons;
    vector<Transaction> transactions;
    int nextID = 1;

    int findBook(const string& isbn) const {
        for (int i=0; i<(int)books.size(); ++i)
            if (books[i].getISBN() == isbn) return i;
        return -1;
    }
    int findPatron(const string& card) const {
        for (int i=0; i<(int)patrons.size(); ++i)
            if (patrons[i].getCardNumber() == card) return i;
        return -1;
    }
public:
    void addBook(const Book& b, bool showMessage=true) {
        if (findBook(b.getISBN()) != -1) {
            if (showMessage) error("That ISBN already exists.");
            return;
        }
        books.push_back(b);
        if (showMessage) success("Book added.");
    }
    void addPatron(const Patron& p, bool showMessage=true) {
        if (findPatron(p.getCardNumber()) != -1) {
            if (showMessage) error("That card number already exists.");
            return;
        }
        patrons.push_back(p);
        if (showMessage) success("Patron registered.");
    }

    void showBooks() const {
        header("BOOK COLLECTION");
        if (books.empty()) { info("No books have been added."); return; }
        cout << left << setw(5) << "No." << setw(14) << "ISBN"
             << setw(25) << "TITLE" << setw(14) << "GENRE"
             << setw(13) << "STATUS" << '\n';
        line('-');
        int available=0, borrowed=0;
        for (size_t i=0; i<books.size(); ++i) {
            const Book& b=books[i];
            b.isCheckedOut() ? ++borrowed : ++available;
            cout << left << setw(5) << i+1 << setw(14) << fit(b.getISBN(),13)
                 << setw(25) << fit(b.getTitle(),24) << setw(14) << genreName(b.getGenre())
                 << setw(13) << (b.isCheckedOut() ? "Borrowed" : "Available") << '\n';
        }
        line('-');
        cout << "Total: " << books.size() << " | Available: " << available
             << " | Borrowed: " << borrowed << '\n';
        line();
    }

    void showPatrons() const {
        header("REGISTERED PATRONS");
        if (patrons.empty()) { info("No patrons registered."); return; }
        cout << left << setw(5) << "No." << setw(24) << "NAME"
             << setw(19) << "CARD NUMBER" << setw(14) << "FEES (RWF)"
             << setw(12) << "STATUS" << '\n';
        line('-');
        for (size_t i=0; i<patrons.size(); ++i) {
            const Patron& p=patrons[i];
            cout << left << setw(5) << i+1 << setw(24) << fit(p.getUsername(),23)
                 << setw(19) << fit(p.getCardNumber(),18) << setw(14) << p.getOwedFees()
                 << setw(12) << (p.owesFees() ? "Owes fees" : "Clear") << '\n';
        }
        line();
    }

    void checkout(const string& isbn, const string& card, Date d) {
        header("BOOK CHECKOUT");
        int bi=findBook(isbn), pi=findPatron(card);
        if (bi==-1) { error("Book not found. Check the ISBN."); return; }
        if (pi==-1) { error("Patron not found. Check the card number."); return; }
        if (patrons[pi].owesFees()) {
            error("Checkout denied. Outstanding fees: RWF " + to_string(patrons[pi].getOwedFees()));
            return;
        }
        if (!books[bi].checkOut()) { error("This book is already checked out."); return; }
        transactions.emplace_back(nextID++, books[bi], patrons[pi], Activity::Checkout, d);
        transactions.back().printReceipt();
    }

    void checkin(const string& isbn, const string& card, Date d) {
        header("BOOK CHECK-IN");
        int bi=findBook(isbn), pi=findPatron(card);
        if (bi==-1) { error("Book not found. Check the ISBN."); return; }
        if (pi==-1) { error("Patron not found. Check the card number."); return; }
        if (!books[bi].checkIn()) { error("This book is not currently checked out."); return; }
        // Basic assignment version: records the registered patron who performs check-in.
        // A future improvement can track the original borrower for each ISBN.
        transactions.emplace_back(nextID++, books[bi], patrons[pi], Activity::Checkin, d);
        transactions.back().printReceipt();
    }

    void updateFees(const string& card, int amount) {
        int pi=findPatron(card);
        if (pi==-1) { error("Patron not found."); return; }
        patrons[pi].setFees(amount); success("Patron fees updated.");
    }

    void showHistory() const {
        header("TRANSACTION HISTORY");
        if (transactions.empty()) { info("No transactions recorded yet."); return; }
        cout << left << setw(7) << "ID" << setw(13) << "ACTIVITY"
             << setw(25) << "BOOK TITLE" << setw(18) << "PATRON"
             << setw(13) << "DATE" << '\n';
        line('-');
        for (const Transaction& t : transactions)
            cout << left << setw(7) << t.getID()
                 << setw(13) << (t.getActivity()==Activity::Checkout ? "CHECK OUT" : "CHECK IN")
                 << setw(25) << fit(t.getTitle(),24)
                 << setw(18) << fit(t.getPatronName(),17)
                 << setw(13) << t.getDate() << '\n';
        line('-');
        cout << "Total transactions: " << transactions.size() << '\n';
        line();
    }

    void showDebtors() const {
        header("PATRONS WITH OUTSTANDING FEES");
        bool found=false;
        cout << left << setw(25) << "PATRON" << setw(20) << "CARD NUMBER"
             << setw(18) << "FEES (RWF)" << '\n';
        line('-');
        for (const Patron& p : patrons) if (p.owesFees()) {
            found=true;
            cout << left << setw(25) << fit(p.getUsername(),24)
                 << setw(20) << p.getCardNumber() << setw(18) << p.getOwedFees() << '\n';
        }
        if (!found) info("No patrons currently owe fees.");
        line();
    }

    void showStatistics() const {
        int available=0, borrowed=0, debtors=0, totalFees=0;
        for (const Book& b : books) b.isCheckedOut() ? ++borrowed : ++available;
        for (const Patron& p : patrons) if (p.owesFees()) {
            ++debtors; totalFees += p.getOwedFees();
        }
        header("LIBRARY OVERVIEW");
        cout << left << setw(34) << "Total books" << ": " << books.size() << '\n'
             << setw(34) << "Available books" << ": " << available << '\n'
             << setw(34) << "Borrowed books" << ": " << borrowed << '\n'
             << setw(34) << "Registered patrons" << ": " << patrons.size() << '\n'
             << setw(34) << "Patrons owing fees" << ": " << debtors << '\n'
             << setw(34) << "Total outstanding fees (RWF)" << ": " << totalFees << '\n'
             << setw(34) << "Transactions recorded" << ": " << transactions.size() << '\n';
        line();
    }
};

// ---------- Menus ----------
Date getDate() {
    header("TRANSACTION DATE");
    Date d;
    while (true) {
        d.day=inputInt("Day (1-31): ",1);
        d.month=inputInt("Month (1-12): ",1);
        d.year=inputInt("Year: ",1);
        if (d.day<=31 && d.month<=12) return d;
        warning("Day must be 1-31 and month must be 1-12. Enter the date again.");
    }
}
void pauseScreen() {
    cout << "\nPress ENTER to continue...";
    cin.get();
}

void bookMenu(Library& lib) {
    while (true) {
        header("1. BOOK MANAGEMENT");
        cout << "1. View books\n2. Add a book\n0. Back to main menu\n";
        line('-');
        int c=inputInt("Choose: ");
        if (c==0) return;
        if (c==1) lib.showBooks();
        else if (c==2) {
            string isbn=inputText("ISBN: ");
            string title=inputText("Title: ");
            string author=inputText("Author: ");
            int year=inputInt("Copyright year: ",1);
            header("BOOK GENRE");
            cout << "1. Fiction\n2. Nonfiction\n3. Periodical\n4. Biography\n5. Children\n";
            int g;
            do { g=inputInt("Choose genre (1-5): ",1); if(g>5) warning("Choose 1 to 5."); } while(g>5);
            lib.addBook(Book(isbn,title,author,year,static_cast<Genre>(g)));
        } else warning("Invalid option.");
        pauseScreen();
    }
}

void patronMenu(Library& lib) {
    while (true) {
        header("2. PATRON MANAGEMENT");
        cout << "1. View patrons\n2. Register patron\n3. Update patron fees\n0. Back to main menu\n";
        line('-');
        int c=inputInt("Choose: ");
        if(c==0) return;
        if(c==1) lib.showPatrons();
        else if(c==2) {
            string name=inputText("Patron name: ");
            string card=inputText("Card number: ");
            int fees=inputInt("Initial fees (RWF): ");
            lib.addPatron(Patron(name,card,fees));
        } else if(c==3) {
            string card=inputText("Card number: ");
            int fees=inputInt("New fees (RWF): ");
            lib.updateFees(card,fees);
        } else warning("Invalid option.");
        pauseScreen();
    }
}

void transactionMenu(Library& lib) {
    while (true) {
        header("3. TRANSACTION MANAGEMENT");
        cout << "1. Check out a book\n2. Check in a book\n0. Back to main menu\n";
        line('-');
        int c=inputInt("Choose: ");
        if(c==0) return;
        if(c==1 || c==2) {
            string isbn=inputText("Book ISBN: ");
            string card=inputText("Patron card number: ");
            Date d=getDate();
            if(c==1) lib.checkout(isbn,card,d);
            else lib.checkin(isbn,card,d);
        } else warning("Invalid option.");
        pauseScreen();
    }
}

void reportsMenu(const Library& lib) {
    while (true) {
        header("4. REPORTS AND HISTORY");
        cout << "1. Transaction history\n2. Patrons with outstanding fees\n"
             << "3. Library statistics\n0. Back to main menu\n";
        line('-');
        int c=inputInt("Choose: ");
        if(c==0) return;
        if(c==1) lib.showHistory();
        else if(c==2) lib.showDebtors();
        else if(c==3) lib.showStatistics();
        else warning("Invalid option.");
        pauseScreen();
    }
}

void addSampleData(Library& lib) {
    // Load demonstration records quietly so the main menu is the first screen.
    lib.addBook(Book("ISBN001","Introduction to C++","John Smith",2022,Genre::Nonfiction), false);
    lib.addBook(Book("ISBN002","The Great Adventure","James Brown",2020,Genre::Fiction), false);
    lib.addBook(Book("ISBN003","Stories for Everyone","Mary Jones",2021,Genre::Children), false);
    lib.addPatron(Patron("Robert","CARD001",0), false);
    lib.addPatron(Patron("Alice","CARD002",500), false);
}

int main() {
    Library library;
    addSampleData(library);

    while (true) {
        header("LIBRARY MANAGEMENT SYSTEM");
        cout << "  1. Book Management\n"
             << "  2. Patron Management\n"
             << "  3. Transactions (Check Out / Check In)\n"
             << "  4. Reports and History\n"
             << "  5. Library Overview\n"
             << "  0. Exit\n";
        line('-');
        int choice=inputInt("Select a section: ");

        if(choice==0) {
            header("GOODBYE");
            cout << "Thank you for using the Library Management System.\n";
            line();
            break;
        }
        switch(choice) {
            case 1: bookMenu(library); break;
            case 2: patronMenu(library); break;
            case 3: transactionMenu(library); break;
            case 4: reportsMenu(library); break;
            case 5: library.showStatistics(); pauseScreen(); break;
            default: warning("Choose a number from 0 to 5."); pauseScreen();
        }
    }
    return 0;
}