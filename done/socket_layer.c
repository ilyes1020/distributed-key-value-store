/*
 * @file socket_layer.c
 * @brief socket binding for CS-202 project
 *
 */

#include "socket_layer.h"

#include "error.h"
#include "util.h"

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/time.h> // for struct timeval
#include <unistd.h>
#include <stdio.h>


// ======================================================================
int get_socket(time_t t)
{
    // Use UDP protocole over IPv4
    const int fd = socket(AF_INET, SOCK_DGRAM, 0);
    if (fd == -1) {
        return ERR_NETWORK;
    }

    if (t > 0) {
        // Set receive timeout
        struct timeval timeout;
        zero_init_var(timeout);
        timeout.tv_sec = t;
        timeout.tv_usec = 0;

        if (setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)) == -1) {
            close(fd);
            return ERR_NETWORK;
        }
    }
    return fd;
}

// ======================================================================
int get_server_addr(const char *ip, uint16_t port,
                    struct sockaddr_in *p_server_addr)
{
    M_REQUIRE_NON_NULL(ip);
    M_REQUIRE_NON_NULL(p_server_addr);

    struct sockaddr_in server_addr;
    zero_init_var(server_addr); // Zero out the structure
    
    server_addr.sin_family = AF_INET;      // IPv4
    server_addr.sin_port = htons(port);    // Convert port to network byte order
    
    if (inet_pton(AF_INET, ip, &server_addr.sin_addr) != 1) {
        return ERR_ADDRESS;                // Invalid IP address
    }

    *p_server_addr = server_addr;          // Output result
    return ERR_NONE;
}

// ======================================================================
int bind_server(int socket, const char *ip, uint16_t port)
{
    struct sockaddr_in server_addr;
    zero_init_var(server_addr); // Clear the address structure

    // Fill server_addr with IP and port
    if (get_server_addr(ip, port, &server_addr) != ERR_NONE) {
        return ERR_NETWORK;
    }

    // Attempt to bind the socket to the address
    if (bind(socket, (struct sockaddr*)&server_addr, sizeof(server_addr)) == -1) {
        perror("bind"); // Print system error message
        return ERR_NETWORK;
    }

    return ERR_NONE;
}

// ======================================================================
int udp_server_init(const char *ip, uint16_t port, time_t t)
{
    M_REQUIRE_NON_NULL(ip);

    // Create a UDP socket
    const int socket = get_socket(t);
    if (socket < 0) {
        return ERR_NETWORK;
    }

    // Bind the socket to the specified IP and port
    if (bind_server(socket, ip, port) != ERR_NONE) {
        return ERR_NETWORK;
    }

    return socket;
}

/********************************************************************/
ssize_t udp_read(int socket, char *buf, size_t buflen,
                 struct sockaddr_in *cli_addr)
{
    M_REQUIRE_NON_NULL(buf);

    socklen_t addr_len = sizeof(*cli_addr);
    ssize_t bytes_read = recvfrom(socket, buf, buflen, 0, (struct sockaddr*) cli_addr, &addr_len);

    return bytes_read < 0 ? ERR_NETWORK : bytes_read;
}

/********************************************************************/
ssize_t udp_send(int socket, const char *response, size_t response_len,
                 const struct sockaddr_in *cli_addr)
{
    M_REQUIRE_NON_NULL(response);

    socklen_t addr_len = sizeof(*cli_addr);
    const ssize_t res = sendto(socket, response, response_len, 0, (const struct sockaddr*) cli_addr, addr_len);

    return res < 0 ? ERR_NETWORK : res;
}
