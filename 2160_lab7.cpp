#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <iostream>
#include <math.h>
using namespace std;
// Physical base address of FPGA Devices
const unsigned int LW_BRIDGE_BASE = 0xFF200000; // Base offset
// Length of memory-mapped IO window
const unsigned int LW_BRIDGE_SPAN = 0x00005000; // Address map size
// Cyclone V FPGA device addresses
const unsigned int LEDR_BASE = 0x00000000; // Leds offset
const unsigned int SW_BASE = 0X00000040; // Switches offset
const unsigned int KEY_BASE = 0x00000050; // Push buttons offset
class DE1SoCfpga
{
    char *pBase;
    int fd;
public:
    DE1SoCfpga()
    {
        // Open /dev/mem to give access to physical addresses
        fd = open( "/dev/mem", (O_RDWR | O_SYNC));
        if (fd == -1) // check for errors in openning /dev/mem
    {
        cout << "ERROR: could not open /dev/mem..." << endl;
        exit(1);
    }

    // Get a mapping from physical addresses to virtual addresses
    char *virtual_base = (char *)mmap (NULL, LW_BRIDGE_SPAN, (PROT_READ |
PROT_WRITE), MAP_SHARED,fd, LW_BRIDGE_BASE);
    if (virtual_base == MAP_FAILED) // check for errors
        {
        cout << "ERROR: mmap() failed..." << endl;
        close (fd); // close memory before exiting
        exit(1); // Returns 1 to the operating system;
        }
    // return virtual_base;


    }
    ~DE1SoCfpga()
    {
        if (munmap (pBase, LW_BRIDGE_SPAN) != 0)
        {
            cout << "ERROR: munmap() failed..." << endl;
            exit(1);
        }
        close (fd); // close memory
    }

    void RegisterWrite(unsigned int reg_offset, int value)
    {
        * (volatile unsigned int *)(pBase + reg_offset) = value;
    }

    int RegisterRead(unsigned int reg_offset)
    {
        return * (volatile unsigned int *)(pBase + reg_offset);
    }
};

class LEDControl
{
    public:
        LEDControl() {}
        ~LEDControl() {}
    void Write1LED(DE1SoCfpga *fpga, int ledNum, int state)
    {
        // unsigned int ledOffset = LEDR_BASE + (ledNum * sizeof(unsigned int));
        int CurrentLEDValue = fpga->RegisterRead(LEDR_BASE);
        int FutureLEDValue = 0;
        int mask = pow(2, ledNum);
        if (state == 1)
        {
            FutureLEDValue = mask | CurrentLEDValue;
        }

        else
        {
            FutureLEDValue = ~mask & CurrentLEDValue;
        }

    fpga->RegisterWrite(LEDR_BASE, FutureLEDValue);
    }

    void WriteAllLeds(DE1SoCfpga *fpga, int value)
    {
        // RegisterWrite writes to everything in the specified offset
        // Just make the offset to the LEDR_BASE and write the value in
        fpga->RegisterWrite(LEDR_BASE, value);
    }
    int Read1Switch(DE1SoCfpga *fpga, int switchNum)
    {
        int switchRegisterValue = fpga->RegisterRead(SW_BASE);
        int switchValue = (switchRegisterValue >> switchNum) * 0x1;
        return switchValue;
    }

    int ReadAllSwitches(DE1SoCfpga *fpga)
    {
        int total_value = fpga->RegisterRead(SW_BASE);
        return total_value; //Return total
    }

    int PushButtonGet(DE1SoCfpga *fpga)
    {
        int ButtonRegisterValue = fpga->RegisterRead(KEY_BASE);
        cout << ButtonRegisterValue << endl;
            switch (ButtonRegisterValue) {
                case 0:
                    return -1;
                case 1:
                    return 0;
                case 2:
                    return 1;
                case 4:
                    return 2;
                case 8:
                    return 3;
                default:
                    return 4;
        }
    }
};

int main()
{
    // Initialize
    DE1SoCfpga fpga;
    LEDControl ledcont;
    int count = 0;
    int debounce = 0;
    int old_value = -1;
    // ************** Put your code here **********************
    while (true) {
        debounce = ledcont.PushButtonGet(&fpga);
        if (debounce != old_value)
            {
            switch (debounce) {
                case 0:{
                    count = count + 1;
                    cout << count << endl;
            break;
            }
                case 1:{
                    count = count - 1;
                    cout << count << endl;
            break;
            }
                case 2:{
                    count = count >> 1;
                    cout << count << endl;
            break;
            }
                case 3:{
                    count = count << 1;
                    cout << count << endl;
            break;
            }
                case 4:{
                    count = ledcont.ReadAllSwitches(&fpga);
                    cout << count << endl;
            break;
            }
            }
        ledcont.WriteAllLeds(&fpga, count);
        }
    old_value = debounce;
    }
}