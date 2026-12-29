#include <18F2550.h>
#fuses HS, NOWDT, NOPROTECT, NOLVP, NODEBUG
#use delay(clock=20000000)

// DRV8871 BAGLAN
// CCP1 (RC2, Pin 13) -> DRV8871 IN1
// CCP2 (RC1, Pin 12) -> DRV8871 IN2

typedef enum {
    MOTOR_COAST = 0,
    MOTOR_FORWARD,
    MOTOR_REVERSE,
    MOTOR_BRAKE
} MotorMode_t;

void motor_set_pwm(MotorMode_t mode, int16 duty_10bit) {
    int16 zero_duty = 0;

    if (duty_10bit > 1023) {
        duty_10bit = 1023;
    }

    switch (mode) {
        case MOTOR_FORWARD:
            // IN1 (RC2) = PWM, IN2 (RC1) = 0
            set_pwm2_duty(zero_duty);
            setup_ccp2(CCP_OFF);
            output_low(PIN_C1);

            setup_ccp1(CCP_PWM);
            set_pwm1_duty(duty_10bit);
            break;

        case MOTOR_REVERSE:
            // IN1 (RC2) = 0, IN2 (RC1) = PWM
            set_pwm1_duty(zero_duty);
            setup_ccp1(CCP_OFF);
            output_low(PIN_C2);

            setup_ccp2(CCP_PWM);
            set_pwm2_duty(duty_10bit);
            break;

        case MOTOR_BRAKE:
            // IN1 = 1, IN2 = 1 (active slow-decay braking)
            setup_ccp1(CCP_OFF);
            setup_ccp2(CCP_OFF);
            output_high(PIN_C2);
            output_high(PIN_C1);
            break;

        case MOTOR_COAST:
        default:
            // IN1 = 0, IN2 = 0 (high-impedance coasting)
            setup_ccp1(CCP_OFF);
            setup_ccp2(CCP_OFF);
            output_low(PIN_C2);
            output_low(PIN_C1);
            break;
    }
}

void main(void) {
    int16 duty;

    set_tris_c(0x00); // Set PORTC as outputs

    // ~20 kHz PWM at 20 MHz oscillator:
    // period = (249 + 1) * 4 * (1 / 20 MHz) * 1 = 50 us -> 20 kHz
    setup_timer_2(T2_DIV_BY_1, 249, 1);

    motor_set_pwm(MOTOR_COAST, 0);

    while (TRUE) {
        // Smooth forward ramp (0% -> ~80% duty)
        for (duty = 0; duty <= 819; duty += 8) {
            motor_set_pwm(MOTOR_FORWARD, duty);
            delay_ms(15);
        }
        delay_ms(400);

        // Smooth forward deceleration to stop
        for (duty = 819; duty > 0; duty -= 8) {
            motor_set_pwm(MOTOR_FORWARD, duty);
            delay_ms(15);
        }
        motor_set_pwm(MOTOR_COAST, 0);
        delay_ms(400);

        // Smooth reverse ramp (0% -> ~80% duty)
        for (duty = 0; duty <= 819; duty += 8) {
            motor_set_pwm(MOTOR_REVERSE, duty);
            delay_ms(15);
        }
        delay_ms(400);

        // Smooth reverse deceleration to stop
        for (duty = 819; duty > 0; duty -= 8) {
            motor_set_pwm(MOTOR_REVERSE, duty);
            delay_ms(15);
        }
        motor_set_pwm(MOTOR_BRAKE, 0);
        delay_ms(500);

        motor_set_pwm(MOTOR_COAST, 0);
        delay_ms(500);
    }
}
