#include <stdint.h>
#include <stm32f10x.h>
#include <spi1_control.h>

// старое
// void delay(uint32_t ticks) {
// 	for (int i=0; i<ticks; i++) {
// 		__NOP();
// 	}
// }

void display_pins_init(void){
	// Тактирование портов GPIOA, включение альтернативных функций
	RCC->APB2ENR |= RCC_APB2ENR_IOPAEN | RCC_APB2ENR_AFIOEN;

	// Настройка порта PA7 DIN
	// 	Сброс настроек порта
	GPIOA->CRL &= ~(GPIO_CRL_MODE7 | GPIO_CRL_CNF7);
	// 	Ставим MODE7: 11 (50 МГц); CNF7: 10 (alternate function push pull)
	GPIOA->CRL |= GPIO_CRL_MODE7 | GPIO_CRL_CNF7_1;

	// Настройка порта PA5 CLK
	// 	Аналогично PA7
	GPIOA->CRL &= ~(GPIO_CRL_MODE5 | GPIO_CRL_CNF5);
    GPIOA->CRL |= GPIO_CRL_MODE5 | GPIO_CRL_CNF5_1;

	// Настройка порта PA2 - \\RES
	//  Настраиваем как General Purpose Output Push-Pull
	GPIOA->CRL &= ~(GPIO_CRL_MODE2 | GPIO_CRL_CNF2);
	GPIOA-> CRL |= GPIO_CRL_MODE2;

	// Настройка порта PA1 - DC
	GPIOA->CRL &= ~(GPIO_CRL_MODE1 | GPIO_CRL_CNF1);
	GPIOA-> CRL |= GPIO_CRL_MODE1;

	// Настройка порта PA4 - CS
	GPIOA->CRL &= ~(GPIO_CRL_MODE4 | GPIO_CRL_CNF4);
	GPIOA-> CRL |= GPIO_CRL_MODE4;

	SPI1_Init();
}

void delay_us(uint32_t us) {
	__asm volatile (
		"push {r0}\r\n"
		"mov R0, %0\r\n"
		"_loop:\r\n"
			"cmp R0, #0\r\n"
			"beq _exit\r\n"
			"sub R0, R0, #1\r\n"
			"nop\r\n"
			"b _loop\r\n"
		"_exit:\r\n"
		"pop {r0}\r\n"
		:: "r"(9*us) //for 72Mhz
	);
}

void display_cmd(uint8_t cmd) {
	GPIOA->ODR &= ~GPIO_ODR_ODR4; // CS=0
	GPIOA->ODR &= ~GPIO_ODR_ODR1; // DC=0 - команда
	delay_us(10);
	SPI1_Write(cmd);
	GPIOA->ODR |= GPIO_ODR_ODR4; // CS=1
}

void display_data(uint8_t data) {
	GPIOA->ODR &= ~GPIO_ODR_ODR4; // CS=0
	GPIOA->ODR |= GPIO_ODR_ODR1; // DC=1 - данные
	delay_us(10);
	SPI1_Write(data);
	GPIOA->ODR |= GPIO_ODR_ODR4; // CS=1
}

void display_reset(void) {
	GPIOA->ODR &= ~GPIO_ODR_ODR2; //RES=0
	delay_us(11000);
	GPIOA->ODR |= GPIO_ODR_ODR2; //RES=1
	delay_us(11000);
}

void display_on(void){
	display_cmd(0xAF);
}

void display_off(void) {
	display_cmd(0xAE);
}

void display_init(void) {
	
	display_off();

	// Остановка прокрутки
	display_cmd(0x2E);

	// Настраиваем частоту 
	display_cmd(0xD5);
	display_cmd(0x80);

	// Включаем множитель напряжения
	display_cmd(0x8D);
	display_cmd(0x14);

	// Задаём начальную строку отображения
	display_cmd(0x40);

	// Segment Re-Map
	display_cmd(0xA0);

	// Задаём сканирование строк сверху вниз
	display_cmd(0xC0);

	// MUX ratio (по сути, задаём количество строк)
	display_cmd(0xA8);
	display_cmd(63);

	// Display offset
	display_cmd(0xD3);
	display_cmd(0);

	// Настраиваем горизонтальную адресацию
	display_cmd(0x20);
	display_cmd(0x00);

	// Задаём адреса столбцов начала и конца
	display_cmd(0x21);
	display_cmd(0);
	display_cmd(127);

	// Задаём адреса страниц начала и конца
	display_cmd(0x22);
	display_cmd(0);
	display_cmd(7);

	// Задаём контраст 
	display_cmd(0x81);
	display_cmd(0x7F);

	// начинаем идти со страницы 0, столбца 0.
	display_cmd(0xB0); 
	display_cmd(0x00);        
	display_cmd(0x10);  
	
	// Нормальная настройка дисплея: 1 в RAM - пиксель включен, 0 - выключен. комментарий так как хочу чтобы для проверки работоспособности дисплей включился.
	display_cmd(0xA6);

	display_on();
}

// Идём со страницы 0 столбца 0 до стр 7, столб 127 слева направо сверху вниз
// и расчерчиваем дисплей квадратиками 8x8 (получаем доску 8x16)
// (можно получить именно шахматную 8x8, если будем каждую страницу делить на 8 блоков по 16 пикселей,
// но тогда доска будет не из квадратиков, а прямоугольников)
void draw_chess_board(void) {
	 for (uint8_t page = 0; page < 8; page++) {
        for (uint8_t block = 0; block < 16; block++) { 
            uint8_t color = ((page + block) % 2 == 0) ? 0xFF : 0x00;
            for (uint8_t i = 0; i < 8; i++) {
				display_data(color); 
            }
        }
    }
}


int __attribute((noreturn)) main(void) {
	display_pins_init();

	display_reset();
	
	display_init();
	
	draw_chess_board();
	
	while(1);
}
