# Traffic Light Simulator

ECE 3720 Final Project

**Group members:** Anthony Putrus, Mario Ivezaj, Justin Aquilina, David Hurlbert

### Link's to Google Doc's
- Notes/ideas ----> (https://docs.google.com/document/d/1CXY0ckCbr0uh1d2bbIugTZ3-Kkri9Xm0IxcwYGNHimU/edit?usp=sharing)
- Status Report 1 ----> (https://docs.google.com/document/d/1IT9ALkAubmx2YQJg4QNXKdJEr5QOwmcFIZtEcxEPNfI/edit?usp=sharing)
- status Report 2 ----> (https://1drv.ms/w/c/4e842ca445f01739/IQCXQ7iPf2zmR4Bf1e1X_foEAR3iwleAUoiqXAtuMg642M8?e=wv5r9Z)
- Demo Video ----> (https://youtu.be/07kLqatILbQ?si=lhV_kyCxM5dAwCIn)
- Final Presentation ----> (https://1drv.ms/p/c/4e842ca445f01739/IQCjbAniWeNoT7VbbStdxkQXAdaDJCXHcqf_DLMDo62LBMU?e=kIuqlj)


## Car motion and signal outputs (Mario Ivezaj)

Drives the six traffic-signal outputs and the two car motors, and makes
the cars obey the lights: go on green, slow on yellow, stop at the stop
line on red, brake for emergency vehicles.

Files: pins.h, traffic_types.h, clock.c/.h, inputs.c/.h, lights.c/.h,
motor.c/.h, car_motion.c/.h, signal_seq.c/.h, main.c

### Hardware other than the Dragon12 (this subsystem)
- 2 small DC gear motors, 3-6 V (on-board SN754410 H-bridge, T4 M1-M4)
- 12 LEDs (4 red, 4 yellow, 4 green) with 12 x 470 ohm resistors on PA0-PA5
- 2 IR reflective sensor modules, digital output, on PH0/PH1 (planned)
- Optional 5-9 V motor supply on VEXT

### Board setup
- Move the jumper from J24 to J18 (H-bridge power; disables the 7-segment display)
- All DIP switches (SW1) up
- Do not press the keypad while running (it shares Port A)

### Demo controls
- SW5 / SW4: hold = car at the N/S / E/W stop line
- SW3: end the current green early (stand-in for the camera)
- SW2: emergency vehicle on/off

### References
- EVBplus, Dragon12-Plus Trainer User's Manual: pin assignments, jumpers, PLL
  template (all files)
- MicroDigitalEd, DC Motor Control H-Bridge sample program: H-bridge pin
  mapping and PWM settings (motor.c)
- NXP AN2882, Using Real-Time Interrupt on HCS12: RTI setting (clock.c)

## Object Detection and UART Transmission (David Hurlbert)

Implement computer vision techniques to detect 1 or more cars waiting at
the side street part of the intersection. Transmit camera data to HCS12
via UART.

Files: trafficdet.cpp, CMakeLists.txt, Raspberry Pi 5 Terminal Commands, cardet1-cpp-mcu-v2-impulse-#1.zip, trafficdet-cpp-mcu-v2-impulse-#1.zip,
Arduino_Pi_Receiver.ino, uart_tx.cpp

### Hardware other than the Dragon12 (this subsystem)
- Raspberry Pi 5
- Raspberry Pi 5 Camera Module 3

### Board setup
- Connect to Raspberry Pi with headless setup, use RealVNC for remote desktop (VNC connection)
- Connect Pi Camera Module 3 to CAM/DISP 1
- Connect LED to GPIO 26
- Wire Raspberry Pi GPIO 14 (Tx) to Dragon12 PS2 (SCI1, Rx)
- Configure C++ program to run on startup with crontab
- Power with 5v USB-C Power Supply

### Demo 1 controls
- Enter "edge-impulse-linux" in terminal to connect to machine learning dataset
- Enter "edge-impulse-linux-runner" to view camera data in real time

### Demo 2 controls
- Execute app located in ei_demo
- Alternatively set up "sudo crontab -e" to run app on reboot

### References
- Raspberry Pi Headless Setup: shows steps to use a VNC to connect to RPI via remote desktop
https://www.youtube.com/watch?v=9fEnvDgxwbI
- Raspberry Pi 5 Camera Module 3 Datasheet: Obtained specifications on Camera Module 3 and how to setup with Pi properly 
https://pip-assets.raspberrypi.com/categories/786-raspberry-pi-camera-module3/documents/RP-008151-DS-1-camera-module-3-product-brief.pdf
- Raspberry Pi 5 Edge Impulse Documentation: Explained how to setup RPI 5 to work with edge impulse, listed required terminal commands
https://docs.edgeimpulse.com/hardware/boards/raspberry-pi-5 
- C++ Library Edge Impulse Documentation: Information on how to use C++ library outputted from edge impulse 
https://docs.edgeimpulse.com/hardware/deployments/run-cpp-overview\
- Run C++ Library on Custom Boards: contains steps and skeleton code for edge impulse C++ implementation
https://docs.edgeimpulse.com/hardware/deployments/run-cpp#create-an-application
- OpenCV Tutorials: Contains official OpenCV documentation along with installation steps
https://www.opencv-srf.com/2017/11/opencv-cpp-api.html
- OpenCV Tutorial C++: Provides breakdown of features/syntax in C++, useful for extracting pixel data
https://www.opencv-srf.com/2017/11/opencv-cpp-api.html
- Configuring the Raspberry Pi 5 Serial Port: information on how to handle RPI serial ports
https://resources.basicmicro.com/configuring-the-raspberry-pi-5-serial-port/
- How to Run a Script on Startup for Raspberry Pi: useful for executing apps on reboot
https://www.youtube.com/watch?v=Gl9HS7-H0mI

Generative AI Prompts (Microsoft Copilot)
- See https://github.com/davehjr/ECE3720-Final-Project/blob/main/GenAI_Prompts.md

## CAD Traffic Intersection Design, Pi to Dragon12 Communication Research and Night Mode code (Justin Aquilina)

solid structure to mount electronics on + model intersection for cars to drive on,
camera mounted on the top. Researched 2 different potential methods to communicate between Pi and Dragon12, using UART. ADC connected to Q1 phototransistor on board, AI night mode logic then coded logic based on the AI diagram.

for the communication between the Pi and Dragon12 we used UART. According to my research we need to use a logic level shifter or USB - USB communication. During testing we tried UART communication to SCI1, we did not have a logic level shifter we just wired the Pi directly to the Dragon12 GND and signal. Since the Dragon12 does not send any information to the Pi theoretically we shouldn't damage anything. This is because the pi is 3.3V logic which cant damage the Dragon12 because 3.3V is less than the 5V the Dragon12 uses. If the Dragon12 were to send data to the Pi (which we did not test) he Pi pin might be damage. I did not get a chance to confirm this but I think the Dragon12 still recognizes the 3.3V as a logic high that is sent from the Pi? If we were to send data from the Dragon12 TX --> Pi Rx then we need logic level converter for sure. 

For the Night Mode coding I used Claude to generate a ASM chart with the logic for night mode. I did this because I didn't feel like I had enough time to figure out the logic for the night mode code. I did however write the code for the if/else statements based on the Claude generated diagram, and I did write the code for the ATD conversion on the Dragon12 which is from lab 6. For night mode we used the on-board phototransistor which is AN4 (0x84) on the boards data sheet. I then pasted my code into Claude to see if my code would work, I then made any necessary changes to my code that Claude suggested.

Files: Intersection_CAD_Model, Pi-Dragon12_Communication_Research, Night_Mode.C, GenAI_Prompts_Justin_Aquilina, trafficlogic + nightmodelogic
Fusion CAD model ---> (https://a360.co/4B5mQLK)

### Notes
The CAD model is done, giving us a good base for the project.
The first method to communicate between boards is UART connecting TX/RX pins on both boards,
Using a Logic Level Shifter. The second method technically is not UART, using the Pi's USB to the Dragon12's USB to communicate 
Method 2 uses less components while Method 1 may be a better long term solution.
We decided to use UART directly as explained above (No Logic Converter, probably not the best idea but it works!).

### References:
- TXS0108E Level Shifter datasheet
https://www.ti.com/lit/ds/symlink/txs0108e.pdf?ts=1794207939823
- how to use a Logic Level Shifter
https://youtu.be/f7aySy_0URE
- Dragon12 user manual
https://moodle.oakland.edu/pluginfile.php/11041061/mod_resource/content/0/Dragon12_light_hcs12_manual_A.pdf
- HCS12 Datasheet
https://moodle.oakland.edu/pluginfile.php/11041060/mod_resource/content/0/HCS12COREUG.pdf
 - Claude AI (Anthropic)
Claude transcript to generate ASM diagram ---> (https://claude.ai/share/21cbc7db-c0c5-4a01-97d5-35d77bec8b7b)
Claude transcript to ask AI about not using the L.L.C chip because I was curious about the question Dr. Bowers asked during Milestone 3 presentation Claude confirms my thinking was correct on why we don't need a L.L.C only to send data from Pi to Dragon12 (marginal but works) ---> https://claude.ai/share/1b2a8fd6-831c-4c12-be5c-4c527260dc17

### UART Receive and Traffic Logic (Anthony Putrus)

Receive and decode the camera byte from the Pi over UART and run the traffic light state machine. The side street is green after waiting long enough for the number of cars detected. Also, an emergency vehicle forces all red. If the Pi goes quiet for 500ms, the controller falls back to plain fixed timing. 

### Data Format
C1 C0 T5 T4 _ T3 T2 T1 T0
C1-C0 = how many cars waiting on side street?
T5 - T0 = how many seconds since first car was detected? (0-63)


### Light Logic
Side street gets a green when wait time reaches a threshold for its car count ex: 1 car  = 30 sec, 2 = 10 sec, 3 = 5 sec 
Side green will last about 5s - 15s, will end earlier if Pi reports no cars waiting
Sequence: Main Green -> Main Yellow -> Main/All Red -> Side Green -> Side Yellow -> All Red -> (Repeat)

### References
- EVBplus, Dragon12-Plus Trainer User's Manual: pin assignments, jumpers, PLL
  template (all files)
- Claude (Anthropic) - https://claude.ai/share/a3ba3208-ed78-4d31-a815-58e2feebf062
- ChatGPT - https://chatgpt.com/share/6b0ee4f0-4c44-83ea-adeb-c259c7e14432
- ECE 3720 lecture slides, "HCS12 Serial Communication Interface (SCI) Programming
  in Assembly and C," Prof. Shadi G. Alawneh, Oakland University
