#include <16F877A.h>
#device ADC=10
#fuses HS, NOWDT, NOPROTECT, NOLVP, NOBROWNOUT
#use delay(crystal=20000000)

#define LCD_RS_PIN      PIN_D1
#define LCD_RW_PIN      PIN_D2
#define LCD_ENABLE_PIN  PIN_D0
#define LCD_DATA4       PIN_D4
#define LCD_DATA5       PIN_D5
#define LCD_DATA6       PIN_D6
#define LCD_DATA7       PIN_D7
#include <lcd.c>

#define LED      PIN_C0
#define BUZZER   PIN_C1

#define BTN_UP   PIN_B0
#define BTN_DOWN PIN_B1
#define BTN_MODE PIN_B2
#define VDD_DO 5.0      
int1 sensor_err = 0;

float temp = 0.0;
unsigned int16 adc_val = 0;
unsigned int8 auto_lv = 0;
unsigned int8 man_lv = 0;
int1 auto_mode = 1;
int1 overheat = 0;
unsigned int16 sample_cnt = 500;

void set_pwm_auto(unsigned int8 lv) {
    unsigned int16 duty = 0;
    if (lv == 0) {
        set_pwm1_duty((unsigned int16)0);
    } else {
        duty = 520 + ((unsigned int16)(lv - 1) * (1023 - 520)) / 11;
        set_pwm1_duty(duty);
    }
}

void set_pwm_man(unsigned int8 lv) {
    if (lv == 0) {
        set_pwm1_duty((unsigned int16)0);
    } else if (lv == 1) {
        set_pwm1_duty((unsigned int16)600);
    } else if (lv == 2) {
        set_pwm1_duty((unsigned int16)820);
    } else {
        set_pwm1_duty((unsigned int16)1023);
    }
}

unsigned int8 calc_auto_level(float t, unsigned int8 cur_lv) {
    if (cur_lv == 0) {
        if (t < 23.0) return 0;
    } else {
        if (t < 22.5) return 0;
    }

    if (t < 24.0) return 1;
    if (t < 25.0) return 2;
    if (t < 26.0) return 3;
    if (t < 27.0) return 4;
    if (t < 28.0) return 5;
    if (t < 29.0) return 6;
    if (t < 30.0) return 7;
    if (t < 31.0) return 8;
    if (t < 32.0) return 9;
    if (t < 35.0) return 10;
    if (t < 38.0) return 11;
    return 12;
}

void main() {
    int1 old_mode = 1;
    int1 old_up = 1;
    int1 old_down = 1;
    int1 btn;

    lcd_init();

    set_tris_a(0xFF);
    set_tris_b(0xFF);
    set_tris_c(0x00);
    set_tris_d(0x00);

    output_low(LED);
    output_low(BUZZER);
    output_low(PIN_C2);

    setup_adc(ADC_CLOCK_DIV_32);
    setup_adc_ports(AN0);
    set_adc_channel(0);
    delay_us(20);

    setup_timer_2(T2_DIV_BY_4, 255, 1);
    setup_ccp1(CCP_PWM);
    set_pwm1_duty((unsigned int16)0);

    lcd_gotoxy(1, 1);
    printf(lcd_putc, " QUAT TU DONG   ");
    lcd_gotoxy(1, 2);
    printf(lcd_putc, "AUTO:12  MAN:3  ");
    delay_ms(300);
    lcd_putc('\f');

    while (TRUE) {
        // Nut MODE: nhan ngay luc vua bam
        btn = input(BTN_MODE);
        if (btn == 0 && old_mode == 1) {
            auto_mode = !auto_mode;
            if (auto_mode == 0) {
                man_lv = 0;
                set_pwm1_duty((unsigned int16)0);
            }
            sample_cnt = 500;
        }
        old_mode = btn;

        // Nut tang
        btn = input(BTN_UP);
        if (btn == 0 && old_up == 1 && auto_mode == 0 && man_lv < 3) {
            man_lv++;
            sample_cnt = 500;
        }
        old_up = btn;

        // Nut giam
        btn = input(BTN_DOWN);
        if (btn == 0 && old_down == 1 && auto_mode == 0 && man_lv > 0) {
            man_lv--;
            sample_cnt = 500;
        }
        old_down = btn;

        if (sample_cnt >= 500) {
            sample_cnt = 0;
set_adc_channel(0);
delay_us(20);
adc_val = read_adc();

sensor_err = (adc_val < 4) || (adc_val > 310);   // h? m?ch ho?c ch?p lên ngu?n
temp = (adc_val * VDD_DO / 1023.0) * 100.0;
if (temp > 60.0) temp = 60.0;

if (sensor_err)        overheat = 0;
else if (temp >= 40.0) overheat = 1;
else if (temp < 39.5)  overheat = 0;

if (overheat || sensor_err) { output_high(LED); output_high(BUZZER); }
else                        { output_low(LED);  output_low(BUZZER);  }

 if (sensor_err) {
    set_pwm1_duty((unsigned int16)0);
    auto_lv = 0;
} else if (overheat) {
    set_pwm1_duty((unsigned int16)1023);
    if (auto_mode) auto_lv = 12;
} else if (auto_mode) {
    auto_lv = calc_auto_level(temp, auto_lv);
    set_pwm_auto(auto_lv);
} else {
    set_pwm_man(man_lv);
}

lcd_gotoxy(1, 1);
if (sensor_err)    printf(lcd_putc, "LOI CAM BIEN    ");
else if (overheat) printf(lcd_putc, "%4.1f%cC QUA NHIET", temp, 223);
else               printf(lcd_putc, "T:%4.1f%cC        ", temp, 223);

lcd_gotoxy(1, 2);
if (sensor_err) printf(lcd_putc, "QUAT: TAT       ");
else if (auto_mode) {
    if (auto_lv == 0) printf(lcd_putc, "AUTO  QUAT:TAT  ");
    else              printf(lcd_putc, "AUTO  MUC:L%2u   ", auto_lv);
}
else if (overheat)    printf(lcd_putc, "MAN   QUAT:100%% ");
else if (man_lv == 0) printf(lcd_putc, "MAN   QUAT:TAT  ");
else                  printf(lcd_putc, "MAN   MUC:%1u     ", man_lv);
        }   // dong if (sample_cnt >= 500)

        delay_ms(10);
        sample_cnt += 10;
    }       
}
        
