#include "serial.h"
#include "stm32l4xx_hal.h"

#include <string.h>

static UART_HandleTypeDef serial;

bool serial_init(void)
{
	GPIO_InitTypeDef serial_pins = {0};

	// Turn on the GPIO and USART clocks before setting up the pins.
	__HAL_RCC_GPIOA_CLK_ENABLE();
	__HAL_RCC_USART2_CLK_ENABLE();

	// PA2 is TX and PA3 is RX. Both go to ST-LINK.
	serial_pins.Pin = GPIO_PIN_2 | GPIO_PIN_3;
	serial_pins.Mode = GPIO_MODE_AF_PP;
	serial_pins.Pull = GPIO_NOPULL;
	serial_pins.Speed = GPIO_SPEED_FREQ_LOW;
	serial_pins.Alternate = GPIO_AF7_USART2;
	HAL_GPIO_Init(GPIOA, &serial_pins);

	// Match the terminal's 115200 baud and 8N1 settings.
	serial.Instance = USART2;
	serial.Init.BaudRate = 115200;
	serial.Init.WordLength = UART_WORDLENGTH_8B;
	serial.Init.StopBits = UART_STOPBITS_1;
	serial.Init.Parity = UART_PARITY_NONE;
	serial.Init.Mode = UART_MODE_TX_RX;
	serial.Init.HwFlowCtl = UART_HWCONTROL_NONE;
	serial.Init.OverSampling = UART_OVERSAMPLING_16;

	return HAL_UART_Init(&serial) == HAL_OK;
}

void serial_write(const char *text)
{
	// Send the text without its trailing NUL.
	uint16_t length = (uint16_t)strlen(text);

	// Give the whole write up to 100 ms.
	HAL_UART_Transmit(&serial, (uint8_t *)text, length, 100);
}

bool serial_read_byte(char *character)
{
	return HAL_UART_Receive(&serial, (uint8_t *)character, 1, HAL_MAX_DELAY) == HAL_OK;
}

bool serial_read_line(char *text, size_t capacity)
{
	// Skip a leftover LF on the next call if Enter sent CRLF.
	static bool skip_line_feed = false;
	size_t length = 0;
	bool too_long = false;
	char character;

	if (capacity == 0)
	{
		return false;
	}

	// Start with an empty string in case Enter comes first.
	text[0] = '\0';

	while (serial_read_byte(&character))
	{
		if (skip_line_feed)
		{
			skip_line_feed = false;

			if (character == '\n')
			{
				continue;
			}
		}

		if (character == '\r' || character == '\n')
		{
			skip_line_feed = (character == '\r');
			serial_write("\r\n");
			return !too_long;
		}

		// Discard the rest of a line that is too long before asking again.
		if (too_long)
		{
			continue;
		}

		// Backspace can arrive as BS or DEL.
		if (character == '\b' || character == '\x7f')
		{
			if (length > 0)
			{
				length--;
				text[length] = '\0';
				// Back up one space to erase the character. Back up again for the next key.
				serial_write("\b \b");
			}
		}
		// Only store printable ASCII in the line.
		else if (character >= ' ' && character <= '~')
		{
			// Save one slot for the NUL at the end.
			if (length == capacity - 1)
			{
				too_long = true;
				continue;
			}

			text[length] = character;
			length++;
			text[length] = '\0';

			// Echo each accepted character because the game handles line editing.
			char echo[2] = {character, '\0'};
			serial_write(echo);
		}
	}

	return false;
}
