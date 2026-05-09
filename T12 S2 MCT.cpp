#include "mbed.h"

// --- Hardware Definitions ---
// Ultrasonic Sensor (HC-SR04)
DigitalOut trig(PA_9);  // D8
DigitalIn  echo(PA_8);  // D7

// Right Motors (OUT1/OUT2)
PwmOut     ena(PB_4);   // D5 (PWM Speed)
DigitalOut in1(PB_5);   // D4 (Forward)
DigitalOut in2(PB_3);   // D3 (Backward)

// Left Motors (OUT3/OUT4)
PwmOut     enb(PB_10);  // D6 (PWM Speed)
DigitalOut in3(PA_7);   // D11 (Forward - Safe Pin)
DigitalOut in4(PA_6);   // D12 (Backward - Safe Pin)

Timer sensor_timer;

// --- Distance Calculation Function ---
float get_distance_cm() {
    trig = 0;
    wait_us(2);
    trig = 1;
    wait_us(10);
    trig = 0;

    // Wait for Echo HIGH (with timeout)
    uint32_t timeout = 1000000;
    while (echo == 0 && timeout--) wait_us(1);
    
    sensor_timer.reset();
    sensor_timer.start();

    // Wait for Echo LOW
    timeout = 1000000;
    while (echo == 1 && timeout--) wait_us(1);
    sensor_timer.stop();

    auto duration = sensor_timer.elapsed_time().count();
    return (duration * 0.0343f) / 2.0f;
}

// --- Movement Logic ---
void move_forward() {
    in1 = 1; in2 = 0; // Right side spins
    in3 = 1; in4 = 0; // Left side spins
}

void stop_robot() {
    in1 = 0; in2 = 0;
    in3 = 0; in4 = 0;
}

// --- Main Program ---
int main() {
    // Set PWM Frequency and Speed
    ena.period(0.001f);
    enb.period(0.001f);
    ena.write(0.70f); // 70% Speed
    enb.write(0.70f);

    printf("\r\n--- Nucleo F401RE: Object Follower Online ---\r\n");

    while (true) {
        float dist = get_distance_cm();

        // Print distance with fixed alignment for laptop reading
        if (dist > 2.0f && dist < 400.0f) {
            printf("Distance: %6.2f cm | ", dist);

            if (dist < 15.0f) {
                printf("Status: TOO CLOSE - STOPPING\r\n");
                stop_robot();
            } 
            else if (dist >= 15.0f && dist <= 40.0f) {
                printf("Status: FOLLOWING OBJECT\r\n");
                move_forward();
            } 
            else {
                printf("Status: TARGET OUT OF RANGE - STOPPING\r\n");
                stop_robot();
            }
        } 
        else {
            printf("Distance: ERROR/NO TARGET | Status: STOPPED\r\n");
            stop_robot();
        }

        // Wait 100ms before next reading for stability
        ThisThread::sleep_for(100ms);
    }
}