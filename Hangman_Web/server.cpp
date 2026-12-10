// Hangman - C++ BACKEND
// The game rules live here (same rules as Hangman.cpp: 8 wrong guesses).
// Instead of cin/cout, the game talks to a web page over HTTP.
//
// Features:
//   - Play alone: the word is picked at random from words.txt (read with fstream)
//   - Two players: one player types the secret word, the other one guesses it.
//     Fairness: the players swap roles every round.
//   - Each player chooses male / female / rather not say, and the drawing
//     on the gallows matches the player who is guessing.
//   - Every finished round is saved to history.txt (written with fstream)
//
// Files:  index.html, style.css, script.js, images/  (the page)
//         words.txt   (word list for playing alone - edit it to add words)
//         history.txt (results, created automatically)
//
// Build:  g++ server.cpp -o hangman.exe -lws2_32
// Run:    hangman.exe   then open http://localhost:8081 in your browser

#include <winsock2.h>
#include <ws2tcpip.h>
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <cstdlib>
#include <ctime>
#include <cctype>
using namespace std;

const string WORDS_FILE   = "words.txt";
const string HISTORY_FILE = "history.txt";
const int    MAX_WRONG    = 8;      // same as the console game
const int    PORT         = 8081;   // Tic Tac Toe uses 8080, so both can run together

struct Player {
    string name;
    string gender;   // "male", "female" or "neutral" (rather not say)
};

// Removes spaces at the start and the end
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

// A word may only have letters A-Z and spaces, and must have at least 2 letters
bool validWord(const string& w) {
    if (w.size() > 20) return false;
    int letters = 0;
    for (char ch : w) {
        if (ch >= 'A' && ch <= 'Z') letters++;
        else if (ch != ' ') return false;
    }
    return letters >= 2;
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

// ------------------------------------------------------------
// 1. GAME LOGIC  (no cin / cout - just data and rules)
// ------------------------------------------------------------
class Hangman {
public:
    string mode;        // "solo" or "multi"
    Player players[2];  // players[0] = Player 1, players[1] = Player 2
    int    setter;      // two players: who types the word (0 or 1)
    string phase;       // "idle", "word" (waiting for the secret word), "playing", "won", "lost"
    string word;        // the secret word (never sent to the page until the round ends)
    string hint;
    string used;        // letters already guessed
    int    wrong;
    bool   firstRound;

    Hangman() {
        mode = "solo";
        players[0] = {"Player 1", "neutral"};
        players[1] = {"Player 2", "neutral"};
        setter = 0;
        phase = "idle";     // nothing started yet
        wrong = 0;
        firstRound = true;
    }

    // Who is guessing right now
    int guesser() { return (mode == "solo") ? 0 : 1 - setter; }

    // From the start popup
    string start(const string& newMode, const Player& p1, const Player& p2) {
        mode = (newMode == "multi") ? "multi" : "solo";
        players[0] = p1;
        players[1] = p2;
        firstRound = true;
        return nextRound();
    }

    // A new round. Solo: random word from words.txt. Two players: swap roles.
    string nextRound() {
        used = "";
        wrong = 0;
        word = "";
        hint = "";

        if (mode == "solo") {
            firstRound = false;
            return pickWordFromFile();
        }

        // FAIRNESS: Player 1 sets the first word, then the roles swap every round
        setter = firstRound ? 0 : 1 - setter;
        firstRound = false;
        phase = "word";
        return "";
    }

    // Two players: the setter typed the secret word
    string setWord(const string& typed) {
        if (mode != "multi" || phase != "word") return "It's not time to choose a word.";
        string w = upper(trim(typed));
        if (!validWord(w)) return "Use only letters (2 to 20), for example: BANANA";
        word = w;
        hint = "Chosen by " + players[setter].name;
        phase = "playing";
        return "";
    }

    // The guesser picked a letter
    string guess(char letter) {
        if (phase != "playing") return "The round is not running.";
        letter = (char)toupper((unsigned char)letter);
        if (letter < 'A' || letter > 'Z') return "Please choose a letter A-Z.";
        if (used.find(letter) != string::npos) return string("You already tried ") + letter + "!";

        used += letter;
        if (word.find(letter) == string::npos)
            wrong++;

        if (hasWon())              { phase = "won";  saveResult(); }
        else if (wrong >= MAX_WRONG) { phase = "lost"; saveResult(); }
        return "";
    }

    bool isOver() { return phase == "won" || phase == "lost"; }

    // "_ A _ _" style: letters not guessed yet become '_' (spaces stay spaces)
    string masked() {
        string out;
        for (char ch : word) {
            if (ch == ' ' || used.find(ch) != string::npos || isOver()) out += ch;
            else out += '_';
        }
        return out;
    }

    string toJson(const string& error = "") {
        stringstream ss;
        ss << "{\"mode\":\"" << mode << "\""
           << ",\"phase\":\"" << phase << "\""
           << ",\"masked\":\"" << masked() << "\""
           << ",\"word\":\"" << (isOver() ? word : "") << "\""   // hidden until the end
           << ",\"hint\":\"" << jsonEscape(hint) << "\""
           << ",\"used\":\"" << used << "\""
           << ",\"wrong\":" << wrong
           << ",\"maxWrong\":" << MAX_WRONG
           << ",\"setter\":" << setter
           << ",\"guesser\":" << guesser()
           << ",\"players\":[";
        for (int i = 0; i < 2; i++) {
            if (i) ss << ",";
            ss << "{\"name\":\"" << jsonEscape(players[i].name)
               << "\",\"gender\":\"" << players[i].gender << "\"}";
        }
        ss << "],\"error\":\"" << jsonEscape(error) << "\"}";
        return ss.str();
    }

private:
    bool hasWon() {
        for (char ch : word)
            if (ch != ' ' && used.find(ch) == string::npos) return false;
        return true;
    }

    // ---------- fstream: read words.txt ----------
    // Lines starting with # are categories, every other line is a word.
    string pickWordFromFile() {
        ifstream file(WORDS_FILE);
        if (!file) return "Could not open " + WORDS_FILE + ". Put it next to hangman.exe.";

        vector<string> words, categories;
        string line, category = "General";
        while (getline(file, line)) {
            line = trim(line);
            if (line.empty()) continue;
            if (line[0] == '#') { category = trim(line.substr(1)); continue; }
            string w = upper(line);
            if (validWord(w)) {
                words.push_back(w);
                categories.push_back(category);
            }
        }
        if (words.empty()) return WORDS_FILE + " has no valid words.";

        static string lastWord;
        int i = rand() % words.size();
        if (words.size() > 1 && words[i] == lastWord)    // don't repeat the same word twice in a row
            i = (i + 1) % words.size();
        lastWord = words[i];

        word = words[i];
        hint = categories[i];
        phase = "playing";
        return "";
    }

    // ---------- fstream: append one line to history.txt ----------
    void saveResult() {
        ofstream file(HISTORY_FILE, ios::app);   // ios::app = add to the end, keep old lines
        if (!file) {
            cout << "Could not open " << HISTORY_FILE << endl;
            return;
        }

        time_t now = time(nullptr);
        char when[20];
        strftime(when, sizeof(when), "%Y-%m-%d %H:%M", localtime(&now));

        string g = players[guesser()].name;
        string details, result;
        if (mode == "solo") {
            details = g + " guessed " + word + " (" + hint + ")";
            result  = (phase == "won") ? "Won with " + to_string(wrong) + " mistakes" : "Lost";
        } else {
            string s = players[setter].name;
            details = s + " chose " + word + ", " + g + " guessed";
            result  = (phase == "won") ? g + " won with " + to_string(wrong) + " mistakes"
                                       : s + " won, " + g + " was hanged";
        }

        file << when << " | " << (mode == "solo" ? "Solo" : "Two players") << " | "
             << details << " | " << result << endl;
        cout << "Saved result to " << HISTORY_FILE << ": " << result << endl;
    }
};

// ------------------------------------------------------------
// 2. HISTORY: read history.txt back (fstream again, but reading)
// ------------------------------------------------------------
string historyJson(int count) {
    ifstream file(HISTORY_FILE);
    vector<string> lines;
    string line;
    while (getline(file, line))
        if (!trim(line).empty()) lines.push_back(line);

    stringstream ss;
    ss << "{\"total\":" << lines.size() << ",\"games\":[";
    int shown = 0;
    for (int i = (int)lines.size() - 1; i >= 0 && shown < count; i--, shown++) {
        if (shown > 0) ss << ",";
        ss << "\"" << jsonEscape(lines[i]) << "\"";
    }
    ss << "]}";
    return ss.str();
}

// ------------------------------------------------------------
// 3. READING VALUES FROM THE URL  e.g. /start?mode=solo&n1=Ana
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

// Keeps names short and removes characters that would break the history file
string cleanName(const string& name, const string& fallback) {
    string out;
    for (char ch : name)
        if (ch != '|' && ch != '"' && ch != '\\' && ch != '\n' && ch != '\r')
            out += ch;
    out = trim(out);
    if (out.size() > 20) out = out.substr(0, 20);
    return out.empty() ? fallback : out;
}

string cleanGender(const string& g) {
    return (g == "male" || g == "female") ? g : "neutral";
}

// ------------------------------------------------------------
// 4. TINY HTTP SERVER  (receives clicks from the web page)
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
    srand((unsigned)time(nullptr));   // different random words each run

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

    cout << "Hangman server running!" << endl;
    cout << "Open http://localhost:" << PORT << " in your browser." << endl;
    cout << "Words for solo play come from " << WORDS_FILE
         << ", results are saved in " << HISTORY_FILE << endl;
    cout << "(Press Ctrl+C here to stop)" << endl;

    Hangman game;

    while (true) {
        SOCKET client = accept(server, nullptr, nullptr);
        if (client == INVALID_SOCKET) continue;

        // Browsers sometimes open a connection and send nothing.
        // Wait at most half a second so the server never gets stuck on one.
        DWORD timeoutMs = 500;
        setsockopt(client, SOL_SOCKET, SO_RCVTIMEO, (const char*)&timeoutMs, sizeof(timeoutMs));

        char buffer[4096] = {0};
        if (recv(client, buffer, sizeof(buffer) - 1, 0) <= 0) {
            closesocket(client);
            continue;
        }

        // First line looks like:  "POST /guess?l=A HTTP/1.1"
        string method, path;
        stringstream(buffer) >> method >> path;
        string route = path.substr(0, path.find('?'));

        // never print the secret word in this window - the guesser might see it
        cout << method << " " << (route == "/word" ? "/word (hidden)" : path) << endl;

        if (route == "/" || route == "/index.html") {
            sendResponse(client, "text/html", readFile("index.html"));
        }
        else if (route == "/style.css") {
            sendResponse(client, "text/css", readFile("style.css"));
        }
        else if (route == "/script.js") {
            sendResponse(client, "text/javascript", readFile("script.js"));
        }
        // Pictures: only .svg files inside the images folder
        else if (route.rfind("/images/", 0) == 0 && route.find("..") == string::npos
                 && route.size() > 4 && route.substr(route.size() - 4) == ".svg") {
            sendResponse(client, "image/svg+xml", readFile(route.substr(1)));
        }
        else if (route == "/state") {
            sendResponse(client, "application/json", game.toJson());
        }
        else if (route == "/start") {          // from the start popup
            Player p1 = { cleanName(getParam(path, "n1"), "Player 1"), cleanGender(getParam(path, "g1")) };
            Player p2 = { cleanName(getParam(path, "n2"), "Player 2"), cleanGender(getParam(path, "g2")) };
            string error = game.start(getParam(path, "mode"), p1, p2);
            sendResponse(client, "application/json", game.toJson(error));
        }
        else if (route == "/word") {           // two players: the secret word
            string error = game.setWord(getParam(path, "w"));
            sendResponse(client, "application/json", game.toJson(error));
        }
        else if (route == "/guess") {          // a letter was clicked or typed
            string l = getParam(path, "l");
            string error = game.guess(l.empty() ? ' ' : l[0]);
            sendResponse(client, "application/json", game.toJson(error));
        }
        else if (route == "/next") {           // Play Again
            string error = game.nextRound();
            sendResponse(client, "application/json", game.toJson(error));
        }
        else if (route == "/history") {        // last 15 rounds from history.txt
            sendResponse(client, "application/json", historyJson(15));
        }
        else {
            sendResponse(client, "application/json", "{\"error\":\"Unknown request\"}");
        }

        closesocket(client);
    }
}
