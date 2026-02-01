#include "switch.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <arpa/inet.h> // For ntohs, to handle endianness

// Global MAC forwarding table
mac_table_entry_t mac_table[MAC_TABLE_SIZE];

// Helper function to compare two MAC addresses
// Returns 0 if MACs are equal, non-zero otherwise
static int mac_addr_cmp(const uint8_t *mac1, const uint8_t *mac2) {
    return memcmp(mac1, mac2, ETH_ALEN);
}

// Hash function for MAC addresses
// A simple XOR-shift mix based on the bytes of the MAC address.
// This aims to distribute MAC addresses evenly across the hash table.
uint32_t hash_mac(uint8_t *mac) {
    uint32_t hash = 0;
    // Sum the bytes of the MAC address as a simple hash
    for (int i = 0; i < ETH_ALEN; i++) {
        hash += mac[i];
    }
    // Add some shifting and XORing for better distribution
    hash = (hash << 5) + hash + mac[0]; // hash * 33 + mac[0]
    hash = hash ^ (hash >> 16);
    hash = hash * 0x85ebca6b;
    hash = hash ^ (hash >> 13);
    hash = hash * 0xc2b2ae35;
    hash = hash ^ (hash >> 16);

    return hash % MAC_TABLE_SIZE;
}

// Initialize the switch's MAC forwarding table
void init_switch(void) {
    printf("Initializing MAC forwarding table...\n");
    for (int i = 0; i < MAC_TABLE_SIZE; i++) {
        mac_table[i].is_valid = 0; // Mark all entries as invalid initially
    }
    printf("MAC forwarding table initialized.\n");
}

// Processes an incoming Ethernet packet
int process_packet(uint8_t *packet_data, int length, int arrival_port) {
    // 1. Parse the Ethernet header
    // Ensure the packet is at least the size of an Ethernet header
    if ((size_t)length < sizeof(ethernet_header_t)) {
        fprintf(stderr, "Error: Packet too short (%d bytes) for Ethernet header.\n", length);
        return -1; // Indicate an error or drop the packet
    }

    ethernet_header_t *eth_hdr = (ethernet_header_t *)packet_data;

    printf("Packet received on port %d:\n", arrival_port);
    printf("  Source MAC: %02x:%02x:%02x:%02x:%02x:%02x\n",
           eth_hdr->src_mac[0], eth_hdr->src_mac[1], eth_hdr->src_mac[2],
           eth_hdr->src_mac[3], eth_hdr->src_mac[4], eth_hdr->src_mac[5]);
    printf("  Destination MAC: %02x:%02x:%02x:%02x:%02x:%02x\n",
           eth_hdr->dest_mac[0], eth_hdr->dest_mac[1], eth_hdr->dest_mac[2],
           eth_hdr->dest_mac[3], eth_hdr->dest_mac[4], eth_hdr->dest_mac[5]);

    // 2. Update the table with the Source MAC (Learning) using Linear Probing
    uint32_t start_index = hash_mac(eth_hdr->src_mac);
    uint32_t current_index = start_index;
    int found_src_mac = 0;
    int empty_slot_found = -1;

    // Probe to find the MAC address or an empty slot
    for (int i = 0; i < MAC_TABLE_SIZE; i++) {
        if (!mac_table[current_index].is_valid) {
            if (empty_slot_found == -1) {
                empty_slot_found = current_index; // Keep track of the first empty slot
            }
            // We can continue searching for the MAC if it might have been placed after an empty slot
            // but for simplicity in a linear probe, if we hit an empty slot and haven't found it,
            // it's generally not in the table from that probe onwards.
            // However, a true linear probe search needs to continue until it wraps or finds the MAC.
        }

        if (mac_table[current_index].is_valid && mac_addr_cmp(mac_table[current_index].mac_addr, eth_hdr->src_mac) == 0) {
            // Source MAC found, update its port if changed and refresh timestamp
            if (mac_table[current_index].port_num != arrival_port) {
                printf("  MAC %02x:%02x:%02x:%02x:%02x:%02x moved from port %d to %d.\n",
                       eth_hdr->src_mac[0], eth_hdr->src_mac[1], eth_hdr->src_mac[2],
                       eth_hdr->src_mac[3], eth_hdr->src_mac[4], eth_hdr->src_mac[5],
                       mac_table[current_index].port_num, arrival_port);
            }
            mac_table[current_index].port_num = arrival_port;
            mac_table[current_index].timestamp = time(NULL); // Refresh timestamp
            found_src_mac = 1;
            break;
        }
        current_index = (current_index + 1) % MAC_TABLE_SIZE;
        if (current_index == start_index && i > 0) { // Check if we wrapped around after checking at least one slot
             break; // Entire table searched
        }
    }

    if (!found_src_mac) {
        // Source MAC not found, add a new entry. Use the first empty slot found or handle table full.
        if (empty_slot_found != -1) {
            memcpy(mac_table[empty_slot_found].mac_addr, eth_hdr->src_mac, ETH_ALEN);
            mac_table[empty_slot_found].port_num = arrival_port;
            mac_table[empty_slot_found].timestamp = time(NULL);
            mac_table[empty_slot_found].is_valid = 1;
            printf("  Learned MAC %02x:%02x:%02x:%02x:%02x:%02x on port %d.\n",
                   eth_hdr->src_mac[0], eth_hdr->src_mac[1], eth_hdr->src_mac[2],
                   eth_hdr->src_mac[3], eth_hdr->src_mac[4], eth_hdr->src_mac[5],
                   arrival_port);
        } else {
            // Table is full, and no empty slot was found during probing. This is a simplification.
            // In a real switch, more complex aging/replacement policies would be needed here (e.g., LRU).
            fprintf(stderr, "Warning: MAC table is full. Could not learn MAC %02x:%02x:%02x:%02x:%02x:%02x.\n",
                    eth_hdr->src_mac[0], eth_hdr->src_mac[1], eth_hdr->src_mac[2],
                    eth_hdr->src_mac[3], eth_hdr->src_mac[4], eth_hdr->src_mac[5]);
        }
    }

    // 3. Look up the Destination MAC for forwarding
    // Check for broadcast (all Fs) or multicast destination MAC
    uint8_t broadcast_mac[ETH_ALEN] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
    if (mac_addr_cmp(eth_hdr->dest_mac, broadcast_mac) == 0 || (eth_hdr->dest_mac[0] & 0x01)) {
        printf("  Destination MAC is Broadcast/Multicast. Flooding packet.\n");
        return -1; // Indicate flooding
    }

    // Unicast lookup using Linear Probing
    start_index = hash_mac(eth_hdr->dest_mac);
    current_index = start_index;
    int dest_port = -1; // Default to not found (flooding)

    for (int i = 0; i < MAC_TABLE_SIZE; i++) {
        if (!mac_table[current_index].is_valid) {
            break; // Empty slot means MAC is not in table (assuming no deletions/lazy deletion)
        }
        if (mac_table[current_index].is_valid && mac_addr_cmp(mac_table[current_index].mac_addr, eth_hdr->dest_mac) == 0) {
            printf("  Destination MAC %02x:%02x:%02x:%02x:%02x:%02x found on port %d.\n",
                   eth_hdr->dest_mac[0], eth_hdr->dest_mac[1], eth_hdr->dest_mac[2],
                   eth_hdr->dest_mac[3], eth_hdr->dest_mac[4], eth_hdr->dest_mac[5],
                   mac_table[current_index].port_num);
            dest_port = mac_table[current_index].port_num; // Found the destination port
            break;
        }
        current_index = (current_index + 1) % MAC_TABLE_SIZE;
        if (current_index == start_index && i > 0) { // Check if we wrapped around after checking at least one slot
             break; // Entire table searched
        }
    }

    if (dest_port == -1) {
        // If destination MAC is not found in the table (unknown unicast), flood the packet
        printf("  Destination MAC %02x:%02x:%02x:%02x:%02x:%02x not found. Flooding packet.\n",
               eth_hdr->dest_mac[0], eth_hdr->dest_mac[1], eth_hdr->dest_mac[2],
               eth_hdr->dest_mac[3], eth_hdr->dest_mac[4], eth_hdr->dest_mac[5]);
    }
    return dest_port; // Return the destination port or -1 for flooding
}

// Prints the current state of the MAC forwarding table
void print_mac_table(void) {
    printf("\n--- MAC Forwarding Table ---\n");
    printf("%-7s %-20s %-8s %-10s\n", "Index", "MAC Address", "Port", "Age (sec)");
    printf("---------------------------------------------------\n");

    time_t current_time = time(NULL);

    for (int i = 0; i < MAC_TABLE_SIZE; i++) {
        if (mac_table[i].is_valid) {
            long age = (long)(current_time - mac_table[i].timestamp);
            printf("%-7d %02x:%02x:%02x:%02x:%02x:%02x %-8d %-10ld\n",
                   i,
                   mac_table[i].mac_addr[0], mac_table[i].mac_addr[1], mac_table[i].mac_addr[2],
                   mac_table[i].mac_addr[3], mac_table[i].mac_addr[4], mac_table[i].mac_addr[5],
                   mac_table[i].port_num,
                   age);
        }
    }
    printf("---------------------------------------------------\n");
}
