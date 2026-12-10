
#include <iostream>
#include <fstream>
#include <string>
#include <cstdlib>
#include <filesystem>
#include <algorithm>

using namespace std;
namespace fs = std::filesystem;

// Check a file for a known test signature
bool scanFile(const fs::path& filePath) {

    ifstream file(filePath);

    if (!file.is_open()) {
        cout << "[ERROR] Cannot read: "
             << filePath.string() << endl;
        return false;
    }

    string line;

    while (getline(file, line)) {

        // Convert line to lowercase
        transform(line.begin(), line.end(),
                  line.begin(), ::tolower);

        if (line.find("shutdown") != string::npos) {
            return true;
        }
    }

    return false;
}

// Scan the AV laboratory test file
void scanLabFile() {

    string batPath = "C:\\AV_LAB\\payload.bat";

    cout << "\n========== LAB FILE SCAN ==========\n";

    if (!fs::exists(batPath)) {
        cout << "[AV] No lab test file found.\n";
        return;
    }

    if (scanFile(batPath)) {

        cout << "[WARNING] Test signature detected!\n";
        cout << "[AV] File: " << batPath << endl;

        // Only cancel a pending shutdown in the lab
        cout << "[AV] Attempting to cancel pending shutdown.\n";
        system("shutdown /a");

    } else {

        cout << "[AV] No known signature detected.\n";
    }
}

// Scan Windows Startup folder
void scanStartupFolder() {

    cout << "\n========== STARTUP FOLDER SCAN ==========\n";

    char* appdata = getenv("APPDATA");

    if (appdata == nullptr) {
        cout << "[ERROR] Cannot locate APPDATA.\n";
        return;
    }

    fs::path startupPath =
        fs::path(appdata) /
        "Microsoft/Windows/Start Menu/Programs/Startup";

    if (!fs::exists(startupPath)) {
        cout << "[ERROR] Startup folder not found.\n";
        return;
    }

    cout << "[AV] Scanning: "
         << startupPath.string() << endl;

    int totalFiles = 0;
    int suspiciousFiles = 0;

    for (const auto& entry :
         fs::directory_iterator(startupPath)) {

        if (!entry.is_regular_file())
            continue;

        totalFiles++;

        fs::path currentFile = entry.path();

        cout << "\n[AV] Found: "
             << currentFile.filename().string() << endl;

        string extension = currentFile.extension().string();

        transform(extension.begin(), extension.end(),
                  extension.begin(), ::tolower);

        if (extension == ".bat" ||
            extension == ".cmd" ||
            extension == ".vbs") {

            if (scanFile(currentFile)) {

                suspiciousFiles++;

                cout << "[WARNING] Test signature detected!\n";
                cout << "[AV] Review this file manually.\n";

            } else {

                cout << "[AV] No known signature detected.\n";
            }

        } else {

            cout << "[AV] File type not included in script scan.\n";
        }
    }

    cout << "\n========== SCAN SUMMARY ==========\n";
    cout << "Total files: " << totalFiles << endl;
    cout << "Suspicious files: " << suspiciousFiles << endl;
}

// Main function
int main() {

    cout << "====================================\n";
    cout << "       C++ ANTIVIRUS LAB SCANNER    \n";
    cout << "====================================\n";

    scanLabFile();

    scanStartupFolder();

    cout << "\n[AV] Scanning completed.\n";

    system("pause");

    return 0;
}
