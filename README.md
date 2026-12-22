# C Mini HTTP Server

A lightweight HTTP web server built from scratch in C using the Windows Sockets API (winsock2.h).

## Features
- Serves static HTML and CSS files (index.html, style.css)
- Handles incoming HTTP GET requests from web browsers
- Returns proper HTTP status codes (200 OK, 404 Not Found) and Content-Type headers

## Compilation & Usage

1. Compile the source code using GCC (MinGW / MSYS2):
   bash
   gcc server.c -o server.exe -lws2_32
   

2. Run the compiled server:
   bash
   ./server.exe
   

3. Open your web browser and navigate to:
   text
   http://localhost:8080
   