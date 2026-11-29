# Generative AI Prompts

## Microsoft Copilot (David Hurlbert)

### Prompt 1 (11/23/2026):
1.    Is it possible for me to serial transmit a 8-bit data string with a Raspberry Pi 5 to a Dragon12 by using GPIO 14 for UART communication?
Response:
*** Brief explanation of process, C++ example sketch that was tested:
int fd = open("/dev/serial0", O_RDWR | O_NOCTTY);

struct termios tty;
tcgetattr(fd, &tty);

cfsetospeed(&tty, B9600);
cfsetispeed(&tty, B9600);

tty.c_cflag |= (CLOCAL | CREAD);
tty.c_cflag &= ~CSIZE;
tty.c_cflag |= CS8;

tcsetattr(fd, TCSANOW, &tty);

write(fd, &data, 1);

### Prompt 2 (11/23/2026):
2.    Does this require installing a library or configuring the pi? Also can you explain the c++ code you provided?
Response:
*** Line by line breakdown of code to help me implement in final, instructions on how to configure pi's Serial Port:
sudo raspi-config
Interface Options
  → Serial Port
No
Yes
sudo reboot

ls -l /dev/serial0

### Prompt 3 (11/28/2026):
3.    How can I get a live camera feed from the RPI cam module 3 and feed it to the input buffer of the edge impulse C++ skeleton code? Is there a way
      to extract pixel data directly or is there a library that could help with that? 
Response:
*** Told me to use OpenCV, showed me how to check my version and referred me to a method on how to install it. Provided an example OpenCV sketch
    for extracting RGB pixel data

### Prompt 4 (11/28/2026):
4.    Yes, Edge Impulse mentioned that it did fit shortest axis, so that would be its method of getting the 96x96 input buffer out of the 640x480 capture?
      What would the updated c++ code look like? Can opencv be used to replicate edge impulse's preprocessing path?
Response:
*** Code on how to format RPI cam image to a format the edge impulse model recognizes:
