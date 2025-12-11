#include <iostream>
#include <cstdint>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <linux/spi/spidev.h>

int main() {
    const char *device0 = "/dev/spidev0.0";  // SPI0, CS0
    const char *device1 = "/dev/spidev0.1";  // SPI1, CS1
    uint32_t speed = 1000000;               // 1 MHz
    uint8_t mode = 0;                       // SPI mode 0
    uint8_t bits = 8;                       // 8-bit words

    std::cout << "Opening SPI device " << device <<  "...\n";

    int fd0 = open(device0, O_WRONLY);
    int fd1 = open(device1, O_WRONLY);
    if (fd0 < 0 || fd1 < 0) {
        std::cerr << "ERROR: Could not open one or both SPI devices.\n";
        return 1;
    }

    // Helper lambda to configure one SPI fd
    auto configure_spi = [&](int fd, const char *name) {
        if (ioctl(fd, SPI_IOC_WR_MODE, &mode) < 0) {
            std::cerr << "ERROR: Failed to set SPI mode on " << name << "\n";
            return false;
        }
        if (ioctl(fd, SPI_IOC_WR_BITS_PER_WORD, &bits) < 0) {
            std::cerr << "ERROR: Failed to set bits-per-word on " << name << "\n";
            return false;
        }
        if (ioctl(fd, SPI_IOC_WR_MAX_SPEED_HZ, &speed) < 0) {
            std::cerr << "ERROR: Failed to set max speed on " << name << "\n";
            return false;
        }
        return true;
    };

    if (!configure_spi(fd0, device0) || !configure_spi(fd1, device1)) {
        close(fd0);
        close(fd1);
        return 1;
    }

    std::cout << "SPI configured:\n";
    std::cout << "  Mode   = 0\n";
    std::cout << "  Bits   = 8\n";
    std::cout << "  Speed  = " << speed << " Hz\n";
    std::cout << "Beginning alternating test transmit (CE0 / CE1)...\n";

    // Test data pattern
    uint8_t tx[] = {0xAA, 0x55, 0xFF, 0x00};

    for (int i = 0; i < 500; i++) {

        int fd = ( i%2 == 0) ? fd0 : fd1;
        std::cout << "Sending pattern on "
                    << ((i%2 == 0) ? "CE0" : "CE1")
                    << " (iteration " << i << ")...\n";

        struct spi_ioc_transfer tr = {0};
        tr.tx_buf = (unsigned long)tx;
        tr.rx_buf = 0;  // no MISO needed
        tr.len = sizeof(tx);
        tr.speed_hz = speed;
        tr.bits_per_word = bits;
        tr.delay_usecs = 0;

        int ret = ioctl(fd, SPI_IOC_MESSAGE(1), &tr);
        if (ret < 1) {
            std::cerr << "ERROR: SPI transmission failed.\n";
            close(fd);
            return 1;
        }

        usleep(500000); // 0.5 seconds so you can see separate bursts
    }

    std::cout << "Done. Closing SPIs.\n";
    close(fd0);
    close(fd1);
    return 0;
}
