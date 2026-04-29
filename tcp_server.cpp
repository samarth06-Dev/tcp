// =====================================================
//   TCP SERVER  —  Receives a file from client
//   Compile:  g++ tcp_server.cpp -o tcp_server
//   Run:      ./tcp_server        (start this FIRST)
// =====================================================

#include <iostream>   // cout, cin
#include <fstream>    // ofstream — to write/save file
#include <string>     // string
#include <cstring>    // memset — to clear buffer

#ifdef _WIN32
#define _WINSOCK_DEPRECATED_NO_WARNINGS
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "ws2_32.lib")
typedef SOCKET socket_t;
#define close_socket closesocket
#else
#include <sys/socket.h>   // socket, bind, listen, accept, recv, send
#include <netinet/in.h>   // sockaddr_in, INADDR_ANY, htons
#include <unistd.h>       // close
typedef int socket_t;
#define close_socket close
#endif

using namespace std;

int main() {

    int PORT = 5001;
    char buffer[1024];   // temporary storage for data coming in

    // ── STEP 1: Create a socket ───────────────────────────
    // Think of it like creating a phone — before you can receive calls
    // AF_INET    = use IPv4
    // SOCK_STREAM = use TCP (reliable)
    // Initialize Winsock on Windows
#ifdef _WIN32
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2,2), &wsaData) != 0) {
        cout << "ERROR: WSAStartup failed." << endl;
        return 1;
    }
#endif

    socket_t server_sock = socket(AF_INET, SOCK_STREAM, 0);
    cout << "[SERVER] Socket created." << endl;

    // ── STEP 2: Set up address info ───────────────────────
    struct sockaddr_in address;
    address.sin_family      = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;  // accept from any computer
    address.sin_port        = htons(PORT); // htons converts port to network format

    // ── STEP 3: Bind — attach socket to port ─────────────
    // Like registering your phone number
    bind(server_sock, (struct sockaddr*)&address, sizeof(address));
    cout << "[SERVER] Bound to port " << PORT << endl;

    // ── STEP 4: Listen — wait for someone to call ─────────
    listen(server_sock, 1);
    cout << "[SERVER] Waiting for client..." << endl;

    // ── STEP 5: Accept — pick up the call ─────────────────
    // accept() PAUSES here until client connects
    socket_t client_sock = accept(server_sock, NULL, NULL);
    cout << "[SERVER] Client connected!" << endl;

    // ── STEP 6: Receive the filename from client ──────────
    memset(buffer, 0, sizeof(buffer));       // clear buffer first
    recv(client_sock, buffer, sizeof(buffer), 0);
    string filename = string(buffer);
    cout << "[SERVER] File coming: " << filename << endl;

    // Tell client "I'm ready, send the file now"
    send(client_sock, "OK", 2, 0);

    // ── STEP 7: Receive file data and save it ─────────────
    string save_name = "received_" + filename;
    ofstream outfile(save_name, ios::binary); // ios::binary = works for ALL file types

    while (true) {
        memset(buffer, 0, sizeof(buffer));
        int got = recv(client_sock, buffer, sizeof(buffer), 0);

        if (got <= 0) break;  // client disconnected

        // Client sends "END_OF_FILE" when done
        if (string(buffer, got) == "END_OF_FILE") break;

        outfile.write(buffer, got); // write chunk to file
    }

    outfile.close();
    cout << "[SERVER] Done! File saved as: " << save_name << endl;

    // ── STEP 8: Close everything ──────────────────────────
    close_socket(client_sock);
    close_socket(server_sock);

#ifdef _WIN32
    WSACleanup();
#endif

    return 0;
}