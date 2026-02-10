/**
  ******************************************************************************
  * FILE:    smart_home_keil5.c
  * DEVICE:  STM32F401RBTx
  * TOOL:    Keil uVision 5
  * AUTHOR:  Vijay Prasad M
  *
  *  !! ZERO HAL - ZERO EXTERNAL HEADERS NEEDED !!
  *  All register definitions are written inside this file.
  *  Just add this ONE file to Keil + tick CMSIS>CORE + Device>Startup
  *
  * ===================================================================
  *  HOW TO RUN IN KEIL V5 (Follow exactly):
  * ===================================================================
  *  1. Open Keil uVision5
  *  2. Project > New uVision Project > Save as "Smart_Home"
  *  3. Select: STMicroelectronics > STM32F4 Series >
  *             STM32F401 > STM32F401RBTx > OK
  *  4. "Manage Run-Time Environment" window:
  *       TICK: [x] CMSIS > CORE
  *       TICK: [x] Device > Startup
  *       Click OK
  *  5. Right-click "Source Group 1" > Add New Item
  *       > C File > Name: smart_home_keil5 > Add
  *  6. Paste this ENTIRE file. Press Ctrl+S
  *  7. Project > Options for Target (Alt+F7):
  *       [C/C++] Define: STM32F401xC
  *       [Target] XTAL: 16.0 MHz
  *       [Debug]  ST-Link Debugger > OK
  *  8. Press F7 to BUILD  (expect: 0 Errors, 0 Warnings)
  *  9. Press F8 to FLASH
  *
  * ===================================================================
  *  WIRING:
  * ===================================================================
  *  PA0  --> LM35 OUT (Temperature sensor)
  *  PA1  --> Relay IN1 (Light 1)
  *  PA4  --> Relay IN2 (Fan 1)
  *  PA5  --> Relay IN3 (Fan 2)
  *  PA6  --> Relay IN4 (Light 2)
  *  PA2  --> HC-05 RXD (UART2 TX from STM32)
  *  PA3  --> HC-05 TXD (UART2 RX to STM32)
  *  PB6  --> LCD SCL
  *  PB7  --> LCD SDA
  *  3.3V --> LM35 Vcc
  *  5V   --> Relay Vcc, HC-05 Vcc, LCD Vcc
  *  GND  --> All GNDs
  *
  * ===================================================================
  *  UART COMMANDS (9600 baud, via Bluetooth or USB-Serial):
  * ===================================================================
  *  L1_ON   L1_OFF   L2_ON   L2_OFF
  *  F1_ON   F1_OFF   F2_ON   F2_OFF
  *  ALL_ON  ALL_OFF  STATUS  TEMP
  ******************************************************************************
  */

#include <stdint.h>
#include <string.h>
#include <stdio.h>

/* ===================================================================
   PART A: ALL STM32F401 REGISTER DEFINITIONS
   (Normally in stm32f401xc.h - written here so NO external header needed)
   =================================================================== */

/* ---- Base Addresses ---- */
#define PERIPH_BASE      0x40000000UL
#define APB1_BASE        (PERIPH_BASE + 0x00000000UL)
#define APB2_BASE        (PERIPH_BASE + 0x00010000UL)
#define AHB1_BASE        (PERIPH_BASE + 0x00020000UL)

#define GPIOA_BASE       (AHB1_BASE   + 0x0000UL)
#define GPIOB_BASE       (AHB1_BASE   + 0x0400UL)
#define RCC_BASE         (AHB1_BASE   + 0x3800UL)
#define FLASH_R_BASE     0x40023C00UL
#define PWR_BASE         (APB1_BASE   + 0x7000UL)
#define USART2_BASE      (APB1_BASE   + 0x4400UL)
#define I2C1_BASE        (APB1_BASE   + 0x5400UL)
#define ADC1_BASE        (APB2_BASE   + 0x2000UL)
#define ADCCOM_BASE      (APB2_BASE   + 0x2300UL)
#define SYSTICK_BASE     0xE000E010UL
#define NVIC_ISER_BASE   0xE000E100UL
#define NVIC_IPR_BASE    0xE000E400UL

/* ---- GPIO Registers ---- */
typedef struct {
    volatile uint32_t MODER;    /* 0x00 */
    volatile uint32_t OTYPER;   /* 0x04 */
    volatile uint32_t OSPEEDR;  /* 0x08 */
    volatile uint32_t PUPDR;    /* 0x0C */
    volatile uint32_t IDR;      /* 0x10 */
    volatile uint32_t ODR;      /* 0x14 */
    volatile uint32_t BSRR;     /* 0x18 */
    volatile uint32_t LCKR;     /* 0x1C */
    volatile uint32_t AFR[2];   /* 0x20-0x24 */
} GPIO_t;

/* ---- RCC Registers ---- */
typedef struct {
    volatile uint32_t CR;          /* 0x00 */
    volatile uint32_t PLLCFGR;    /* 0x04 */
    volatile uint32_t CFGR;        /* 0x08 */
    volatile uint32_t CIR;         /* 0x0C */
    volatile uint32_t AHB1RSTR;   /* 0x10 */
    volatile uint32_t AHB2RSTR;   /* 0x14 */
             uint32_t RSVD0[2];
    volatile uint32_t APB1RSTR;   /* 0x20 */
    volatile uint32_t APB2RSTR;   /* 0x24 */
             uint32_t RSVD1[2];
    volatile uint32_t AHB1ENR;    /* 0x30 */
    volatile uint32_t AHB2ENR;    /* 0x34 */
             uint32_t RSVD2[2];
    volatile uint32_t APB1ENR;    /* 0x40 */
    volatile uint32_t APB2ENR;    /* 0x44 */
} RCC_t;

/* ---- Flash Registers ---- */
typedef struct {
    volatile uint32_t ACR;
} FLASH_t;

/* ---- PWR Registers ---- */
typedef struct {
    volatile uint32_t CR;
    volatile uint32_t CSR;
} PWR_t;

/* ---- USART Registers ---- */
typedef struct {
    volatile uint32_t SR;
    volatile uint32_t DR;
    volatile uint32_t BRR;
    volatile uint32_t CR1;
    volatile uint32_t CR2;
    volatile uint32_t CR3;
    volatile uint32_t GTPR;
} USART_t;

/* ---- I2C Registers ---- */
typedef struct {
    volatile uint32_t CR1;
    volatile uint32_t CR2;
    volatile uint32_t OAR1;
    volatile uint32_t OAR2;
    volatile uint32_t DR;
    volatile uint32_t SR1;
    volatile uint32_t SR2;
    volatile uint32_t CCR;
    volatile uint32_t TRISE;
    volatile uint32_t FLTR;
} I2C_t;

/* ---- ADC Registers ---- */
typedef struct {
    volatile uint32_t SR;
    volatile uint32_t CR1;
    volatile uint32_t CR2;
    volatile uint32_t SMPR1;
    volatile uint32_t SMPR2;
             uint32_t RSVD[4];
    volatile uint32_t HTR;
    volatile uint32_t LTR;
    volatile uint32_t SQR1;
    volatile uint32_t SQR2;
    volatile uint32_t SQR3;
             uint32_t RSVD2[5];
    volatile uint32_t DR;
} ADC_t;

typedef struct {
    volatile uint32_t CSR;
    volatile uint32_t CCR;
} ADC_COM_t;

/* ---- SysTick Registers ---- */
typedef struct {
    volatile uint32_t CTRL;
    volatile uint32_t LOAD;
    volatile uint32_t VAL;
    volatile uint32_t CALIB;
} STK_t;

/* ---- Peripheral Pointers ---- */
#define GPIOA    ((GPIO_t   *) GPIOA_BASE)
#define GPIOB    ((GPIO_t   *) GPIOB_BASE)
#define RCC      ((RCC_t    *) RCC_BASE)
#define FLASH    ((FLASH_t  *) FLASH_R_BASE)
#define PWR      ((PWR_t    *) PWR_BASE)
#define USART2   ((USART_t  *) USART2_BASE)
#define I2C1     ((I2C_t    *) I2C1_BASE)
#define ADC1     ((ADC_t    *) ADC1_BASE)
#define ADCCOM   ((ADC_COM_t*) ADCCOM_BASE)
#define STK      ((STK_t    *) SYSTICK_BASE)

/* NVIC direct register access */
#define NVIC_ISER  ((volatile uint32_t *) NVIC_ISER_BASE)
#define NVIC_IPR   ((volatile uint8_t  *) NVIC_IPR_BASE)
#define USART2_IRQn  38U

/* ---- Bit helpers ---- */
#define BIT(n)          (1UL << (n))
#define SETB(r,b)       ((r) |=  (b))
#define CLRB(r,b)       ((r) &= ~(b))
#define READB(r,b)      ((r) &   (b))

/* ===================================================================
   PART B: PROJECT CONSTANTS
   =================================================================== */

#define SYS_HZ          84000000UL
#define APB1_HZ         42000000UL

/* Relay pins (GPIOA) */
#define RL1   BIT(1)    /* PA1 - Light 1 */
#define RL2   BIT(6)    /* PA6 - Light 2 */
#define RF1   BIT(4)    /* PA4 - Fan 1   */
#define RF2   BIT(5)    /* PA5 - Fan 2   */
#define RALL  (RL1|RL2|RF1|RF2)

/* LCD (PCF8574 at 0x27) */
#define LCD_ADDR   (0x27u << 1)   /* 0x4E write address */
#define LCD_BL     0x08u          /* backlight bit      */
#define LCD_ROW0   0x80u
#define LCD_ROW1   0xC0u

/* UART baud */
#define BRR_9600   (APB1_HZ / 9600UL)

/* Temperature reading interval */
#define TEMP_MS    2000UL

/* Command buffer */
#define CMDSZ      32u

/* ===================================================================
   PART C: GLOBAL VARIABLES
   =================================================================== */

volatile uint32_t  ms          = 0;
uint8_t            relay[4]    = {0,0,0,0};  /* L1 L2 F1 F2 */
float              temperature = 0.0f;
uint8_t            temp_ready  = 0;
volatile char      cmd_buf[CMDSZ];
volatile uint8_t   cmd_len     = 0;
volatile uint8_t   cmd_rdy     = 0;
uint32_t           t_temp      = 0;
uint32_t           t_lcd       = 0;

/* ===================================================================
   PART D: FUNCTION PROTOTYPES
   =================================================================== */

void clock_init(void);
void tick_init(void);
void gpio_init(void);
void uart_init(void);
void i2c_init(void);
void adc_init(void);
void lcd_init(void);

void delay_ms(uint32_t n);
void delay_us(uint32_t n);

void relay_ctrl(uint32_t pin, uint8_t on);
void relay_all(uint8_t on);

void u_putc(char c);
void u_puts(const char *s);
void u_putln(const char *s);
void u_float(float v);

void i2c_start(void);
void i2c_stop(void);
void i2c_addr(uint8_t a);
void i2c_byte(uint8_t d);
void lcd_i2c(uint8_t d);
void lcd_nib(uint8_t n, uint8_t rs);
void lcd_raw(uint8_t b, uint8_t rs);
void lcd_cmd(uint8_t c);
void lcd_chr(uint8_t c);
void lcd_clr(void);
void lcd_pos(uint8_t r, uint8_t c);
void lcd_str(const char *s);
void lcd_flt(float v);

float adc_temp(void);
void  cmd_run(char *s);
void  cmd_up(char *s);
void  cmd_status(void);
void  app_lcd(void);
void  app_temp(void);

void SysTick_Handler(void);
void USART2_IRQHandler(void);

/* ===================================================================
   PART E: MAIN
   =================================================================== */

int main(void)
{
    clock_init();
    tick_init();
    gpio_init();
    uart_init();
    i2c_init();
    adc_init();
    lcd_init();

    /* Boot screen on LCD */
    lcd_clr();
    lcd_pos(0,2); lcd_str("Smart Home");
    lcd_pos(1,2); lcd_str("Controller");
    delay_ms(2000);
    lcd_clr();
    lcd_pos(0,0); lcd_str("Temp: --.- C");
    lcd_pos(1,0); lcd_str("L0 L0 F0 F0");

    /* Welcome on UART */
    u_putln("================================");
    u_putln("  Smart Home  STM32F401RBTx");
    u_putln("  Pure Register | Keil V5");
    u_putln("================================");
    u_putln("  L1_ON  L1_OFF  L2_ON  L2_OFF");
    u_putln("  F1_ON  F1_OFF  F2_ON  F2_OFF");
    u_putln("  ALL_ON  ALL_OFF  STATUS  TEMP");
    u_putln("================================");

    while (1) {
        /* Process any received command */
        if (cmd_rdy) {
            char local[CMDSZ];
            strncpy(local, (const char *)cmd_buf, CMDSZ - 1);
            local[CMDSZ-1] = '\0';
            cmd_len = 0;
            cmd_rdy = 0;
            cmd_run(local);
        }

        /* Read temperature every 2 s */
        if ((ms - t_temp) >= TEMP_MS) {
            app_temp();
            t_temp = ms;
        }

        /* Refresh LCD every 500 ms */
        if ((ms - t_lcd) >= 500UL) {
            app_lcd();
            t_lcd = ms;
        }

        delay_ms(5);
    }
}

/* ===================================================================
   PART F: CLOCK  (HSI 16MHz -> PLL -> 84MHz)
   =================================================================== */

void clock_init(void)
{
    /* 1 - Enable HSI */
    SETB(RCC->CR, BIT(0));
    while (!READB(RCC->CR, BIT(1)));

    /* 2 - Flash: 2 wait states + caches */
    FLASH->ACR = BIT(10)|BIT(9)|BIT(8)|(2UL<<0);

    /* 3 - Power: VOS Scale 2 */
    SETB(RCC->APB1ENR, BIT(28));
    PWR->CR = (PWR->CR & ~(3UL<<14)) | (2UL<<14);

    /* 4 - PLL: /16 * 336 / 4 = 84 MHz */
    RCC->PLLCFGR = (16UL << 0) | (336UL << 6) | (1UL << 16) | (7UL << 24);

    /* 5 - Enable PLL */
    SETB(RCC->CR, BIT(24));
    while (!READB(RCC->CR, BIT(25)));

    /* 6 - Bus dividers: AHB/1, APB1/2, APB2/1 */
    RCC->CFGR = (4UL << 10);   /* APB1 = /2 */

    /* 7 - Switch to PLL */
    SETB(RCC->CFGR, (2UL << 0));
    while ((RCC->CFGR & (3UL<<2)) != (2UL<<2));
}

/* ===================================================================
   PART G: SYSTICK  (1 ms tick)
   =================================================================== */

void tick_init(void)
{
    STK->LOAD = (SYS_HZ / 1000UL) - 1UL;
    STK->VAL  = 0;
    STK->CTRL = BIT(2)|BIT(1)|BIT(0);  /* AHB clk, interrupt, enable */
}

void delay_ms(uint32_t n)
{
    uint32_t s = ms;
    while ((ms - s) < n);
}

void delay_us(uint32_t n)
{
    volatile uint32_t c = n * 12UL;
    while (c--);
}

/* ===================================================================
   PART H: GPIO
   =================================================================== */

void gpio_init(void)
{
    SETB(RCC->AHB1ENR, BIT(0)|BIT(1));  /* GPIOA + GPIOB clocks */

    /* PA0 = Analog (LM35 ADC) */
    SETB(GPIOA->MODER, (3UL<<(0*2)));

    /* PA1 = Output (Relay Light1) */
    CLRB(GPIOA->MODER, (3UL<<(1*2)));
    SETB(GPIOA->MODER, (1UL<<(1*2)));

    /* PA2 = AF7 (UART2 TX) */
    CLRB(GPIOA->MODER,  (3UL<<(2*2)));
    SETB(GPIOA->MODER,  (2UL<<(2*2)));
    CLRB(GPIOA->AFR[0], (0xFUL<<(2*4)));
    SETB(GPIOA->AFR[0], (7UL <<(2*4)));

    /* PA3 = AF7 (UART2 RX) */
    CLRB(GPIOA->MODER,  (3UL<<(3*2)));
    SETB(GPIOA->MODER,  (2UL<<(3*2)));
    CLRB(GPIOA->AFR[0], (0xFUL<<(3*4)));
    SETB(GPIOA->AFR[0], (7UL <<(3*4)));

    /* PA4 = Output (Relay Fan1) */
    CLRB(GPIOA->MODER, (3UL<<(4*2)));
    SETB(GPIOA->MODER, (1UL<<(4*2)));

    /* PA5 = Output (Relay Fan2) */
    CLRB(GPIOA->MODER, (3UL<<(5*2)));
    SETB(GPIOA->MODER, (1UL<<(5*2)));

    /* PA6 = Output (Relay Light2) */
    CLRB(GPIOA->MODER, (3UL<<(6*2)));
    SETB(GPIOA->MODER, (1UL<<(6*2)));

    /* Relay pins: push-pull, no pull */
    CLRB(GPIOA->OTYPER, RALL);
    CLRB(GPIOA->ODR, RALL);   /* all OFF initially */

    /* PB6 = AF4 I2C1 SCL (open-drain, pull-up) */
    CLRB(GPIOB->MODER,  (3UL<<(6*2)));
    SETB(GPIOB->MODER,  (2UL<<(6*2)));
    SETB(GPIOB->OTYPER, BIT(6));
    SETB(GPIOB->OSPEEDR,(3UL<<(6*2)));
    CLRB(GPIOB->PUPDR,  (3UL<<(6*2)));
    SETB(GPIOB->PUPDR,  (1UL<<(6*2)));
    CLRB(GPIOB->AFR[0], (0xFUL<<(6*4)));
    SETB(GPIOB->AFR[0], (4UL <<(6*4)));

    /* PB7 = AF4 I2C1 SDA (open-drain, pull-up) */
    CLRB(GPIOB->MODER,  (3UL<<(7*2)));
    SETB(GPIOB->MODER,  (2UL<<(7*2)));
    SETB(GPIOB->OTYPER, BIT(7));
    SETB(GPIOB->OSPEEDR,(3UL<<(7*2)));
    CLRB(GPIOB->PUPDR,  (3UL<<(7*2)));
    SETB(GPIOB->PUPDR,  (1UL<<(7*2)));
    CLRB(GPIOB->AFR[0], (0xFUL<<(7*4)));
    SETB(GPIOB->AFR[0], (4UL <<(7*4)));
}

void relay_ctrl(uint32_t pin, uint8_t on)
{
    if (on) SETB(GPIOA->ODR, pin);
    else    CLRB(GPIOA->ODR, pin);
}

void relay_all(uint8_t on)
{
    if (on) SETB(GPIOA->ODR, RALL);
    else    CLRB(GPIOA->ODR, RALL);
    relay[0]=relay[1]=relay[2]=relay[3]=on;
}

/* ===================================================================
   PART I: UART2  (9600, 8N1, interrupt RX)
   =================================================================== */

void uart_init(void)
{
    SETB(RCC->APB1ENR, BIT(17));   /* USART2 clock */

    USART2->BRR = (uint32_t)BRR_9600;
    USART2->CR1 = BIT(13)|BIT(5)|BIT(3)|BIT(2);
    /* UE=13, RXNEIE=5, TE=3, RE=2 */

    /* Enable USART2 IRQ in NVIC */
    NVIC_ISER[USART2_IRQn >> 5] = BIT(USART2_IRQn & 0x1F);
    NVIC_IPR[USART2_IRQn]       = (1U << 4);
}

void u_putc(char c)
{
    while (!READB(USART2->SR, BIT(7)));
    USART2->DR = (uint8_t)c;
}

void u_puts(const char *s)  { while (*s) u_putc(*s++); }
void u_putln(const char *s) { u_puts(s); u_putc('\r'); u_putc('\n'); }

void u_float(float v)
{
    char b[14];
    int32_t i = (int32_t)v;
    int32_t d = (int32_t)((v-(float)i)*10.0f);
    if (d<0) d=-d;
    sprintf(b, "%ld.%ld", (long)i, (long)d);
    u_puts(b);
}

/* ===================================================================
   PART J: I2C1  (100 kHz, for LCD)
   =================================================================== */

void i2c_init(void)
{
    SETB(RCC->APB1ENR, BIT(21));   /* I2C1 clock */

    CLRB(I2C1->CR1, BIT(0));       /* disable PE first */
    I2C1->CR2   = 42UL;            /* FREQ = 42 MHz */
    I2C1->CCR   = 210UL;           /* 100 kHz */
    I2C1->TRISE = 43UL;
    SETB(I2C1->CR1, BIT(0));       /* enable PE */
}

void i2c_start(void)
{
    SETB(I2C1->CR1, BIT(8));
    while (!READB(I2C1->SR1, BIT(0)));
}

void i2c_stop(void)
{
    SETB(I2C1->CR1, BIT(9));
    uint32_t t=50000; while(READB(I2C1->SR2,BIT(1))&&t--);
}

void i2c_addr(uint8_t a)
{
    I2C1->DR = a;
    uint32_t t=100000;
    while (!READB(I2C1->SR1, BIT(1)) && t--);
    (void)I2C1->SR1; (void)I2C1->SR2;   /* clear ADDR */
}

void i2c_byte(uint8_t d)
{
    I2C1->DR = d;
    uint32_t t=100000;
    while (!READB(I2C1->SR1, BIT(2)) && t--);   /* BTF */
}

/* ===================================================================
   PART K: LCD  (16x2 with PCF8574 I2C backpack)
   =================================================================== */

void lcd_i2c(uint8_t d)
{
    i2c_start();
    i2c_addr(LCD_ADDR);
    i2c_byte(d | LCD_BL);
    i2c_stop();
    delay_us(50);
}

void lcd_nib(uint8_t n, uint8_t rs)
{
    uint8_t d = ((n&0xF)<<4) | LCD_BL | (rs?1:0);
    lcd_i2c(d | 0x04);    /* EN high */
    delay_us(1);
    lcd_i2c(d & ~0x04);   /* EN low  */
    delay_us(50);
}

void lcd_raw(uint8_t b, uint8_t rs)
{
    lcd_nib(b>>4,  rs);
    lcd_nib(b&0xF, rs);
}

void lcd_cmd(uint8_t c) { lcd_raw(c, 0); delay_us(50); }
void lcd_chr(uint8_t c) { lcd_raw(c, 1); delay_us(50); }

void lcd_clr(void)             { lcd_cmd(0x01); delay_ms(2); }
void lcd_pos(uint8_t r,uint8_t c)
{
    lcd_cmd((r==0 ? LCD_ROW0 : LCD_ROW1) + c);
}
void lcd_str(const char *s)    { while(*s) lcd_chr((uint8_t)*s++); }

void lcd_flt(float v)
{
    char b[12];
    int32_t i=(int32_t)v, d=(int32_t)((v-(float)i)*10.0f);
    if(d<0) d=-d;
    sprintf(b,"%ld.%ld",(long)i,(long)d);
    lcd_str(b);
}

void lcd_init(void)
{
    delay_ms(50);
    lcd_nib(0x03,0); delay_ms(5);
    lcd_nib(0x03,0); delay_ms(1);
    lcd_nib(0x03,0); delay_ms(1);
    lcd_nib(0x02,0); delay_ms(1);
    lcd_cmd(0x28);   /* 4-bit, 2-line, 5x8 */
    lcd_cmd(0x0C);   /* display on, cursor off */
    lcd_cmd(0x01);   /* clear */
    lcd_cmd(0x06);   /* entry mode */
    delay_ms(5);
}

/* ===================================================================
   PART L: ADC1  (LM35 on PA0, channel 0)
   =================================================================== */

void adc_init(void)
{
    SETB(RCC->APB2ENR, BIT(8));   /* ADC1 clock */

    ADCCOM->CCR = (1UL<<16);      /* prescaler /4 (84/4=21MHz) */

    ADC1->CR1  = 0;
    ADC1->CR2  = BIT(0);          /* ADON */
    ADC1->SQR1 = 0;               /* 1 conversion */
    ADC1->SQR3 = 0;               /* CH 0 */
    ADC1->SMPR2= (7UL<<0);        /* CH0: 480 cycles */

    delay_ms(1);
}

float adc_temp(void)
{
    SETB(ADC1->CR2, BIT(30));            /* SWSTART */
    while (!READB(ADC1->SR, BIT(1)));   /* wait EOC */
    uint16_t raw = (uint16_t)(ADC1->DR & 0x0FFF);
    return ((float)raw * 3300.0f / 4095.0f) / 10.0f;  /* LM35: 10mV/°C */
}

/* ===================================================================
   PART M: COMMAND HANDLER
   =================================================================== */

void cmd_up(char *s)
{
    for (; *s; s++)
        if (*s>='a' && *s<='z') *s -= 32;
}

void cmd_run(char *s)
{
    cmd_up(s);

    /* Light 1 */
    if      (!strcmp(s,"L1_ON"))  { relay_ctrl(RL1,1); relay[0]=1; u_putln("Light1 ON");  }
    else if (!strcmp(s,"L1_OFF")) { relay_ctrl(RL1,0); relay[0]=0; u_putln("Light1 OFF"); }
    /* Light 2 */
    else if (!strcmp(s,"L2_ON"))  { relay_ctrl(RL2,1); relay[1]=1; u_putln("Light2 ON");  }
    else if (!strcmp(s,"L2_OFF")) { relay_ctrl(RL2,0); relay[1]=0; u_putln("Light2 OFF"); }
    /* Fan 1 */
    else if (!strcmp(s,"F1_ON"))  { relay_ctrl(RF1,1); relay[2]=1; u_putln("Fan1 ON");    }
    else if (!strcmp(s,"F1_OFF")) { relay_ctrl(RF1,0); relay[2]=0; u_putln("Fan1 OFF");   }
    /* Fan 2 */
    else if (!strcmp(s,"F2_ON"))  { relay_ctrl(RF2,1); relay[3]=1; u_putln("Fan2 ON");    }
    else if (!strcmp(s,"F2_OFF")) { relay_ctrl(RF2,0); relay[3]=0; u_putln("Fan2 OFF");   }
    /* All */
    else if (!strcmp(s,"ALL_ON")) { relay_all(1); u_putln("All ON");  }
    else if (!strcmp(s,"ALL_OFF")){ relay_all(0); u_putln("All OFF"); }
    /* Status */
    else if (!strcmp(s,"STATUS")) { cmd_status(); }
    /* Temp */
    else if (!strcmp(s,"TEMP")) {
        if (temp_ready) { u_puts("Temp: "); u_float(temperature); u_putln(" C"); }
        else              u_putln("Temp: Not ready yet");
    }
    else { u_puts("Unknown: "); u_putln(s); }
}

void cmd_status(void)
{
    u_putln("--- Status ---");
    u_puts("Light1: "); u_putln(relay[0]?"ON":"OFF");
    u_puts("Light2: "); u_putln(relay[1]?"ON":"OFF");
    u_puts("Fan1  : "); u_putln(relay[2]?"ON":"OFF");
    u_puts("Fan2  : "); u_putln(relay[3]?"ON":"OFF");
    if (temp_ready) { u_puts("Temp  : "); u_float(temperature); u_putln(" C"); }
    else              u_putln("Temp  : --");
    u_putln("--------------");
}

/* ===================================================================
   PART N: APPLICATION UPDATE FUNCTIONS
   =================================================================== */

void app_temp(void)
{
    temperature = adc_temp();
    temp_ready  = 1;
}

/*
 * LCD layout:
 *  Row 0:  Temp:28.5C
 *  Row 1:  L1 L0 F1 F0
 */
void app_lcd(void)
{
    char b[17];

    lcd_pos(0, 0);
    if (temp_ready) {
        lcd_str("Temp:");
        lcd_flt(temperature);
        lcd_str("C   ");
    } else {
        lcd_str("Temp: --.- C    ");
    }

    lcd_pos(1, 0);
    sprintf(b, "L%d L%d F%d F%d      ",
            relay[0], relay[1], relay[2], relay[3]);
    lcd_str(b);
}

/* ===================================================================
   PART O: INTERRUPT HANDLERS
   =================================================================== */

/* 1ms system tick */
void SysTick_Handler(void)
{
    ms++;
}

/* Receive one byte at a time, build command until CR/LF */
void USART2_IRQHandler(void)
{
    if (READB(USART2->SR, BIT(5))) {          /* RXNE */
        char c = (char)(USART2->DR & 0xFF);

        if (c == '\r' || c == '\n') {
            if (cmd_len > 0) {
                cmd_buf[cmd_len] = '\0';
                cmd_rdy = 1;
            }
        } else if (cmd_len < CMDSZ - 1) {
            cmd_buf[cmd_len++] = c;
        }
    }
}

/* ===================================================================
   END OF FILE
   =================================================================== */
