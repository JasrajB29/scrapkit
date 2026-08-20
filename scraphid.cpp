#include <iostream>
#include <iomanip>
#include <cstdint>
#include <hidapi/hidapi.h>

const unsigned short NINTENDO_VENDOR_ID = 0x057E;

// Print bytes in a HID report.
void printReport(const unsigned char *data, int length)
{
    std::cout << "Report (" << length << " bytes): ";

    for (int i = 0; i < length; i++)
    {
        std::cout << std::hex
                  << std::setw(2)
                  << std::setfill('0')
                  << static_cast<int>(data[i])
                  << " ";
    }

    std::cout << std::dec << "\n";
}
//
int main()
{

    std::cout << "=============================\n";
    std::cout << "       SCRAPHID HID TEST\n";
    std::cout << "=============================\n\n";

    // Initialize HIDAPI.
    if (hid_init() != 0)
    {
        std::cerr << "ERROR: Could not initialize HIDAPI.\n";
        return 1;
    }

    std::cout << "HIDAPI initialized.\n";
    std::cout << "Searching for Nintendo devices...\n\n";

    // Find Nintendo HID devices.
    hid_device_info *devices =
        hid_enumerate(NINTENDO_VENDOR_ID, 0x0000);

    if (devices == nullptr)
    {
        std::cout << "No Nintendo HID devices found.\n";
        std::cout << "\nMake sure the Wiimote is connected.\n";

        hid_exit();
        return 0;
    }

    int deviceNumber = 0;

    for (hid_device_info *device = devices;
         device != nullptr;
         device = device->next)
    {

        deviceNumber++;

        std::cout << "Nintendo device #" << deviceNumber << "\n";

        std::cout << "  VID: 0x"
                  << std::hex
                  << device->vendor_id
                  << "\n";

        std::cout << "  PID: 0x"
                  << device->product_id
                  << "\n";

        std::cout << std::dec;

        if (device->manufacturer_string != nullptr)
        {
            std::wcout << L"  Manufacturer: "
                       << device->manufacturer_string
                       << L"\n";
        }

        if (device->product_string != nullptr)
        {
            std::wcout << L"  Product: "
                       << device->product_string
                       << L"\n";
        }

        if (device->path != nullptr)
        {
            std::cout << "  Path: "
                      << device->path
                      << "\n";
        }

        std::cout << "\n";
    }

    // Use the first Nintendo device for now.
    hid_device_info *device = devices;

    std::cout << "Opening device...\n";

    hid_device *wiimote = hid_open_path(device->path);

    if (wiimote == nullptr)
    {
        std::cerr << "ERROR: Could not open the Wiimote.\n";
        std::cerr << "HIDAPI error: "
                  << hid_error(wiimote)
                  << "\n";

        hid_free_enumeration(devices);
        hid_exit();

        return 1;
    }

    std::cout << "Wiimote opened successfully!\n\n";

    hid_free_enumeration(devices);

    // ---------------------------------------------------------
    // Read HID reports
    // ---------------------------------------------------------

    std::cout << "Listening for Wiimote reports...\n";
    std::cout << "Press buttons / move the Wiimote.\n";
    std::cout << "Press Ctrl+C to stop.\n\n";

    // Wiimote reports are small, but 64 bytes gives us plenty
    // of room for different report formats.
    unsigned char buffer[64];

    while (true)
    {

        // Wait up to 1000 milliseconds for a report.
        int bytesRead = hid_read(
            wiimote,
            buffer,
            sizeof(buffer));

        if (bytesRead < 0)
        {
            std::cerr << "\nERROR reading Wiimote:\n";
            std::wcerr << hid_error(wiimote) << "\n";
            break;
        }

        if (bytesRead == 0)
        {
            // Nothing received during this timeout.
            continue;
        }

        printReport(buffer, bytesRead);
    }

    // ---------------------------------------------------------
    // Cleanup
    // ---------------------------------------------------------

    hid_close(wiimote);
    hid_exit();

    return 0;
}