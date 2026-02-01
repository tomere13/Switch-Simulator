#include "pcap_loader.h"
#include "switch.h" // For process_packet
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Function to load and run simulation from a PCAP file
int load_and_run_pcap(const char *filename) {
    FILE *fp;
    pcap_global_header_t global_header;
    pcap_packet_header_t packet_header;
    uint8_t *packet_data = NULL;
    int arrival_port = 1; // Dummy arrival port, toggle between 1 and 2
    int packet_count = 0;

    printf("\nAttempting to open PCAP file: %s\n", filename);

    fp = fopen(filename, "rb");
    if (fp == NULL) {
        perror("Error opening PCAP file");
        return -1;
    }

    // Read global header
    if (fread(&global_header, sizeof(pcap_global_header_t), 1, fp) != 1) {
        fprintf(stderr, "Error reading PCAP global header.\n");
        fclose(fp);
        return -1;
    }

    // For simplicity, we are assuming host endianness matches PCAP file endianness
    // In a real scenario, we would check global_header.magic_number (0xa1b2c3d4 for big-endian, 0xd4c3b2a1 for little-endian)
    // and convert fields using ntohl/ntohs if necessary.
    printf("PCAP file opened. Magic Number: 0x%x, Version: %d.%d\n",
           global_header.magic_number, global_header.version_major, global_header.version_minor);

    // Loop through packets
    while (fread(&packet_header, sizeof(pcap_packet_header_t), 1, fp) == 1) {
        packet_count++;
        uint32_t captured_len = packet_header.incl_len; // Length of packet data captured in file
        // uint32_t original_len = packet_header.orig_len; // Original length of the packet

        if (captured_len == 0) {
            fprintf(stderr, "Warning: Packet %d has 0 captured length. Skipping.\n", packet_count);
            continue;
        }

        // Allocate memory for packet data
        packet_data = (uint8_t *)malloc(captured_len);
        if (packet_data == NULL) {
            perror("Error allocating memory for packet data");
            fclose(fp);
            return -1;
        }

        // Read packet data
        if (fread(packet_data, captured_len, 1, fp) != 1) {
            fprintf(stderr, "Error reading packet data for packet %d.\n", packet_count);
            free(packet_data);
            fclose(fp);
            return -1;
        }

        printf("\n--- Processing PCAP Packet %d (Length: %u) ---\n", packet_count, captured_len);
        // Call the switch's process_packet function
        // Toggling arrival_port between 1 and 2 to simulate traffic from different ports
        process_packet(packet_data, captured_len, arrival_port);
        arrival_port = (arrival_port == 1) ? 2 : 1;

        free(packet_data);
        packet_data = NULL; // Reset to NULL after freeing
    }

    if (ferror(fp)) {
        perror("Error reading PCAP file");
    }

    fclose(fp);
    printf("\nFinished processing %d packets from PCAP file.\n", packet_count);
    return 0;
}
