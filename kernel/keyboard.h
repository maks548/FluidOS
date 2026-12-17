/*
 * Read one character from the emulated PS/2 keyboard, if one is waiting.
 * Returns 1 when a character was written to `character`, otherwise 0.
 */
int keyboard_poll_char(char *character);
