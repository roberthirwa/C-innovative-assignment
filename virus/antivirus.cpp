#include <iostream>
#include <fstream>
#include <string>
#include <cstdlib>
using namespace std;

int main() {
    string batPath = "C:\\AV_LAB\\payload.bat";

    ifstream file(batPath);
    if (!file) {
        cout << "[AV] No threat file found. System clean.\n";
        return 0;
    }

    // DETECTION: scan for a known-bad signature
    string line;
    bool infected = false;
    while (getline(file, line)) {
        if (line.find("shutdown") != string::npos)
            infected = true;
    }
    file.close();

    if (infected) {
        cout << "[AV] THREAT DETECTED in " << batPath << "\n";
        cout << "[AV] Signature match: 'shutdown' command.\n";

        system("shutdown /a");                  // cancel pending shutdown
        cout << "[AV] Pending shutdown aborted.\n";

        if (remove(batPath.c_str()) == 0)       // delete the threat
            cout << "[AV] Threat removed.\n";
        else
            cout << "[AV] Could not remove (run as administrator?).\n";
    } else {
        cout << "[AV] File scanned, no known signature. Clean.\n";
    }
    return 0;
}