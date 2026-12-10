// Tic Tac Toe - C++ BACKEND
// The game rules live here (same logic as tic_tac_toe.cpp).
// Instead of cin/cout, the game talks to a web page over HTTP.
//
// Features:
//   - Two modes: "multi" (two players) and "solo" (you vs an Easy computer)
//   - Fairness: the starting player switches every game (X, then O, then X...)
//   - Every finished game is saved to history.txt using fstream
//
// Files:  index.html (page), style.css (look), script.js (behaviour), history.txt (results)
//
// Build:  g++ server.cpp -o server.exe -lws2_32
// Run:    server.exe   then open http://localhost:8080 in your browser

#include <winsock2.h>
#include <ws2tcpip.h>
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <cstdlib>
#include <ctime>
using namespace std;

const string HISTORY_FILE = "history.txt";

// ------------------------------------------------------------
// 1. GAME LOGIC  (no cin / cout - just data and rules)
// ------------------------------------------------------------
class TicTacToe {
public:
    char board[3][3];
    char currentPlayer;
    char starter;     // who started this game: 'X' or 'O'
    char winner;      // 'X', 'O' or ' ' (no winner yet)
    int  moves;
    int  winLine[3];  // the 3 winning squares (0-8), so the page can highlight them
    string mode;      // "multi" or "solo"
    string nameX, nameO;
    int  lastComputerMove;  // square the computer just played (-1 = none)
    bool firstGame;         // true until the first game has been started

    TicTacToe() {
        mode = "multi";
        nameX = "Player 1";
        nameO = "Player 2";
        starter = 'X';
        firstGame = true;
        reset();
    }

    // Called from the start popup: set the mode and names, then begin a game
    void start(const string& newMode, const string& x, const string& o) {
        mode  = (newMode == "solo") ? "solo" : "multi";
        nameX = x.empty() ? "Player 1" : x;
        nameO = (mode == "solo") ? "Computer" : (o.empty() ? "Player 2" : o);
        nextGame();
    }

    // FAIRNESS: the starting player switches every game, in both modes.
    // If X started the last game, O starts this one (and the other way round).
    void nextGame() {
        if (firstGame) {
            starter = 'X';          // the very first game: X starts
            firstGame = false;
        } else {
            starter = (starter == 'X') ? 'O' : 'X';
        }
        reset();
    }

    void reset() {
        char start = '1';
        for (int r = 0; r < 3; r++)
            for (int c = 0; c < 3; c++)
                board[r][c] = start++;
        currentPlayer = starter;
        winner = ' ';
        moves = 0;
        lastComputerMove = -1;
    }

    bool isOver() { return winner != ' ' || moves == 9; }

    // Returns an error message, or "" if the move was OK
    string play(int position) {
        if (isOver())                       return "Game is over. Press New Game.";
        if (position < 1 || position > 9)   return "Invalid position!";
        if (mode == "solo" && currentPlayer == 'O')
                                            return "Wait, it's the computer's turn!";

        int r = (position - 1) / 3;
        int c = (position - 1) % 3;
        if (board[r][c] == 'X' || board[r][c] == 'O')
            return "Tile is full, try another position!";

        placeMark(position - 1);
        return "";
    }

    // EASY computer: picks a random empty square
    string computerPlays() {
        if (mode != "solo" || currentPlayer != 'O' || isOver())
            return "It's not the computer's turn.";

        vector<int> empty;
        for (int i = 0; i < 9; i++)
            if (cell(i) != 'X' && cell(i) != 'O')
                empty.push_back(i);

        int choice = empty[rand() % empty.size()];
        placeMark(choice);
        lastComputerMove = choice;
        return "";
    }

    // Turns the game state into JSON so JavaScript can read it
    string toJson(const string& error = "") {
        stringstream ss;
        ss << "{\"board\":\"";
        for (int i = 0; i < 9; i++) ss << cell(i);
        ss << "\",\"current\":\"" << currentPlayer << "\""
           << ",\"starter\":\"" << starter << "\""
           << ",\"mode\":\"" << mode << "\""
           << ",\"winner\":\"" << (winner == ' ' ? "" : string(1, winner)) << "\""
           << ",\"tie\":" << ((winner == ' ' && moves == 9) ? "true" : "false")
           << ",\"computerMove\":" << lastComputerMove
           << ",\"line\":[";
        if (winner != ' ')
            ss << winLine[0] << "," << winLine[1] << "," << winLine[2];
        ss << "],\"error\":\"" << error << "\"}";
        return ss.str();
    }

private:
    void placeMark(int i) {
        board[i / 3][i % 3] = currentPlayer;
        moves++;
        checkWinner();
        if (isOver())
            saveResult();                  // game just ended -> write it to the file
        else
            currentPlayer = (currentPlayer == 'X') ? 'O' : 'X';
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

        string result;
        if (winner == 'X')      result = "Winner: " + nameX + " (X)";
        else if (winner == 'O') result = "Winner: " + nameO + " (O)";
        else                    result = "Tie";

        file << when << " | "
             << (mode == "solo" ? "Solo (Easy)" : "Multiplayer") << " | "
             << nameX << " (X) vs " << nameO << " (O) | "
             << result << endl;

        cout << "Saved result to " << HISTORY_FILE << ": " << result << endl;
    }

    bool same(char a, char b, char c) {
        return (a == 'X' || a == 'O') && a == b && b == c;
    }

    // All 8 ways to win, as square numbers 0-8 (0 = top-left, 8 = bottom-right)
    void checkWinner() {
        const int lines[8][3] = {
            {0,1,2}, {3,4,5}, {6,7,8},   // rows
            {0,3,6}, {1,4,7}, {2,5,8},   // columns
            {0,4,8}, {2,4,6}             // diagonals
        };
        for (int i = 0; i < 8; i++) {
            char a = cell(lines[i][0]), b = cell(lines[i][1]), c = cell(lines[i][2]);
            if (same(a, b, c)) {
                winner = a;
                for (int k = 0; k < 3; k++) winLine[k] = lines[i][k];
                return;
            }
        }
    }

    char cell(int i) { return board[i / 3][i % 3]; }
};

// ------------------------------------------------------------
// 2. HISTORY: read history.txt back (fstream again, but reading)
// ------------------------------------------------------------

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

// Returns the last `count` games, newest first, as a JSON list
string historyJson(int count) {
    ifstream file(HISTORY_FILE);
    vector<string> lines;
    string line;
    while (getline(file, line))
        if (!line.empty()) lines.push_back(line);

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
// 3. READING VALUES FROM THE URL  e.g. /start?mode=solo&x=Ana
// ------------------------------------------------------------

// Turns "Ana%20Bob" into "Ana Bob"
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
string cleanName(string name) {
    string out;
    for (char ch : name)
        if (ch != '|' && ch != '"' && ch != '\\' && ch != '\n' && ch != '\r')
            out += ch;
    if (out.size() > 20) out = out.substr(0, 20);
    return out;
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
    srand((unsigned)time(nullptr));   // so the computer's random moves differ each run

    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET server = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);   // only this computer
    addr.sin_port = htons(8080);

    if (bind(server, (sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR) {
        cout << "Port 8080 is busy. Close the other program and try again." << endl;
        return 1;
    }
    listen(server, 10);

    cout << "Tic Tac Toe server running!" << endl;
    cout << "Open http://localhost:8080 in your browser." << endl;
    cout << "Game results are saved in " << HISTORY_FILE << endl;
    cout << "(Press Ctrl+C here to stop)" << endl;

    TicTacToe game;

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

        // First line looks like:  "POST /move?pos=5 HTTP/1.1"
        string method, path;
        stringstream(buffer) >> method >> path;
        string route = path.substr(0, path.find('?'));   // "/move?pos=5" -> "/move"
        cout << method << " " << path << endl;

        // The 3 frontend files: HTML (structure), CSS (look), JS (behaviour)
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
        else if (route == "/start") {        // from the start popup
            game.start(getParam(path, "mode"),
                       cleanName(getParam(path, "x")),
                       cleanName(getParam(path, "o")));
            sendResponse(client, "application/json", game.toJson());
        }
        else if (route == "/move") {         // a player clicked a square
            int pos = atoi(getParam(path, "pos").c_str());
            string error = game.play(pos);
            sendResponse(client, "application/json", game.toJson(error));
        }
        else if (route == "/computer") {     // solo mode: computer's turn
            string error = game.computerPlays();
            sendResponse(client, "application/json", game.toJson(error));
        }
        else if (route == "/reset") {        // New Game / Play Again
            game.nextGame();
            sendResponse(client, "application/json", game.toJson());
        }
        else if (route == "/history") {      // last 15 games from history.txt
            sendResponse(client, "application/json", historyJson(15));
        }
        else {
            sendResponse(client, "application/json", "{\"error\":\"Unknown request\"}");
        }

        closesocket(client);
    }
}
