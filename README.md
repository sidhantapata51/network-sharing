**Author:** Sidhant Suman Apata
**Description:**
A simple TCP-based client-server application in C++ that allows file sharing using commands: 
- `LIST` — list files on the server
- `GET <filename>` — download file from server
- `PUT <localfile> <remotename>` — upload file to server 

## 📁 Project Files
- `server.cpp` — Server-side code
- `client.cpp` — Client-side code
- `shared_files/` — Directory containing server-side files

## ⚙️ Build Instructions
g++ -std=c++17 server.cpp -pthread -o server
g++ -std=c++17 client.cpp -o client
