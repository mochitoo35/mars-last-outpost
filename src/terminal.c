#include "game_internal.h"
#include "colors.h"
#include "serial.h"

#include <ctype.h>

// Accept one digit from 1 through last_choice.
char read_menu_choice(char last_choice)
{
    char input[8];

    for (;;)
    {
        serial_write("Select an option: ");

        // Check the whole line so "12" does not count as option 1.
        if (serial_read_line(input, sizeof(input))
            && input[0] >= '1'
            && input[0] <= last_choice
            && input[1] == '\0')
        {
            return input[0];
        }

        serial_write(
            COLOR_AMBER "Enter one of the numbers shown above." COLOR_RESET "\r\n"
        );
    }
}

void wait_for_enter(void)
{
    char input[8];

    do
    {
        serial_write("\r\nPress Enter to return to the room. ");
    } while (!serial_read_line(input, sizeof(input)) || input[0] != '\0');
}

// Lowercase commands so the player can type them in either case.
bool read_command(char *input, size_t capacity)
{
    if (!serial_read_line(input, capacity))
    {
        return false;
    }

    for (char *c = input; *c != '\0'; ++c)
    {
        *c = (char)tolower((unsigned char)*c);
    }
    return true;
}

void write_number(uint32_t value)
{
    char digits[11];
    size_t position = sizeof(digits) - 1;
    digits[position] = '\0';

    // Fill in the digits from the right. The loop runs once even for zero.
    do
    {
        --position;
        digits[position] = (char)('0' + value % 10u);
        value /= 10u;
    } while (value != 0u);

    serial_write(&digits[position]);
}
