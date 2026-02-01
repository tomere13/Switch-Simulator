#ifndef PCAP_LOADER_H
#define PCAP_LOADER_H

#include <stdint.h>

// PCAP Global Header (24 bytes)
// Using __attribute__((packed)) to ensure no padding
typedef struct __attribute__((packed)) {
    uint32_t magic_number;  // magic number
    uint16_t version_major; // major version number
    uint16_t version_minor; // minor version number
    int32_t  thiszone;      // GMT to local correction
    uint32_t sigfigs;       // accuracy of timestamps
    uint32_t snaplen;       // max length of captured packets, in octets
    uint32_t network;       // data link type (e.g., 1 for Ethernet)
} pcap_global_header_t;

// PCAP Packet Header (16 bytes)
// Using __attribute__((packed)) to ensure no padding
typedef struct __attribute__((packed)) {
    uint32_t ts_sec;   // timestamp seconds
    uint32_t ts_usec;  // timestamp microseconds
    uint32_t incl_len; // number of octets of packet saved in file
    uint32_t orig_len; // actual length of packet
} pcap_packet_header_t;

// Function to load and run simulation from a PCAP file
// filename: Path to the PCAP file
// Returns 0 on success, -1 on failure
int load_and_run_pcap(const char *filename);

#endif // PCAP_LOADER_H
