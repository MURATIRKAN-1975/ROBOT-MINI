#include <18F2550.h>
#fuses HS,NOWDT,NOPROTECT,NOLVP,NODEBUG,USBDIV,PLL5,CPUDIV1,VREGEN
#use delay(clock=20000000)
#use rs232(baud=9600, parity=N, xmit=PIN_C6, rcv=PIN_C7, bits=8, stream=BLE)

// L298N direction pins
#define L_IN1 PIN_B0
#define L_IN2 PIN_B1
#define R_IN3 PIN_B2
#define R_IN4 PIN_B3

volatile char last_cmd = 'S';
volatile int1 new_cmd = FALSE;
volatile int16 watchdog_ticks = 0;
int16 current_speed = 700; // 0..1023

void set_speeds(int16 left_duty, int16 right_duty) {
    if (left_duty < 0)     left_duty = 0;
    if (left_duty > 1023)  left_duty = 1023;
    if (right_duty < 0)    right_duty = 0;
    if (right_duty > 1023) right_duty = 1023;

    set_pwm1_duty(left_duty);
    set_pwm2_duty(right_duty);
}

void motors_stop(void) {
    set_speeds(0, 0);
    output_low(L_IN1); output_low(L_IN2);
    output_low(R_IN3); output_low(R_IN4);
}

void motors_forward(int16 speed) {
    output_high(L_IN1); output_low(L_IN2);
    output_high(R_IN3); output_low(R_IN4);
    set_speeds(speed, speed);
}

void motors_reverse(int16 speed) {
    output_low(L_IN1); output_high(L_IN2);
    output_low(R_IN3); output_high(R_IN4);
    set_speeds(speed, speed);
}

void pivot_left(int16 speed) {
    output_low(L_IN1);  output_high(L_IN2);
    output_high(R_IN3); output_low(R_IN4);
    set_speeds(speed, speed);
}

void pivot_right(int16 speed) {
    output_high(L_IN1); output_low(L_IN2);
    output_low(R_IN3);  output_high(R_IN4);
    set_speeds(speed, speed);
}

int1 is_drive_cmd(char c) {
    return (c=='F' || c=='f' || c=='B' || c=='b' ||
            c=='L' || c=='l' || c=='R' || c=='r' ||
            c=='S' || c=='s');
}

#INT_RDA
void ble_rx_isr(void) {
    char c = fgetc(BLE);

    if (c >= '0' && c <= '9') {
        current_speed = (int16)(c - '0') * 113;
        watchdog_ticks = 0;
    } else if (c == 'q' || c == 'Q') {
        current_speed = 1023;
        watchdog_ticks = 0;
    } else if (is_drive_cmd(c)) {
        last_cmd = c;
        new_cmd = TRUE;
        watchdog_ticks = 0;
    }
    // Ignore '\r', '\n', and unknown BLE framing bytes
}

void apply_command(char cmd) {
    switch (cmd) {
        case 'F': case 'f': motors_forward(current_speed); break;
        case 'B': case 'b': motors_reverse(current_speed); break;
        case 'L': case 'l': pivot_left(current_speed);    break;
        case 'R': case 'r': pivot_right(current_speed);   break;
        case 'S': case 's':
        default:            motors_stop();                  break;
    }
}

void main(void) {
    set_tris_b(0x00);

    setup_ccp1(CCP_PWM);
    setup_ccp2(CCP_PWM);
    setup_timer_2(T2_DIV_BY_16, 255, 1);

    motors_stop();

    clear_interrupt(INT_RDA);
    enable_interrupts(INT_RDA);
    enable_interrupts(GLOBAL);

    while (TRUE) {
        if (new_cmd) {
            char cmd_copy = last_cmd;
            new_cmd = FALSE;
            apply_command(cmd_copy);
            // Keep replies short so BLE notify buffers don't overflow
            fprintf(BLE, "OK:%c\n", cmd_copy);
        }

        delay_ms(10);
        watchdog_ticks++;
        if (watchdog_ticks >= 100) { // ~1.0 s timeout
            motors_stop();
            watchdog_ticks = 100;
        }
    }
}
