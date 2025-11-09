# Network File Share
**Author:** Sidhant Suman Apata
**Description:**
A simple TCP-based client-server application in C++ that allows file sharing between two systems.

### Features
-'LIST' - list all files available on the server.
-'GET'- download file from server.
-'PUT'- upload file to server.

### Build Instructions
```bash
g++ -std=c++17 server.cpp -pthread -o server
g++ -std=c++17 client.cpp -o client
'EOF'
