#include <stdio.h> // standard libraries for cpp and gpio
#include <stdlib.h>
#include <unistd.h>
#include <cstring>

#include <opencv2/opencv.hpp> // for getting image rgb data (opencv)
#include <iostream>

#include "edge-impulse-sdk/classifier/ei_run_classifier.h" // for object detection

#include <fcntl.h> // for UART communication
#include <termios.h>
#include <stdint.h>

uint8_t carsDetected  = 0x00;     // UART data tx variable

// lowpass filter variables (filter out false positives/negatives)
uint8_t carsDetected1 = 0x00;
uint8_t carsDetected2 = 0x00;
//uint8_t carsDetected3 = 0x00;

// Callback function declaration
static int get_signal_data(size_t offset, size_t length, float *out_ptr);

// Buffer that holds RGB data from RPI cam module 3 image
static float input_buf[EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE];

int main(int argc, char **argv) {
    
    system("pinctrl set 26 op"); // pinMode(26, OUTPUT)
    
    // SET UP UART COMMUNICATION
    int fd = open("/dev/ttyAMA0", O_RDWR | O_NOCTTY); // open uart port
    if (fd < 0) {
    perror("open");
    return -1;
    }
    printf("fd = %d\n", fd);
    
    struct termios tty;
    cfmakeraw(&tty);
    
    cfsetospeed(&tty, B9600);   // set baud rate 9600 (input and output)
    cfsetispeed(&tty, B9600);

    tty.c_cflag |= (CLOCAL | CREAD); // frame data: 8 bits no parity
    tty.c_cflag &= ~PARENB;
    tty.c_cflag &= ~CSTOPB;
    tty.c_cflag &= ~CSIZE;
    tty.c_cflag |= CS8;
    
while (true) {
    
    uint8_t currentDetection  = 0x00; 
    
    // GET STILL IMAGE WITH RASPBERRY PI CAM, EXTRACT DATA FOR INPUT BUFFER
    system("rpicam-still --width 640 --height 480 --timeout 1 -o current.jpg -n"); // capture image, save it to pi
    cv::Mat current_image = cv::imread("current.jpg"); // extract pixel data
    if (current_image.empty()) {
        std::cout << "Error: Image not found or unable to read." << std::endl;
        return 1;
    }
    
    // FIT SHORTEST AXIS (gets image to input buffer standards)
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
    }
}
    
    signal_t signal;            // Wrapper for raw input buffer
    ei_impulse_result_t result; // Used to store inference output
    EI_IMPULSE_ERROR res;       // Return code from inference

    // Calculate the length of the buffer
    size_t buf_len = sizeof(input_buf) / sizeof(input_buf[0]);

    // Make sure that the length of the buffer matches expected input length
    if (buf_len != EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE) {
        printf("ERROR: The size of the input buffer is not correct.\r\n");
        printf("Expected %d items, but got %d\r\n",
                EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE,
                (int)buf_len);
        return 1;
    }

    // Assign callback function to fill buffer used for preprocessing/inference
    signal.total_length = EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE;
    signal.get_data = &get_signal_data;

    // Perform DSP pre-processing and inference
    res = run_classifier(&signal, &result, false);

    // Print return code and how long it took to perform inference
    printf("run_classifier returned: %d\r\n", res);
    printf("Timing: DSP %d ms, inference %d ms, anomaly %d ms\r\n",
            result.timing.dsp,
            result.timing.classification,
            result.timing.anomaly);

    // Print the prediction results (object detection)
#if EI_CLASSIFIER_OBJECT_DETECTION == 1
    printf("Object detection bounding boxes:\r\n");
    for (uint32_t i = 0; i < result.bounding_boxes_count; i++) {
        ei_impulse_result_bounding_box_t bb = result.bounding_boxes[i];
        if (bb.value == 0) {
            continue;
        }
        printf("  %s (%f) [ x: %u, y: %u, width: %u, height: %u ]\r\n",
                bb.label,
                bb.value,
                bb.x,
                bb.y,
                bb.width,
                bb.height);
    
    // Set confidence threshold here            
    if (bb.value > 0.4 && strcmp(bb.label, "car") == 0) {
            currentDetection++;
    }
    }
    
    // Apply filter technique
    if ((carsDetected1 == carsDetected2)){
        carsDetected = carsDetected1;
    }
        //carsDetected3 = carsDetected2;
        carsDetected2 = carsDetected1;
        carsDetected1 = currentDetection;
    
    // BLINK LED FOR AMOUNT OF CARS DETECTED
    // Long blink for garbage value
    if (carsDetected == 0x00) {
        system("pinctrl set 26 dl"); // digitalWrite(LED, LOW)
    } else if (carsDetected > 0x00 && carsDetected < 0x04) {
        for (uint32_t i = 0; i < carsDetected; i++) {
        system("pinctrl set 26 dh"); // digitalWrite(LED, HIGH)
        usleep(100000);              // delay 100ms
        system("pinctrl set 26 dl"); // digitalWrite(LED, LOW)
        usleep(100000);              // delay 100ms
    }
    } else {
        system("pinctrl set 26 dh"); // digitalWrite(LED, HIGH)
        sleep(1);                    // delay 1s
        system("pinctrl set 26 dl"); // digitalWrite(LED, LOW)
        usleep(100000);              // delay 100ms
    }

    // Print the prediction results (classification)
#else
    printf("Predictions:\r\n");
    for (uint16_t i = 0; i < EI_CLASSIFIER_LABEL_COUNT; i++) {
        printf("  %s: ", ei_classifier_inferencing_categories[i]);
        printf("%.5f\r\n", result.classification[i].value);
    }
#endif

    // Print anomaly result (if it exists)
#if EI_CLASSIFIER_HAS_ANOMALY == 1
    printf("Anomaly prediction: %.3f\r\n", result.anomaly);
#endif

    // TRANSMIT UART DATA
    printf("carsDetected = %u\n", carsDetected);
    write(fd, &carsDetected, 1);

}
    return 0;
}

// Callback: fill a section of the out_ptr buffer when requested
static int get_signal_data(size_t offset, size_t length, float *out_ptr) {
    for (size_t i = 0; i < length; i++) {
        out_ptr[i] = (input_buf + offset)[i];
    }

    return EIDSP_OK;
}
