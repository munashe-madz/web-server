#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h> // For socket programming

#define PORT 8080

const char* get_content_type(const char* path) {
    // Simple content type detection based on file extension
    const char* ext = strrchr(path, '.'); // Find last occurrence of '.'
    if (!ext) return "text/plain";
    if (strcmp(ext, ".html") == 0) return "text/html";
    if (strcmp(ext, ".css") == 0) return "text/css";
    if (strcmp(ext, ".js") == 0) return "application/javascript";
    if (strcmp(ext, ".png") == 0) return "image/png";
    if (strcmp(ext, ".jpg") == 0) return "image/jpeg";
    return "text/plain";
}

void send_500_response(int client_fd) {
    // Send a 500 Internal Server Error response
    char* response =
        "HTTP/1.1 500 Internal Server Error\r\n"
        "Content-Type: text/plain\r\n"
        "Content-Length: 21\r\n"
        "\r\n"
        "Internal Server Error\n";
    write(client_fd, response, strlen(response));
}

void send_file_response(int client_fd, char path[]) {
    // Map URL path to file system path
    const char* file_path;
    // Simple mapping: "/" -> "index.html", otherwise strip leading "/"
    if (strcmp(path, "/") == 0) {
        file_path = "index.html";
    } else if (path[0] == '/') {
        file_path = path + 1; // Skip leading '/'
    } else {
        file_path = path;
    }

    // Open the file
    FILE* file = fopen(file_path, "r");
    if (!file) {
        // File not found, send 404 response
        char* response =
            "HTTP/1.1 404 Not Found\r\n"
            "Content-Type: text/plain\r\n"
            "Content-Length: 9\r\n"
            "\r\n"
            "Not found\n";
        write(client_fd, response, strlen(response));
        return;
    }    

    // Send 200 OK response with file content
    // Send headers
    char header[256];
    snprintf(header, sizeof(header),
             "HTTP/1.1 200 OK\r\n"
             "Content-Type: %s\r\n"
             "\r\n",
             get_content_type(file_path)); // Get content type based on file extension

    // Write headers to client
    write(client_fd, header, strlen(header));

    // Send file content
    char buffer[1024];
    // Send file content in chunks
    while (fgets(buffer, sizeof(buffer), file)) {
        write(client_fd, buffer, strlen(buffer));
    }

    // Close the file
    fclose(file);
}

int main(void) {
    int server_fd;

    // Create server socket
    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) {
        perror("socket");
        exit(1);
    }

    // Define server address
    struct sockaddr_in address;
    memset(&address, 0, sizeof(address));
    address.sin_family = AF_INET; // IPv4
    address.sin_addr.s_addr = INADDR_ANY; // Listen on any address (0.0.0.0)
    address.sin_port = htons(PORT); // Listen on port 8080

    // Bind socket to port
    if (bind(server_fd, (struct sockaddr*)&address, sizeof(address)) < 0) {
        perror("bind");
        close(server_fd);
        exit(1);
    }

    // Listen for incoming connections
    if (listen(server_fd, 10) < 0) {
        perror("listen");
        close(server_fd);
        exit(1);
    }

    printf("Server listening on port %d... \n", PORT);

    // Communication loop
    while (1) {
        struct sockaddr_in client_addr;
        socklen_t addrlen = sizeof(client_addr);

        // Create client socket
        // Accept client
        int client_fd = accept(server_fd, (struct sockaddr*)&address, &addrlen);
        if (client_fd < 0) {
            perror("accept");
            close(server_fd);
            exit(1);
        }

        // Print client info
        char client_ip[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &address.sin_addr, client_ip, INET_ADDRSTRLEN);
        printf("Client connected: %s:%d\n", client_ip, ntohs(address.sin_port));

        // Read the client's request
        char buffer[4096];
        int bytes_read = read(client_fd, buffer, sizeof(buffer) - 1);
        if (bytes_read < 0) {
            // perror("read");
            send_500_response(client_fd);
            close(client_fd);
            continue;
        }

        buffer[bytes_read] = '\0';
        printf("Received request:\n%s\n", buffer);

        // Parse HTTP request (very basic parsing)
        char method[8], path[256], version[16];
        sscanf(buffer, "%s %s %s", method, path, version);
        printf("Method: %s, Path: %s\n", method, path);

        // Send response
        send_file_response(client_fd, path);
        
        // Close connection with cient
        close(client_fd);
    }

    // Close the server
    close(server_fd);

    return 0;
}