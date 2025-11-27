#include <iostream>
#include <fstream>
#include <stack>
#include <cstdlib>
#include <string>
#include <ctime>

using namespace std;

struct Entry {
    string show;
    string timestamp;
};

stack<Entry> watchHistory;

string getCurrentTimestamp() {
    time_t now = time(0);
    tm *ltm = localtime(&now);
    char buf[32];
    strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", ltm);
    return string(buf);
}

void loadHistory() {
    ifstream file("cgi-bin/history.txt");
    string line;
    while (getline(file, line)) {
        size_t sep = line.find("||");
        if (sep != string::npos) {
            Entry e;
            e.show = line.substr(0, sep);
            e.timestamp = line.substr(sep + 2);
            watchHistory.push(e);
        }
    }
    file.close();
}

void saveHistory() {
    ofstream file("cgi-bin/history.txt");
    stack<Entry> temp;
    while (!watchHistory.empty()) {
        temp.push(watchHistory.top());
        watchHistory.pop();
    }
    while (!temp.empty()) {
        file << temp.top().show << "||" << temp.top().timestamp << endl;
        watchHistory.push(temp.top());
        temp.pop();
    }
    file.close();
}

void printHeader() {
    cout << "Content-type: text/html\n\n";
    cout << "<html><head><title>Netflix Watch History</title>";
    cout << "<style>"
         << "body{font-family:sans-serif;background:#111;color:#eee;padding:20px}"
         << "button{padding:10px;background:#e50914;color:white;border:none;border-radius:5px;margin:5px}"
         << "ul{list-style-type:square}"
         << "</style>";
    cout << "</head><body>\n";
    cout << "<h1>Netflix Watch History with Undo</h1>\n";
}

void printFooter() {
    cout << "<br><br><a href=\"/index.html\" style=\"color:#e50914\">Back</a>";
    cout << "</body></html>";
}

void showHistory() {
    cout << "<h2>Watch History</h2>\n<ul>\n";
    stack<Entry> temp = watchHistory;
    if (temp.empty()) {
        cout << "<p><em>No history available.</em></p>\n";
    }
    while (!temp.empty()) {
        Entry e = temp.top();
        cout << "<li><strong>" << e.show << "</strong> - <em>" << e.timestamp << "</em></li>\n";
        temp.pop();
    }
    cout << "</ul>\n";
}

int main() {
    printHeader();
    loadHistory();

    string query = getenv("QUERY_STRING") ? getenv("QUERY_STRING") : "";
    string op = "", show = "";
    size_t op_pos = query.find("op=");
    size_t show_pos = query.find("show=");

    if (op_pos != string::npos) {
        size_t end = query.find("&", op_pos);
        op = query.substr(op_pos + 3, (end == string::npos ? query.length() : end) - op_pos - 3);
    }
    if (show_pos != string::npos) {
        size_t end = query.find("&", show_pos);
        show = query.substr(show_pos + 5, (end == string::npos ? query.length() : end) - show_pos - 5);
    }

    if (op == "watch" && !show.empty()) {
        Entry newEntry;
        newEntry.show = show;
        newEntry.timestamp = getCurrentTimestamp();
        watchHistory.push(newEntry);
        cout << "<h3>Watched: " << show << "</h3>\n";
    } else if (op == "undo") {
        if (!watchHistory.empty()) {
            Entry undone = watchHistory.top();
            watchHistory.pop();
            cout << "<h3>Undo: " << undone.show << "</h3>\n";
        } else {
            cout << "<h3>No shows to undo.</h3>\n";
        }
    } else if (op == "clear") {
        while (!watchHistory.empty()) {
            watchHistory.pop();
        }
        ofstream file("cgi-bin/history.txt", ios::trunc); // Clear the file
        file.close();
        cout << "<h3>🗑️ Watch history cleared.</h3>\n";
    } else if (op == "show") {
        cout << "<h3>Showing full history:</h3>\n";
    }

    saveHistory();
    showHistory();
    printFooter();
    return 0;
}
