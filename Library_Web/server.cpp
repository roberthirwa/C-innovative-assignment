// Library Management System - C++ BACKEND
// Same classes and rules as main.cpp (Book, Patron, Transaction, Library).
// Instead of cin/cout menus, the library talks to a web page over HTTP.
//
// Rules (same as main.cpp):
//   - Every book has a unique ISBN, every member a unique card number
//   - A member who owes fees cannot borrow
//   - A borrowed book cannot be borrowed again until it is returned
// Improvements:
//   - Each book remembers WHO borrowed it, so returns are recorded for the right member
//   - Everything is saved in text files with fstream, so nothing is lost when you close it:
//       books.txt, patrons.txt, transactions.txt
//   - SEVERAL LIBRARIES (UR Gikondo, UR Nyarugenge, ... and new ones added from the page).
//     Each library has its own books, members and history, in its own folder:
//       libraries.txt              -> the list of libraries (ID|Name)
//       libraries/LIB1/books.txt   -> books of the first library, and so on
//
// Build:  g++ server.cpp -o library.exe -lws2_32
// Run:    library.exe   then open http://localhost:8082 in your browser

#include <winsock2.h>
#include <ws2tcpip.h>
#include <iostream>
#include <iomanip>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <ctime>
#include <cctype>
using namespace std;

const int PORT = 8082;   // Tic Tac Toe uses 8080, Hangman 8081
const string LIBRARIES_FILE = "libraries.txt";   // one line per library: ID|Name
const string DATA_FOLDER = "libraries";          // each library gets a folder inside this one
const string BOOKS_FILE = "books.txt";           // these 3 files are inside each library's folder
const string PATRONS_FILE = "patrons.txt";
const string TRANSACTIONS_FILE = "transactions.txt";

// ---------- Small text helpers ----------
string trim(const string& s) {
    size_t a = s.find_first_not_of(" \t\r\n");
    if (a == string::npos) return "";
    size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
}

string upper(string s) {
    for (char& ch : s) ch = (char)toupper((unsigned char)ch);
    return s;
}

// Removes characters that would break the data files ('|' separates the fields)
string clean(const string& s, size_t maxLength) {
    string out;
    for (char ch : s)
        if (ch != '|' && ch != '\n' && ch != '\r' && ch != '\t') out += ch;
    out = trim(out);
    if (out.size() > maxLength) out = out.substr(0, maxLength);
    return out;
}

// Makes text safe to put inside a JSON string
string jsonEscape(const string& s) {
    string out;
    for (char ch : s) {
        if (ch == '"' || ch == '\\') out += '\\';
        if (ch == '\r' || ch == '\n' || ch == '\t') continue;
        out += ch;
    }
    return out;
}

vector<string> split(const string& line, char sep) {
    vector<string> parts;
    string part;
    stringstream ss(line);
    while (getline(ss, part, sep)) parts.push_back(part);
    if (!line.empty() && line.back() == sep) parts.push_back("");
    return parts;
}

// ---------- Book ----------
enum class Genre { Fiction = 1, Nonfiction, Periodical, Biography, Children };

string genreName(Genre g) {
    switch (g) {
        case Genre::Fiction:    return "Fiction";
        case Genre::Nonfiction: return "Nonfiction";
        case Genre::Periodical: return "Periodical";
        case Genre::Biography:  return "Biography";
        case Genre::Children:   return "Children";
    }
    return "Unknown";
}

class Book {
private:
    string ISBN, title, author;
    int copyrightDate;
    Genre genre;
    string borrowerCard;   // empty = on the shelf, otherwise the card number of the borrower
public:
    Book(string isbn, string t, string a, int year, Genre g, string borrower = "")
        : ISBN(isbn), title(t), author(a), copyrightDate(year), genre(g), borrowerCard(borrower) {}

    string getISBN() const { return ISBN; }
    string getTitle() const { return title; }
    string getAuthor() const { return author; }
    int getCopyrightDate() const { return copyrightDate; }
    Genre getGenre() const { return genre; }
    bool isCheckedOut() const { return !borrowerCard.empty(); }
    string getBorrower() const { return borrowerCard; }

    bool checkOut(const string& card) {
        if (isCheckedOut()) return false;
        borrowerCard = card;
        return true;
    }
    bool checkIn() {
        if (!isCheckedOut()) return false;
        borrowerCard = "";
        return true;
    }
};

// ---------- Patron (library member) ----------
class Patron {
private:
    string username, cardNumber;
    int owedFees;
public:
    Patron(string name, string card, int fees = 0)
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
        out << setfill('0') << setw(2) << day << '/' << setw(2) << month << '/' << year;
        return out.str();
    }
};

Date today() {
    time_t now = time(nullptr);
    tm* t = localtime(&now);
    return { t->tm_mday, t->tm_mon + 1, t->tm_year + 1900 };
}

// Reads "2026-12-10" (from the page's date picker). Empty = today.
bool parseDate(const string& text, Date& d) {
    if (text.empty()) { d = today(); return true; }
    if (sscanf(text.c_str(), "%d-%d-%d", &d.year, &d.month, &d.day) != 3) return false;
    int daysIn[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    bool leap = (d.year % 4 == 0 && d.year % 100 != 0) || d.year % 400 == 0;
    if (leap) daysIn[1] = 29;
    return d.year >= 1900 && d.month >= 1 && d.month <= 12 && d.day >= 1 && d.day <= daysIn[d.month - 1];
}

class Transaction {
private:
    int id;
    Activity activity;
    string isbn, title, patronName, card;
    Date date;
public:
    Transaction(int number, Activity a, string i, string t, string p, string c, Date d)
        : id(number), activity(a), isbn(i), title(t), patronName(p), card(c), date(d) {}
    int getID() const { return id; }
    Activity getActivity() const { return activity; }
    string getISBN() const { return isbn; }
    string getTitle() const { return title; }
    string getPatronName() const { return patronName; }
    string getCard() const { return card; }
    Date getDate() const { return date; }
};

// ---------- Library ----------
class Library {
private:
    string id, name;           // e.g. "LIB1" and "UR Gikondo"
    vector<Book> books;
    vector<Patron> patrons;
    vector<Transaction> transactions;
    int nextID = 1;

    int findBook(const string& isbn) const {
        for (int i = 0; i < (int)books.size(); ++i)
            if (books[i].getISBN() == isbn) return i;
        return -1;
    }
    int findPatron(const string& card) const {
        for (int i = 0; i < (int)patrons.size(); ++i)
            if (patrons[i].getCardNumber() == card) return i;
        return -1;
    }

public:
    Library(string libraryID, string libraryName) : id(libraryID), name(libraryName) {}

    string getID() const { return id; }
    string getName() const { return name; }
    int bookCount() const { return (int)books.size(); }
    int patronCount() const { return (int)patrons.size(); }
    bool isEmpty() const { return books.empty() && patrons.empty() && transactions.empty(); }

    // The folder where this library's files are kept, e.g. libraries/LIB1
    string folder() const { return DATA_FOLDER + "/" + id; }

    // ===== fstream: load everything from the text files in a folder =====
    void load(const string& dir) {
        ifstream bf(dir + "/" + BOOKS_FILE);
        string line;
        while (getline(bf, line)) {
            vector<string> f = split(trim(line), '|');   // ISBN|Title|Author|Year|Genre|Borrower
            if (f.size() < 5) continue;
            int g = atoi(f[4].c_str());
            if (g < 1 || g > 5) g = 1;
            books.emplace_back(f[0], f[1], f[2], atoi(f[3].c_str()), (Genre)g, f.size() > 5 ? f[5] : "");
        }
        ifstream pf(dir + "/" + PATRONS_FILE);
        while (getline(pf, line)) {
            vector<string> f = split(trim(line), '|');   // Name|Card|Fees
            if (f.size() < 3) continue;
            patrons.emplace_back(f[0], f[1], atoi(f[2].c_str()));
        }
        ifstream tf(dir + "/" + TRANSACTIONS_FILE);
        while (getline(tf, line)) {
            vector<string> f = split(trim(line), '|');   // ID|OUT or IN|ISBN|Title|Name|Card|dd/mm/yyyy
            if (f.size() < 7) continue;
            Date d{1, 1, 2000};
            sscanf(f[6].c_str(), "%d/%d/%d", &d.day, &d.month, &d.year);
            int id = atoi(f[0].c_str());
            transactions.emplace_back(id, f[1] == "OUT" ? Activity::Checkout : Activity::Checkin,
                                      f[2], f[3], f[4], f[5], d);
            if (id >= nextID) nextID = id + 1;
        }
    }

    // ===== fstream: save everything (called after every change) =====
    void save() const {
        CreateDirectoryA(DATA_FOLDER.c_str(), nullptr);   // makes the folders if they don't exist yet
        CreateDirectoryA(folder().c_str(), nullptr);
        ofstream bf(folder() + "/" + BOOKS_FILE);
        for (const Book& b : books)
            bf << b.getISBN() << '|' << b.getTitle() << '|' << b.getAuthor() << '|'
               << b.getCopyrightDate() << '|' << (int)b.getGenre() << '|' << b.getBorrower() << '\n';

        ofstream pf(folder() + "/" + PATRONS_FILE);
        for (const Patron& p : patrons)
            pf << p.getUsername() << '|' << p.getCardNumber() << '|' << p.getOwedFees() << '\n';

        ofstream tf(folder() + "/" + TRANSACTIONS_FILE);
        for (const Transaction& t : transactions)
            tf << t.getID() << '|' << (t.getActivity() == Activity::Checkout ? "OUT" : "IN") << '|'
               << t.getISBN() << '|' << t.getTitle() << '|' << t.getPatronName() << '|'
               << t.getCard() << '|' << t.getDate().toString() << '\n';
    }

    void addSampleData() {
        books.emplace_back("ISBN001", "Introduction to C++", "John Smith", 2022, Genre::Nonfiction);
        books.emplace_back("ISBN002", "The Great Adventure", "James Brown", 2020, Genre::Fiction);
        books.emplace_back("ISBN003", "Stories for Everyone", "Mary Jones", 2021, Genre::Children);
        books.emplace_back("ISBN004", "Monthly Science Digest", "Science Press", 2024, Genre::Periodical);
        books.emplace_back("ISBN005", "A Life of Courage", "Grace Uwase", 2019, Genre::Biography);
        books.emplace_back("ISBN006", "The Hidden River", "Eric Mugisha", 2023, Genre::Fiction);
        patrons.emplace_back("Robert", "CARD001", 0);
        patrons.emplace_back("Alice", "CARD002", 500);
    }

    // ===== Actions. Each returns "" on success, or an error message. =====
    string addBook(const string& isbn, const string& title, const string& author, int year, int genre) {
        if (isbn.empty() || title.empty() || author.empty()) return "Please fill in ISBN, title and author.";
        if (findBook(isbn) != -1) return "A book with ISBN " + isbn + " already exists.";
        int thisYear = today().year;
        if (year < 1000 || year > thisYear) return "The year must be between 1000 and " + to_string(thisYear) + ".";
        if (genre < 1 || genre > 5) return "Please choose a genre.";
        books.emplace_back(isbn, title, author, year, (Genre)genre);
        save();
        return "";
    }

    string addPatron(const string& name, const string& card, int fees) {
        if (name.empty() || card.empty()) return "Please fill in the name and card number.";
        if (findPatron(card) != -1) return "Card number " + card + " is already used.";
        if (fees < 0) return "Fees cannot be negative.";
        patrons.emplace_back(name, card, fees);
        save();
        return "";
    }

    string updateFees(const string& card, int amount) {
        int pi = findPatron(card);
        if (pi == -1) return "Member not found.";
        if (amount < 0) return "Fees cannot be negative.";
        patrons[pi].setFees(amount);
        save();
        return "";
    }

    string checkout(const string& isbn, const string& card, Date d, int& receiptID) {
        int bi = findBook(isbn), pi = findPatron(card);
        if (bi == -1) return "Book not found.";
        if (pi == -1) return "Please choose a member.";
        if (patrons[pi].owesFees())
            return patrons[pi].getUsername() + " owes RWF " + to_string(patrons[pi].getOwedFees())
                   + ". Fees must be paid before borrowing.";
        if (!books[bi].checkOut(card)) return "This book is already borrowed.";
        receiptID = nextID;
        transactions.emplace_back(nextID++, Activity::Checkout, isbn, books[bi].getTitle(),
                                  patrons[pi].getUsername(), card, d);
        save();
        return "";
    }

    // The return is recorded for the member who actually borrowed the book
    string checkin(const string& isbn, Date d, int& receiptID) {
        int bi = findBook(isbn);
        if (bi == -1) return "Book not found.";
        if (!books[bi].isCheckedOut()) return "This book is not borrowed.";
        string card = books[bi].getBorrower();
        int pi = findPatron(card);
        string name = (pi == -1) ? "Unknown member" : patrons[pi].getUsername();
        books[bi].checkIn();
        receiptID = nextID;
        transactions.emplace_back(nextID++, Activity::Checkin, isbn, books[bi].getTitle(), name, card, d);
        save();
        return "";
    }

    // Suggests the next free card number, e.g. CARD003
    string nextCardNumber() const {
        for (int n = (int)patrons.size() + 1; ; n++) {
            ostringstream c;
            c << "CARD" << setfill('0') << setw(3) << n;
            if (findPatron(c.str()) == -1) return c.str();
        }
    }

    // ===== Everything the page needs, as JSON =====
    // librariesList = the list of all libraries (for the library switcher on the page)
    string toJson(const string& error, const string& message, int receiptID, const string& librariesList) const {
        int available = 0, borrowed = 0, debtors = 0, totalFees = 0;
        for (const Book& b : books) b.isCheckedOut() ? ++borrowed : ++available;
        for (const Patron& p : patrons) if (p.owesFees()) { ++debtors; totalFees += p.getOwedFees(); }

        stringstream ss;
        ss << "{\"error\":\"" << jsonEscape(error) << "\",\"message\":\"" << jsonEscape(message) << "\""
           << ",\"receipt\":" << receiptID
           << ",\"library\":\"" << jsonEscape(id) << "\",\"libraryName\":\"" << jsonEscape(name) << "\""
           << ",\"libraries\":" << librariesList
           << ",\"today\":\"" << today().year << "-" << setfill('0') << setw(2) << today().month
           << "-" << setw(2) << today().day << setfill(' ') << "\""
           << ",\"nextCard\":\"" << nextCardNumber() << "\""
           << ",\"stats\":{\"books\":" << books.size() << ",\"available\":" << available
           << ",\"borrowed\":" << borrowed << ",\"patrons\":" << patrons.size()
           << ",\"debtors\":" << debtors << ",\"fees\":" << totalFees
           << ",\"transactions\":" << transactions.size() << "}";

        ss << ",\"books\":[";
        for (size_t i = 0; i < books.size(); i++) {
            const Book& b = books[i];
            int pi = b.isCheckedOut() ? findPatron(b.getBorrower()) : -1;
            if (i) ss << ",";
            ss << "{\"isbn\":\"" << jsonEscape(b.getISBN()) << "\",\"title\":\"" << jsonEscape(b.getTitle())
               << "\",\"author\":\"" << jsonEscape(b.getAuthor()) << "\",\"year\":" << b.getCopyrightDate()
               << ",\"genre\":\"" << genreName(b.getGenre()) << "\",\"borrowed\":" << (b.isCheckedOut() ? "true" : "false")
               << ",\"borrowerCard\":\"" << jsonEscape(b.getBorrower())
               << "\",\"borrowerName\":\"" << (pi == -1 ? "" : jsonEscape(patrons[pi].getUsername())) << "\"}";
        }

        ss << "],\"patrons\":[";
        for (size_t i = 0; i < patrons.size(); i++) {
            const Patron& p = patrons[i];
            if (i) ss << ",";
            ss << "{\"name\":\"" << jsonEscape(p.getUsername()) << "\",\"card\":\"" << jsonEscape(p.getCardNumber())
               << "\",\"fees\":" << p.getOwedFees() << ",\"books\":[";
            bool first = true;
            for (const Book& b : books)
                if (b.getBorrower() == p.getCardNumber()) {
                    ss << (first ? "" : ",") << "\"" << jsonEscape(b.getTitle()) << "\"";
                    first = false;
                }
            ss << "]}";
        }

        ss << "],\"transactions\":[";
        for (int i = (int)transactions.size() - 1; i >= 0; i--) {   // newest first
            const Transaction& t = transactions[i];
            ss << "{\"id\":" << t.getID() << ",\"activity\":\""
               << (t.getActivity() == Activity::Checkout ? "Borrowed" : "Returned")
               << "\",\"isbn\":\"" << jsonEscape(t.getISBN()) << "\",\"title\":\"" << jsonEscape(t.getTitle())
               << "\",\"patron\":\"" << jsonEscape(t.getPatronName()) << "\",\"card\":\"" << jsonEscape(t.getCard())
               << "\",\"date\":\"" << t.getDate().toString() << "\"}" << (i > 0 ? "," : "");
        }
        ss << "]}";
        return ss.str();
    }
};

// ------------------------------------------------------------
// ALL THE LIBRARIES  (UR Gikondo, UR Nyarugenge, ...)
// ------------------------------------------------------------
vector<Library> libraries;

void saveLibraryList() {
    ofstream f(LIBRARIES_FILE);
    for (const Library& l : libraries) f << l.getID() << '|' << l.getName() << '\n';
}

void loadLibraries() {
    ifstream f(LIBRARIES_FILE);
    string line;
    while (getline(f, line)) {
        vector<string> p = split(trim(line), '|');   // ID|Name
        if (p.size() < 2) continue;
        libraries.emplace_back(p[0], p[1]);
        libraries.back().load(libraries.back().folder());
    }
    if (!libraries.empty()) return;

    // First run: create the two UR libraries.
    // Data saved by the old one-library version (books.txt... next to the server) goes to UR Gikondo.
    libraries.emplace_back("LIB1", "UR Gikondo");
    libraries.back().load(".");
    if (libraries.back().isEmpty()) libraries.back().addSampleData();
    libraries.emplace_back("LIB2", "UR Nyarugenge");   // starts empty
    for (const Library& l : libraries) l.save();
    saveLibraryList();
    cout << "First run: created the libraries UR Gikondo and UR Nyarugenge." << endl;
}

// The library with this ID, or the first one if the ID is missing or unknown
Library& findLibrary(const string& id) {
    for (Library& l : libraries)
        if (l.getID() == id) return l;
    return libraries[0];
}

// Adds a new, empty library. Returns "" on success, or an error message.
string addLibrary(const string& name, string& newID) {
    if (name.empty()) return "Please type the library's name.";
    for (const Library& l : libraries)
        if (upper(l.getName()) == upper(name)) return "A library called " + l.getName() + " already exists.";

    // first free ID: LIB1, LIB2, LIB3...
    for (int n = 1; ; n++) {
        newID = "LIB" + to_string(n);
        bool used = false;
        for (const Library& l : libraries) if (l.getID() == newID) used = true;
        if (!used) break;
    }
    libraries.emplace_back(newID, name);
    libraries.back().save();
    saveLibraryList();
    return "";
}

string librariesJson() {
    stringstream ss;
    ss << "[";
    for (size_t i = 0; i < libraries.size(); i++) {
        const Library& l = libraries[i];
        if (i) ss << ",";
        ss << "{\"id\":\"" << jsonEscape(l.getID()) << "\",\"name\":\"" << jsonEscape(l.getName())
           << "\",\"books\":" << l.bookCount() << ",\"patrons\":" << l.patronCount() << "}";
    }
    ss << "]";
    return ss.str();
}

// ------------------------------------------------------------
// READING VALUES FROM THE URL  e.g. /borrow?isbn=ISBN001&card=CARD001
// ------------------------------------------------------------
string urlDecode(const string& s) {
    string out;
    for (size_t i = 0; i < s.size(); i++) {
        if (s[i] == '+') out += ' ';
        else if (s[i] == '%' && i + 2 < s.size()) {
            out += (char)strtol(s.substr(i + 1, 2).c_str(), nullptr, 16);
            i += 2;
        }
        else out += s[i];
    }
    return out;
}

string getParam(const string& path, const string& key) {
    size_t q = path.find('?');
    if (q == string::npos) return "";
    stringstream query(path.substr(q + 1));
    string pair;
    while (getline(query, pair, '&')) {
        size_t eq = pair.find('=');
        if (eq != string::npos && pair.substr(0, eq) == key)
            return urlDecode(pair.substr(eq + 1));
    }
    return "";
}

// A whole number from the URL, or -1 if it is not a valid number
int getNumber(const string& path, const string& key) {
    string v = trim(getParam(path, key));
    if (v.empty() || v.size() > 9) return -1;
    for (char ch : v) if (!isdigit((unsigned char)ch)) return -1;
    return atoi(v.c_str());
}

// ------------------------------------------------------------
// TINY HTTP SERVER  (receives clicks from the web page)
// ------------------------------------------------------------
string readFile(const string& path) {
    ifstream f(path, ios::binary);
    stringstream ss;
    ss << f.rdbuf();
    return ss.str();
}

void sendResponse(SOCKET client, const string& type, const string& body) {
    stringstream res;
    res << "HTTP/1.1 200 OK\r\n"
        << "Content-Type: " << type << "; charset=utf-8\r\n"
        << "Content-Length: " << body.size() << "\r\n"
        << "Connection: close\r\n\r\n"
        << body;
    string s = res.str();
    send(client, s.c_str(), (int)s.size(), 0);
}

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET server = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);   // only this computer
    addr.sin_port = htons(PORT);

    if (bind(server, (sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR) {
        cout << "Port " << PORT << " is busy. Close the other program and try again." << endl;
        return 1;
    }
    listen(server, 10);

    loadLibraries();

    cout << "Library server running!" << endl;
    cout << "Open http://localhost:" << PORT << " in your browser." << endl;
    for (const Library& l : libraries)
        cout << "  " << l.getName() << ": " << l.bookCount() << " books, " << l.patronCount()
             << " members (saved in " << l.folder() << ")" << endl;
    cout << "(Press Ctrl+C here to stop)" << endl;

    while (true) {
        SOCKET client = accept(server, nullptr, nullptr);
        if (client == INVALID_SOCKET) continue;

        // Browsers sometimes open a connection and send nothing.
        // Wait at most half a second so the server never gets stuck on one.
        DWORD timeoutMs = 500;
        setsockopt(client, SOL_SOCKET, SO_RCVTIMEO, (const char*)&timeoutMs, sizeof(timeoutMs));

        char buffer[8192] = {0};
        if (recv(client, buffer, sizeof(buffer) - 1, 0) <= 0) {
            closesocket(client);
            continue;
        }

        string method, path;
        stringstream(buffer) >> method >> path;
        string route = path.substr(0, path.find('?'));
        cout << method << " " << path << endl;

        string error, message;
        int receipt = 0;
        bool isAction = true;

        // Which library the page is working with: /borrow?lib=LIB2&isbn=...
        string libID = getParam(path, "lib");
        if (route == "/addLibrary") {
            string name = clean(getParam(path, "name"), 40), newID;
            error = addLibrary(name, newID);
            if (error.empty()) { libID = newID; message = name + " was added."; }
        }
        Library& library = findLibrary(libID);   // (taken after adding, so the list doesn't move under it)

        if (route == "/" || route == "/index.html") {
            sendResponse(client, "text/html", readFile("index.html")); isAction = false;
        }
        else if (route == "/style.css") {
            sendResponse(client, "text/css", readFile("style.css")); isAction = false;
        }
        else if (route == "/script.js") {
            sendResponse(client, "text/javascript", readFile("script.js")); isAction = false;
        }
        // Pictures: only .svg files inside the images folder
        else if (route.rfind("/images/", 0) == 0 && route.find("..") == string::npos
                 && route.size() > 4 && route.substr(route.size() - 4) == ".svg") {
            sendResponse(client, "image/svg+xml", readFile(route.substr(1))); isAction = false;
        }
        else if (route == "/data") {
            // nothing to change, just send everything
        }
        else if (route == "/addLibrary") {
            // already done above
        }
        else if (route == "/addBook") {
            string isbn = upper(clean(getParam(path, "isbn"), 20));
            string title = clean(getParam(path, "title"), 60);
            error = library.addBook(isbn, title, clean(getParam(path, "author"), 40),
                                    getNumber(path, "year"), getNumber(path, "genre"));
            if (error.empty()) message = "\"" + title + "\" was added to the library.";
        }
        else if (route == "/addPatron") {
            string name = clean(getParam(path, "name"), 30);
            int fees = getParam(path, "fees").empty() ? 0 : getNumber(path, "fees");
            error = library.addPatron(name, upper(clean(getParam(path, "card"), 20)), fees);
            if (error.empty()) message = name + " is now a member.";
        }
        else if (route == "/fees") {
            error = library.updateFees(upper(clean(getParam(path, "card"), 20)), getNumber(path, "amount"));
            if (error.empty()) message = "Fees updated.";
        }
        else if (route == "/borrow") {
            Date d;
            if (!parseDate(getParam(path, "date"), d)) error = "Please choose a valid date.";
            else error = library.checkout(upper(getParam(path, "isbn")), upper(getParam(path, "card")), d, receipt);
            if (error.empty()) message = "Book borrowed.";
        }
        else if (route == "/return") {
            Date d;
            if (!parseDate(getParam(path, "date"), d)) error = "Please choose a valid date.";
            else error = library.checkin(upper(getParam(path, "isbn")), d, receipt);
            if (error.empty()) message = "Book returned.";
        }
        else {
            sendResponse(client, "application/json", "{\"error\":\"Unknown request\"}"); isAction = false;
        }

        if (isAction)
            sendResponse(client, "application/json", library.toJson(error, message, receipt, librariesJson()));

        closesocket(client);
    }
}
