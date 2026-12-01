#include <iostream>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <thread>
#include <vector>
#include <mutex>
#include <algorithm>


#pragma comment(lib, "ws2_32.lib")

std::vector<SOCKET> clients;
std::mutex mtx;

void Broadcast(const char* msg, SOCKET exclude) {
    std::lock_guard<std::mutex> lock(mtx);

    for (SOCKET c : clients) {
        if (c != exclude) {
            send(c, msg, strlen(msg), 0);
        }
    }
}

void ClientHandler(SOCKET clientSock) {
    char buffer[1024];

    while (true) {
        int bytes = recv(clientSock, buffer, sizeof(buffer)-1, 0);
        if (bytes <= 0) break;

        buffer[bytes] = '\0';

        std::string msg = std::string("Client: ") + buffer;
        Broadcast(msg.c_str(), clientSock);

        std::cout << msg << std::endl;
    }

    // Remove disconnected client
    {
        std::lock_guard<std::mutex> lock(mtx);
        clients.erase(std::remove(clients.begin(), clients.end(), clientSock), clients.end());
    }

    closesocket(clientSock);
}

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2,2), &wsa);

    SOCKET serverSock = socket(AF_INET, SOCK_STREAM, 0);

    sockaddr_in server;
    server.sin_family = AF_INET;
    server.sin_addr.s_addr = INADDR_ANY;
    server.sin_port = htons(8080);

#include <windows.h>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <thread>
#include <vector>
#include <mutex>
#include <algorithm>
#include <string>

#pragma comment(lib, "ws2_32.lib")

HWND hLogBox, hPortInput, hStartBtn;

SOCKET serverSocket;
std::vector<SOCKET> clients;
std::mutex clients_mtx;
bool serverRunning = false;

// Utility: Add text to log box
void Log(const char* msg) {
    int len = GetWindowTextLength(hLogBox);
    SendMessage(hLogBox, EM_SETSEL, len, len);
    SendMessage(hLogBox, EM_REPLACESEL, FALSE, (LPARAM)msg);
    SendMessage(hLogBox, EM_REPLACESEL, FALSE, (LPARAM)"\r\n");
}

// Broadcast to all clients
void Broadcast(const std::string& msg, SOCKET exclude = INVALID_SOCKET) {
    std::lock_guard<std::mutex> lock(clients_mtx);
    for (SOCKET c : clients) {
        if (c != exclude)
            send(c, msg.c_str(), (int)msg.size(), 0);
    }
}

// Thread for handling individual client
void ClientThread(SOCKET clientSock) {
    char buffer[512];
    Log("Client connected!");

    while (true) {
        int bytes = recv(clientSock, buffer, sizeof(buffer)-1, 0);
        if (bytes <= 0) break;

        buffer[bytes] = 0;
        std::string msg = std::string("Client: ") + buffer;
        Log(msg.c_str());
        Broadcast(msg, clientSock);
    }

    // Remove disconnected client
    {
        std::lock_guard<std::mutex> lock(clients_mtx);
        clients.erase(std::remove(clients.begin(), clients.end(), clientSock), clients.end());
    }

    closesocket(clientSock);
    Log("Client disconnected!");
}

// Thread for accepting new clients
void ServerThread() {
    Log("Server listening...");
    while (serverRunning) {
        SOCKET clientSock = accept(serverSocket, NULL, NULL);
        if (clientSock == INVALID_SOCKET) continue;

        {
            std::lock_guard<std::mutex> lock(clients_mtx);
            clients.push_back(clientSock);
        }

        std::thread t(ClientThread, clientSock);
        t.detach();
    }
}

// GUI Window Procedure
LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {

    switch (msg) {

    case WM_CREATE:
        hPortInput = CreateWindow("EDIT", "8080",
            WS_CHILD | WS_VISIBLE | WS_BORDER,
            10, 10, 120, 25, hwnd, NULL, NULL, NULL);

        hStartBtn = CreateWindow("BUTTON", "Start Server",
            WS_CHILD | WS_VISIBLE,
            140, 10, 140, 25, hwnd, (HMENU)1, NULL, NULL);

        hLogBox = CreateWindow("EDIT", "",
            WS_CHILD | WS_VISIBLE | WS_VSCROLL |
            ES_MULTILINE | ES_READONLY,
            10, 50, 370, 220, hwnd, NULL, NULL, NULL);
        break;

    case WM_COMMAND:
        if (LOWORD(wParam) == 1 && !serverRunning) { // Start Button
            char portStr[10];
            GetWindowText(hPortInput, portStr, sizeof(portStr));
            int port = atoi(portStr);

            WSADATA wsa;
            WSAStartup(MAKEWORD(2,2), &wsa);

            serverSocket = socket(AF_INET, SOCK_STREAM, 0);

            sockaddr_in serverAddr;
            serverAddr.sin_family = AF_INET;
            serverAddr.sin_port = htons(port);
            serverAddr.sin_addr.s_addr = INADDR_ANY;

            if (bind(serverSocket, (sockaddr*)&serverAddr, sizeof(serverAddr)) == SOCKET_ERROR) {
                Log("Bind failed!");
                break;
            }

            listen(serverSocket, SOMAXCONN);
            serverRunning = true;

            std::thread(ServerThread).detach();
            Log("Server Started!");
        }
        break;

    case WM_DESTROY:
        serverRunning = false;
        closesocket(serverSocket);
        WSACleanup();
        PostQuitMessage(0);
        break;
    }

    return DefWindowProc(hwnd, msg, wParam, lParam);
}

// ---------------------------------------------------------
// WinMain
// ---------------------------------------------------------
int WINAPI WinMain(HINSTANCE hInst, HINSTANCE, LPSTR, int nCmdShow) {

    WNDCLASS wc = {0};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInst;
    wc.lpszClassName = "ServerGUI";
    RegisterClass(&wc);

    HWND hwnd = CreateWindow("ServerGUI", "Chat Server",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT,
        400, 330,
        NULL, NULL, hInst, NULL);

    ShowWindow(hwnd, nCmdShow);

    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    return 0;
}
