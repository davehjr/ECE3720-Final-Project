# Generative AI Prompts

Location for citing our group's generative AI prompts, including what we prompted the AI with and what we pulled from it.

## David Hurlbert (Microsoft Copilot)

### Prompt 1 (11/23/2026):
1.    Is it possible for me to serial transmit a 8-bit data string with a Raspberry Pi 5 to a Dragon12 by using GPIO 14 for UART communication?
### Response:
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
### Response:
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
### Response:
*** Told me to use OpenCV, showed me how to check my version and referred me to a method on how to install it. Provided an example OpenCV sketch
for extracting RGB pixel data:


system("rpicam-still --width 640 --height 480 --timeout 1 -o current.jpg -n"); // capture image, save it to pi

cv::Mat current_image = cv::imread("current.jpg");


### Prompt 4 (11/28/2026):
4.    Yes, Edge Impulse mentioned that it did fit shortest axis, so that would be its method of getting the 96x96 input buffer out of the 640x480 capture?
      What would the updated c++ code look like? Can opencv be used to replicate edge impulse's preprocessing path?
### Response:
*** Code on how to format RPI cam image to a format the edge impulse model recognizes:


cv::Mat resized;

double scale = 96.0 / std::min(current_image.cols,current_image.rows);


cv::resize(current_image, resized, cv::Size(), scale, scale);

    
  int x = (resized.cols - 96) / 2;

  int y = (resized.rows - 96) / 2;


  cv::Rect roi(x, y, 96, 96);

  cv::Mat processed_image = resized(roi);

                        
  cv::imwrite("processed.jpg", processed_image);

                        
  for(int y = 0; y < processed_image.rows; y++) { // fill input buffer

  for(int x = 0; x < processed_image.cols; x++) {

    cv::Vec3b pixel = processed_image.at<cv::Vec3b>(y, x);
    

    uint32_t rgb =
    
        ((uint32_t)pixel[2] << 16) |   // R
        
        ((uint32_t)pixel[1] << 8)  |   // G
        
        ((uint32_t)pixel[0]);          // B
        

    input_buf[y * processed_image.cols + x] = (float)rgb;
    
} }

### Prompt 5 (11/30/2026):
*** Attached LED_Traffic_Test.c and Night_Mode.c

5.    How do I add the Night mode code to the working traffic logic code in main.c? What is the combined code output?
### Response:
*** Steps on how to copy and paste lines of Night_Mode.c into LED_Traffic_Test.c, final result is what is now Dragon12_Traffic_Det.c
