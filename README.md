This is a multi threaded (localhost only) server which tracks people via their name, zip code, major, and salary. As many people as you want can connect and use the server at the same time thanks to the mutex locks.

To run:
1. Must be in a linux environment for the csapp header files to work
2. Open two seperate terminals
3. Type make in the server terminal
4. Then after it makes the server and client files, follow this template: "./server {port number}"
5. Now, the server is started and will only ever stop via the kill command (Ctrl+C)
6. Now, you can open as many client terminals as you want and access the csv file to retrieve or edit records
7. Connect to the server via: "./client localhost {port number}"
