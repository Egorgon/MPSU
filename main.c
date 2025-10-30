#include <avr/io.h>
#define F_CPU 11059200UL
#include <util/delay.h>
#include <avr/interrupt.h>

const uint8_t segments[] = {0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F};

uint16_t pulseWidth = 0; // Объявление переменной pulseWidth

int8_t Digit(int32_t d, uint8_t m)
{

    int8_t i = 5, a;
    while (i)
    {               // цикл по разрядам числа
        a = d % 10; // выделяем очередной разряд
        if (i-- == m)
            break; // выделен заданный разряд - уходим
        d /= 10;   // уменьшаем число в 10 раз
    }
    return (a);
}

int main(void)
{
    uint8_t i;
    DDRA = 0b00111110;
    DDRC = 0xFF;

    TCCR1A = 0;
    TCCR1B = (1 << CS11); 
    TCCR3A = (1 << COM3A1) | (1 << COM3B1) | (1 << COM3C1) | (1 << WGM30) | (1 << COM3A0) | (1 << COM3B0) | (1 << COM3C0);
    TCCR3B = (1 << WGM32) | (1 << CS31);
    DDRE = (1 << 3) | (1 << 4) | (1 << 5) | (1 << 6);
    EIMSK = (1 << INT7);
    EICRB = (1 << ISC70);
    sei();
    uint16_t dist;
    while (1)
    {
        PORTE |= (1 << 6);
        _delay_us(15);
        PORTE &= ~(1 << 6);
        _delay_ms(250);

        dist = pulseWidth/2; // примерно в см
        if (dist < 10) dist = 10;
        if (dist > 100) dist = 100;

        // Отображение расстояния на семисегментных индикаторах
        while (Digit(dist, i) == 0) // с помощью этого цикла мы убираем нули
        {
            PORTA |= (1 << i);
            PORTC = 0x0;
            _delay_us(20); // пауза
            PORTA &= ~(1 << i);
            i++; // переход в следующий разряд
        }

        while (i <= 5) // запоминает i при котором у нас первая не нулевая цифра и выводит последовательно оставшиеся цифры в разряды
        {
            PORTC = segments[Digit(dist, i)];
            PORTA |= (1 << i);
            // подача в регистр нужной последовательности, чтобы выбрать нужный разряд
            _delay_us(20);      // подача в регистр нужной последовательности, чтобы выбрать нужный разряд
            PORTA &= ~(1 << i); // ставим регистр в изначальное значение
            i++;                // переход в следующий разряд
        }
    }
}

ISR(INT7_vect)
{
    if ((PINE & (1 << 7)) != 0)
    {
        // Запись начала в старшую часть
        TCNT3H = 0;
        // Запись в младшую часть
        TCNT3L = 0;
    }
    else
    {
        // Чтение начала младшей части
        pulseWidth = TCNT3L;
        // Чтение старшей части
        pulseWidth |= (TCNT3H << 8);
    }
}