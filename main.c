#include <stdint.h>
#include <stdbool.h>
#include <stm32f10x.h>
#include <uart_control.h>

// старое
// void delay(uint32_t ticks) {
// 	for (int i=0; i<ticks; i++) {
// 		__NOP();
// 	}
// }

#define BUF_LENGTH 64U
// множитель операндов, чтобы можно
// было работать с десятичными дробями
#define FRACTION_SCALE 1000U
// множитель результата, снова для
// работы с десятичными дробями
#define RESULT_SCALE 1000000U
#define WRONG_FORMAT "Error: expected a+b; a-b; a/b or a*b.\r\n"
#define ZERO_DIVISION "Error: division by zero.\r\n"
#define WRONG_OPERATOR "Error: expected '+', '-', '/' or '*' operator.\r\n"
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

static char readBuf[BUF_LENGTH];
static uint8_t readIdx = 0;

void write_text(const char *text){
	while (*text != '\0')
		UART1_Write(*text++);
}

static bool is_digit(const char c) {
	return c >= '0' && c <='9';
}

static bool is_whitespace(const char c){
	return c == '\t' || c == ' ';
}

static bool is_operand(const char c){
	return c == '+' || c == '-' ||
	 c == '/' || c == '*';
}

const char *skip_spaces(const char *expr){
	while (is_whitespace(*expr)) {
		expr++;
	}
	return expr;
}

bool read_number(const char **expr_ptr, int32_t *target) {
	const char *reading = skip_spaces(*expr_ptr);
	bool negative = *reading == '-';
	
	if(*reading == '+' || *reading == '-'){
		reading++;
	}

	bool has_digit = is_digit(*reading);
	int32_t integer = 0;
	while(is_digit(*reading)){
		integer = 10*integer + ((*reading) - '0');
		reading++;
		if(integer >= 1000000){
			return false;
		}
	}

	int32_t fractional = 0;
	if (*reading == '.'){
		reading++;
		has_digit = has_digit || is_digit(*reading);
		uint16_t place = FRACTION_SCALE / 10U;
		while(is_digit(*reading)){
			if(place == 0){
				return false;
			}
			fractional += (*reading - '0') * place;
			place /= 10U;
			reading++;
		}
	}

	if (!has_digit){
		return false;
	}

	int32_t scaled = integer * FRACTION_SCALE + fractional;
	*expr_ptr = skip_spaces(reading);
	*target = negative ? -scaled : scaled;

	return true;
}

void write_eval_res(int64_t res){
	int64_t abs;
	if (res < 0){
		UART1_Write('-');
		abs = -res;
	} else{
		abs = res;
	}

	int64_t integer = abs / RESULT_SCALE;
	int32_t fractional = abs % RESULT_SCALE;
	
	uint8_t integer_digits[20];
	uint8_t count = 0;
	do {
		integer_digits[count] = integer%10U;
		count++;
		integer/=10U;
	} while (integer != 0);
	
	while(count!=0){
		count--;
		UART1_Write(integer_digits[count] + '0');
	}

	if (fractional == 0){
		return;
	}

	UART1_Write('.');
	for(uint32_t place = RESULT_SCALE / 10U; place != 0; place /= 10U){
		UART1_Write(fractional/place + '0');
		fractional %= place;
	}
	
}

void eval_expr(const char* expr){
	int32_t left, right;
	write_text("\r\n");
	write_text(expr);
	if(*expr == '\0' || !read_number(&expr, &left)){
		write_text("\r\n");
		write_text(WRONG_FORMAT);
		return;
	}

	char operation = *expr;
	expr++;

	if(*expr == '\0' || !read_number(&expr, &right)){
		write_text("\r\n");
		write_text(WRONG_FORMAT);
		return;
	}

	if(*skip_spaces(expr) != '\0'){
		write_text("\r\n");
		write_text(WRONG_FORMAT);
		return;
	}

	int64_t res;
	switch (operation){
		case('+'):
			res = ((int64_t)left + right) * FRACTION_SCALE;
			break;
		case('-'):
			res = ((int64_t)left - right) * FRACTION_SCALE;
			break;
		case('*'):
			res = (int64_t)left * right;
			break;
		case('/'):
			if (right == 0){
				write_text("\r\n");
				write_text(ZERO_DIVISION);
			}
			res = ((int64_t)left * RESULT_SCALE / right);
			break;
		default:
			write_text("\r\n");
			write_text(WRONG_OPERATOR);
			return;
	}
	write_text(" = ");
	write_eval_res(res);
	write_text("\r\n");
}

int __attribute((noreturn)) main(void) {
	UART1_Init();
	char c;
	while(1) {
		c = UART1_Read();
		if (c == '\n' || c == '\0' || readIdx >= BUF_LENGTH - 1) {
			readBuf[readIdx] = '\0';
			readIdx = 0;
			eval_expr(readBuf);
		} else {
			readBuf[readIdx] = c;
			readIdx++;
		}
	}
}
