#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "switch.h"
#include "pcap_loader.h" // Include for PCAP loading functionality

// Helper function to generate a random MAC address
void generate_random_mac(uint8_t *mac) {
    for (int i = 0; i < ETH_ALEN; i++) {
        mac[i] = rand() % 256;
    }
    // Ensure the MAC address is unicast and globally administered (for simulation purposes)
    // Multicast bit (least significant bit of first octet) should be 0 for unicast
    mac[0] &= 0xFE;
    // Locally administered bit (second least significant bit of first octet) can be 0 or 1
}

// Helper function to create a dummy Ethernet packet
// This function will allocate memory for the packet, so the caller is responsible for freeing it.
uint8_t *create_dummy_packet(uint8_t *src_mac, uint8_t *dest_mac, uint16_t ether_type, int *packet_length) {
    int payload_length = 64; // Minimum Ethernet payload size
    *packet_length = sizeof(ethernet_header_t) + payload_length;
    uint8_t *packet_data = (uint8_t *)malloc(*packet_length);
    if (packet_data == NULL) {
        perror("Failed to allocate memory for packet");
        return NULL;
    }

    ethernet_header_t *eth_hdr = (ethernet_header_t *)packet_data;
    memcpy(eth_hdr->dest_mac, dest_mac, ETH_ALEN);
    memcpy(eth_hdr->src_mac, src_mac, ETH_ALEN);
    // Convert EtherType to network byte order
    eth_hdr->ether_type = htons(ether_type);

    // Fill payload with some dummy data (e.g., zeros)
    memset(packet_data + sizeof(ethernet_header_t), 0, payload_length);

    return packet_data;
}

int main(int argc, char *argv[]) { // Modified main to accept command-line arguments
    srand(time(NULL)); // Seed the random number generator

    init_switch(); // Initialize the switch's MAC table

    if (argc > 1) {
        // If a command-line argument is provided, treat it as a PCAP filename
        printf("\nStarting PCAP file simulation with: %s\n", argv[1]);
        if (load_and_run_pcap(argv[1]) != 0) {
            fprintf(stderr, "PCAP file simulation failed.\n");
            return 1;
        }
    } else {
        // Otherwise, run the existing random packet simulation
        printf("\nStarting random packet simulation...\n");

        // --- Simulation Scenario 1: Learning and Unicast Forwarding ---
        printf("\n--- Scenario 1: Learning and Unicast Forwarding ---\n");
        uint8_t mac_A[ETH_ALEN], mac_B[ETH_ALEN], mac_C[ETH_ALEN];
        generate_random_mac(mac_A);
        generate_random_mac(mac_B);
        generate_random_mac(mac_C);

        int packet_len;
        uint8_t *packet;
        int dest_port;

        // Packet from A (Port 0) to B (unknown) -> Learning A, Flooding
        packet = create_dummy_packet(mac_A, mac_B, 0x0800, &packet_len); // 0x0800 for IPv4
        if (packet) {
            printf("\nSimulating packet A->B on Port 0:\n");
            dest_port = process_packet(packet, packet_len, 0);
            printf("  Forwarding decision: %d (-1 for flooding)\n", dest_port);
            free(packet);
        }

        // Packet from B (Port 1) to A (known) -> Learning B, Unicast to Port 0
        packet = create_dummy_packet(mac_B, mac_A, 0x0800, &packet_len);
        if (packet) {
            printf("\nSimulating packet B->A on Port 1:\n");
            dest_port = process_packet(packet, packet_len, 1);
            printf("  Forwarding decision: %d\n", dest_port);
            free(packet);
        }

        // Packet from C (Port 2) to B (known) -> Learning C, Unicast to Port 1
        packet = create_dummy_packet(mac_C, mac_B, 0x0800, &packet_len);
        if (packet) {
            printf("\nSimulating packet C->B on Port 2:\n");
            dest_port = process_packet(packet, packet_len, 2);
            printf("  Forwarding decision: %d\n", dest_port);
            free(packet);
        }

        // Packet from A (Port 0) to C (known) -> Unicast to Port 2
        packet = create_dummy_packet(mac_A, mac_C, 0x0800, &packet_len);
        if (packet) {
            printf("\nSimulating packet A->C on Port 0:\n");
            dest_port = process_packet(packet, packet_len, 0);
            printf("  Forwarding decision: %d\n", dest_port);
            free(packet);
        }

        // --- Simulation Scenario 2: Broadcast/Multicast/Unknown Unicast ---
        printf("\n--- Scenario 2: Broadcast/Multicast/Unknown Unicast ---\n");
        uint8_t broadcast_mac[ETH_ALEN] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
        uint8_t unknown_mac[ETH_ALEN];
        generate_random_mac(unknown_mac);

        // Packet from A (Port 0) to Broadcast -> Flooding
        packet = create_dummy_packet(mac_A, broadcast_mac, 0x0800, &packet_len);
        if (packet) {
            printf("\nSimulating packet A->Broadcast on Port 0:\n");
            dest_port = process_packet(packet, packet_len, 0);
            printf("  Forwarding decision: %d (-1 for flooding)\n", dest_port);
            free(packet);
        }

        // Packet from A (Port 0) to unknown MAC -> Flooding
        packet = create_dummy_packet(mac_A, unknown_mac, 0x0800, &packet_len);
        if (packet) {
            printf("\nSimulating packet A->Unknown MAC on Port 0:\n");
            dest_port = process_packet(packet, packet_len, 0);
            printf("  Forwarding decision: %d (-1 for flooding)\n", dest_port);
            free(packet);
        }
    }
    
    printf("\nSimulation finished.\n");
    print_mac_table(); // Call to print the final state of the MAC table

    return 0;
}
