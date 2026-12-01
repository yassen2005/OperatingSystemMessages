#include <windows.h>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <string>

#pragma comment(lib, "ws2_32.lib")

// GUI handles
HWND hIpInput, hPortInput, hMsgInput, hConnectBtn, hSendBtn, hLogBox;

// Networking globals
SOCKET clientSocket = INVALID_SOCKET;
bool connected = false;

// Utility: Append text to log box
void Log(const char* text) {
    int len = GetWindowTextLength(hLogBox);
    SendMessage(hLogBox, EM_SETSEL, len, len);
    SendMessage(hLogBox, EM_REPLACESEL, 0, (LPARAM)text);
    SendMessage(hLogBox, EM_REPLACESEL, 0, (LPARAM)"\r\n");
}

// Receiver thread
DWORD WINAPI ReceiverThread(LPVOID) {
    char buffer[512];

    while (connected) {

        int bytes = recv(clientSocket, buffer, sizeof(buffer) - 1, 0);

        if (bytes <= 0) {
            Log("Disconnected from server.");
            connected = false;
            break;
        }

        buffer[bytes] = 0;
        Log(buffer);
    }

    return 0;
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {

    switch (msg) {

    case WM_CREATE:
        // IP input
        hIpInput = CreateWindow("EDIT", "127.0.0.1",
            WS_CHILD | WS_VISIBLE | WS_BORDER,
            10, 10, 120, 25,
            hwnd, NULL, NULL, NULL);

        // Port input
        hPortInput = CreateWindow("EDIT", "8080",
            WS_CHILD | WS_VISIBLE | WS_BORDER,
            140, 10, 80, 25,
            hwnd, NULL, NULL, NULL);

        // Connect button
        hConnectBtn = CreateWindow("BUTTON", "Connect",
            WS_CHILD | WS_VISIBLE,
            230, 10, 150, 25,
            hwnd, (HMENU)1, NULL, NULL);

        // Message input
        hMsgInput = CreateWindow("EDIT", "",
            WS_CHILD | WS_VISIBLE | WS_BORDER,
            10, 45, 260, 25,
            hwnd, NULL, NULL, NULL);

        // Send button
        hSendBtn = CreateWindow("BUTTON", "Send",
            WS_CHILD | WS_VISIBLE,
            280, 45, 100, 25,
            hwnd, (HMENU)2, NULL, NULL);

        // Log box
        hLogBox = CreateWindow("EDIT", "",
            WS_CHILD | WS_VISIBLE | WS_VSCROLL |
            ES_MULTILINE | ES_READONLY,
            10, 80, 370, 190,
            hwnd, NULL, NULL, NULL);
        break;

    case WM_COMMAND:

        // -------------------------------
        // CONNECT BUTTON
        // -------------------------------
        if (LOWORD(wParam) == 1 && !connected) {

            char ip[32], portStr[16];
            GetWindowText(hIpInput, ip, sizeof(ip));
            GetWindowText(hPortInput, portStr, sizeof(portStr));
            int port = atoi(portStr);

            WSADATA wsa;
            WSAStartup(MAKEWORD(2,2), &wsa);

            clientSocket = socket(AF_INET, SOCK_STREAM, 0);

            sockaddr_in serverAddr;
            serverAddr.sin_family = AF_INET;
            serverAddr.sin_port = htons(port);
            inet_pton(AF_INET, ip, &serverAddr.sin_addr);

            Log("Connecting...");

            if (connect(clientSocket, (sockaddr*)&serverAddr, sizeof(serverAddr)) == SOCKET_ERROR) {
                Log("Connection failed!");
                closesocket(clientSocket);
            } else {
                connected = true;
                Log("Connected!");

                CreateThread(NULL, 0, ReceiverThread, NULL, 0, NULL);
            }
        }

        // -------------------------------
        // SEND BUTTON
        // -------------------------------
        if (LOWORD(wParam) == 2 && connected) {

            char msg[256];
            GetWindowText(hMsgInput, msg, sizeof(msg));

            if (strlen(msg) > 0) {
                send(clientSocket, msg, strlen(msg), 0);
                Log((std::string("You: ") + msg).c_str());
            }
        }

        break;

    case WM_DESTROY:
        connected = false;
        closesocket(clientSocket);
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

    WNDCLASS wc = { 0 };
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInst;
    wc.lpszClassName = "ClientGUI";
    RegisterClass(&wc);

    HWND hwnd = CreateWindow(
        "ClientGUI", "Chat Client",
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
