// =====================================================
//   TCP CLIENT  —  Sends a file to server
//   Compile:  g++ tcp_client.cpp -o tcp_client
//   Run:      ./tcp_client        (start AFTER server)
// =====================================================

#include <iostream>
#include <fstream>
#include <string>
#include <cstring>

#ifdef _WIN32
#define _WINSOCK_DEPRECATED_NO_WARNINGS
#include <winsock2.h>
#pragma comment(lib, "ws2_32.lib")
typedef SOCKET socket_t;
#define close_socket closesocket
#else
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>   // inet_pton — converts "127.0.0.1" to usable format
#include <unistd.h>
typedef int socket_t;
#define close_socket close
#endif

using namespace std;

int main() {

    // ── Change these if needed ────────────────────────────
    string SERVER_IP = "127.0.0.1"; // same machine; change for network
    int    PORT      = 5001;

    char buffer[1024];

    // ── Show menu to user ─────────────────────────────────
    cout << "==============================" << endl;
    cout << "  TCP File Sender (Client)  " << endl;
    cout << "==============================" << endl;
    cout << "What do you want to send?" << endl;
    cout << "  1. Text  file  (.txt)" << endl;
    cout << "  2. Script file (.cpp / .sh)" << endl;
    cout << "  3. Audio  file (.mp3 / .wav)" << endl;
    cout << "  4. Video  file (.mp4 / .avi)" << endl;
    cout << "Choice (1-4): ";
    int choice; cin >> choice; cin.ignore();

    // ── Get filename from user ────────────────────────────
    string filepath;
    cout << "Enter file path (e.g. /home/user/notes.txt): ";
    getline(cin, filepath);
    
    // Trim whitespace from filepath
    filepath.erase(0, filepath.find_first_not_of(" \t\r\n"));
    filepath.erase(filepath.find_last_not_of(" \t\r\n") + 1);

    // Extract just the name part  e.g. "notes.txt" from full path
    string filename = filepath.substr(filepath.find_last_of("/\\") + 1);

    // ── Open the file ─────────────────────────────────────
    ifstream infile(filepath, ios::binary); // binary = works for ALL types
    if (!infile) {
        cout << "ERROR: File not found — " << filepath << endl;
        return 1;
    }
    cout << "File opened: " << filename << endl;

    // ── STEP 1: Create socket ─────────────────────────────
    // Initialize Winsock on Windows
#ifdef _WIN32
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2,2), &wsaData) != 0) {
        cout << "ERROR: WSAStartup failed." << endl;
        return 1;
    }
#endif

    socket_t sock = socket(AF_INET, SOCK_STREAM, 0);
    cout << "[CLIENT] Socket created." << endl;

    // ── STEP 2: Set server address ────────────────────────
    struct sockaddr_in server_addr;
    server_addr.sin_family = AF_INET;
    server_addr.sin_port   = htons(PORT);
#ifdef _WIN32
    server_addr.sin_addr.s_addr = inet_addr(SERVER_IP.c_str());
#else
    inet_pton(AF_INET, SERVER_IP.c_str(), &server_addr.sin_addr);
#endif

    // ── STEP 3: Connect to server (TCP handshake happens here) ──
    if (connect(sock, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        cout << "ERROR: Cannot connect. Is server running?" << endl;
        return 1;
    }
    cout << "[CLIENT] Connected to server!" << endl;

    // ── STEP 4: Send the filename first ───────────────────
    send(sock, filename.c_str(), filename.size(), 0);

    // Wait for server to say "OK"
    memset(buffer, 0, sizeof(buffer));
    recv(sock, buffer, sizeof(buffer), 0);
    cout << "[CLIENT] Server replied: " << buffer << endl;

    // ── STEP 5: Send file data chunk by chunk ─────────────
    cout << "[CLIENT] Sending file..." << endl;
    while (!infile.eof()) {
        infile.read(buffer, sizeof(buffer));
        int bytes_read = infile.gcount(); // how many bytes were actually read
        if (bytes_read <= 0) break;
        send(sock, buffer, bytes_read, 0);
    }

    // ── STEP 6: Send END signal so server knows we're done ─
    send(sock, "END_OF_FILE", 11, 0);
    cout << "[CLIENT] File sent successfully!" << endl;

    infile.close();
    close_socket(sock);

#ifdef _WIN32
    WSACleanup();
#endif

    return 0;
}