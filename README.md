# User-Space Layer 2 Network Switch Simulator

## Project Goal

To simulate the data plane of an Ethernet Switch in C, focusing on raw memory manipulation, MAC address learning, and packet forwarding logic. This project provides a foundational understanding of how a Layer 2 switch operates at a low level.

## Tech Stack

- **Language**: C (C99 standard)
- **Build System**: Makefile
- **Platform**: Linux/macOS (POSIX compliant)
- **Constraints**: Uses only standard `libc` libraries. No external dependencies.

## File Structure

The project is organized into the following files:

- `switch.h`: Contains definitions of structures (e.g., `ethernet_header_t`, `mac_table_entry_t`) and function prototypes for the switch's core logic, including the hash function.
- `switch.c`: Implements the core logic of the network switch, including MAC address learning and packet forwarding using a hash table, and basic aging mechanisms.
- `main.c`: Provides a simulation loop that can either generate dummy Ethernet packets or load packets from a PCAP file, passing them to the switch logic to demonstrate its functionality.
- `pcap_loader.h`: Defines structures for PCAP global and packet headers and prototypes for the PCAP loading functions.
- `pcap_loader.c`: Implements the logic for reading and parsing PCAP files to feed real network traffic into the simulator.
- `Makefile`: Used to compile the project easily.

## Core Logic Implemented

### 1. `ethernet_header_t` Structure

Defined in `switch.h`, this structure accurately represents an Ethernet II header. It uses `__attribute__((packed))` to ensure that the structure members are aligned without any padding, matching the on-wire format of an Ethernet frame.

```c
// In switch.h
typedef struct __attribute__((packed)) {
    uint8_t dest_mac[ETH_ALEN];   // Destination MAC address
    uint8_t src_mac[ETH_ALEN];    // Source MAC address
    uint16_t ether_type;          // EtherType field (e.g., IPv4, ARP)
} ethernet_header_t;
```

### 2. MAC Forwarding Table (Hash Table with Open Addressing)

Instead of a simple linear array, the `mac_table` is now implemented as a **hash table** with **open addressing and linear probing** for collision resolution. This design provides efficient (average O(1)) lookups, insertions, and updates, making it suitable for high-performance network devices.

Each entry in the table (`mac_table_entry_t`) still maps a MAC address (6 bytes) to a port number (`int`) and includes a timestamp for rudimentary aging, along with a validity flag.

```c
// In switch.h
typedef struct {
    uint8_t mac_addr[ETH_ALEN]; // MAC address
    int port_num;               // Port number associated with the MAC
    time_t timestamp;           // Timestamp for aging (seconds since epoch)
    uint8_t is_valid;           // Flag to indicate if the entry is valid
} mac_table_entry_t;

// In switch.c (global declaration)
mac_table_entry_t mac_table[MAC_TABLE_SIZE];
```

### 3. Hash Function (`hash_mac`)

A helper function `uint32_t hash_mac(uint8_t *mac)` is provided to generate an index into the hash table. It uses a simple but effective algorithm (a combination of summing bytes, shifting, and XORing) to distribute MAC addresses evenly across the table, minimizing collisions.

```c
// In switch.h
uint32_t hash_mac(uint8_t *mac);
```

### 4. `process_packet` Function

This is the central function in `switch.c` that handles incoming packets:

-   **Parses the Header**: Extracts the source and destination MAC addresses from the raw packet data.
-   **MAC Learning (using Hash Table)**: When a packet arrives, its source MAC address is used to calculate an initial hash table index. Using **linear probing**, the function searches for the MAC address. If found, its associated port and timestamp are updated. If not found, an empty slot (or the first encountered empty slot during probing) is used to insert the new MAC address.
-   **Destination MAC Lookup (using Hash Table)**: The destination MAC address is hashed to find its entry in the table. Linear probing is used to navigate collisions. If the MAC is found, the associated port is returned.
-   **Forwarding Decision**: Returns the destination port if the MAC address is found. For broadcast (FF:FF:FF:FF:FF:FF) or multicast destination MACs, and for unknown unicast MACs (not found in the hash table), it returns `-1` to indicate flooding (sending the packet out all ports except the arrival port).

```c
// In switch.h
int process_packet(uint8_t *packet_data, int length, int arrival_port);
```

### 5. PCAP File Loader

Two new files, `pcap_loader.h` and `pcap_loader.c`, have been introduced to enable loading and processing real network traffic from `.pcap` files. This feature significantly enhances the simulator's realism and testing capabilities.

-   **`pcap_global_header_t` and `pcap_packet_header_t`**: Packed structures that define the format of PCAP file headers.
-   **`load_and_run_pcap(const char *filename)`**: This function reads the PCAP file, parses global and packet headers, extracts raw packet data, and feeds it into the `process_packet` function. A dummy arrival port is toggled to simulate traffic from different switch ports.

### 6. `main.c` Simulation Modes

`main.c` now supports two simulation modes:

-   **Random Packet Simulation**: (Default if no command-line arguments) Generates random MAC addresses and dummy Ethernet packets to demonstrate learning and forwarding behavior.
-   **PCAP File Simulation**: (If a `.pcap` filename is provided as a command-line argument) Loads and processes packets from the specified PCAP file.

## Coding Standards

-   **`stdint.h` types**: `uint8_t`, `uint16_t`, etc., are used for precise integer sizes.
-   **Clean and Commented Code**: The code includes comments explaining the purpose of specific sections, especially for low-level details like endianness handling or packed structures.
-   **Memory Management**: `malloc` and `free` are used responsibly for dynamic memory allocation, preventing memory leaks.
-   **Endianness**: `arpa/inet.h` is used for functions like `htons` (host to network short) to handle byte order conversions, ensuring compatibility across different architectures.

## How to Compile and Run

To compile the project, navigate to the project root directory in your terminal and run:

```bash
make
```

This will compile all source files (`switch.c`, `main.c`, `pcap_loader.c`) and link them into an executable named `switch_simulator`.

### Running the Simulator

There are two ways to run the simulator:

1.  **Random Packet Simulation (Default)**:

    ```bash
    ./switch_simulator
    ```

    The output will show simulated packet arrivals, MAC address learning events, and forwarding decisions based on randomly generated traffic.

2.  **PCAP File Simulation (with real traffic)**:

    ```bash
    ./switch_simulator traffic.pcap
    ```

    Replace `traffic.pcap` with the path to your desired PCAP file. The simulator will process packets from this file, demonstrating learning and forwarding with actual network traffic.

    *Note*: For simplicity, the simulator assumes the PCAP file's endianness matches the host system's endianness. In a real-world scenario, you would inspect the PCAP magic number to determine endianness and adjust byte order accordingly.
