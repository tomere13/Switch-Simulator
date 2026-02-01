#ifndef SWITCH_H
#define SWITCH_H

#include <stdint.h>
#include <time.h> // For MAC table entry aging timestamp

// Define maximum number of ports for the switch
#define MAX_PORTS 4
// Define the maximum size of the MAC forwarding table
#define MAC_TABLE_SIZE 16
// Define MAC address length in bytes
#define ETH_ALEN 6

// Structure for an Ethernet II header
// Using __attribute__((packed)) to ensure no padding and match wire format
typedef struct __attribute__((packed)) {
    uint8_t dest_mac[ETH_ALEN];   // Destination MAC address
    uint8_t src_mac[ETH_ALEN];    // Source MAC address
    uint16_t ether_type;          // EtherType field (e.g., IPv4, ARP)
} ethernet_header_t;

// Structure for a MAC address table entry
typedef struct {
    uint8_t mac_addr[ETH_ALEN]; // MAC address
    int port_num;               // Port number associated with the MAC
    time_t timestamp;           // Timestamp for aging (seconds since epoch)
    uint8_t is_valid;           // Flag to indicate if the entry is valid
} mac_table_entry_t;

// Function prototypes

// Hashes a MAC address to an index in the MAC table
uint32_t hash_mac(uint8_t *mac);

// Initializes the switch's MAC forwarding table
void init_switch(void);

// Processes an incoming Ethernet packet
// packet_data: Pointer to the raw packet data
// length: Length of the packet in bytes
// arrival_port: The port on which the packet arrived
// Returns: The destination port for forwarding, or -1 for broadcast/flooding.
int process_packet(uint8_t *packet_data, int length, int arrival_port);

// Prints the current state of the MAC forwarding table
void print_mac_table(void);

#endif // SWITCH_H
