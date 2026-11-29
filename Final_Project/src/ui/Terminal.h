/**
 * @file Terminal.h
 * @brief The only platform-specific code: colors, screen control and key input.
 *
 * Output uses ANSI escape sequences, which macOS, Linux and Windows 10+
 * terminals all understand (on Windows we switch them on in init()).
 *
 * Key input for game mode is read one key at a time without waiting for
 * Enter: termios "raw mode" on macOS/Linux, _getch() on Windows. When input
 * is a pipe or a file (a scripted demo), keys are read from each line
 * instead, so the program can also be driven by a script.
 */
#ifndef TERMINAL_H
#define TERMINAL_H

#include <string>

namespace terminal {

/** Enables ANSI escape sequences on Windows. Safe to call anywhere. */
void init();

/**
 * Turns all escape sequences on or off. With them off (--no-color), the
 * program prints plain text only, so it also works in simple consoles such
 * as an IDE's output window: screens scroll instead of being redrawn.
 */
void setAnsiEnabled(bool enabled);
bool ansiEnabled();

void clearScreen();   // erase everything, cursor to the top-left
void hideCursor();
void showCursor();
void flush();
void sleepMs(int milliseconds);

/** Escape sequences to embed in a frame: cursor to top-left, erase below the cursor. */
std::string homeSequence();
std::string clearBelowSequence();

/** Reads one line from standard input. Returns false at end of input. */
bool readLine(std::string& line);

/** True if standard input is an interactive terminal (not a pipe or file). */
bool inputIsInteractive();

enum Key {
    KEY_EOF = -1,
    KEY_NONE = 0,
    KEY_UP = 1000,
    KEY_DOWN,
    KEY_LEFT,
    KEY_RIGHT
};

/**
 * Delivers single key presses while it exists, then restores the terminal.
 * Create one for the duration of game mode (RAII).
 */
class KeyReader {
public:
    KeyReader();
    ~KeyReader();
    KeyReader(const KeyReader&) = delete;
    KeyReader& operator=(const KeyReader&) = delete;

    /** Next key: a character, an arrow (KEY_UP...), or KEY_EOF at end of input. */
    int readKey();

private:
    int readFromLine();  // scripted input: hands out the characters of each line

    bool raw_;              // true when single keys come straight from the terminal
    std::string pending_;   // scripted input: the current line
    std::size_t position_;  // scripted input: next character to hand out
    struct Saved;           // the terminal settings to restore (platform-specific)
    Saved* saved_;
};

}  // namespace terminal

#endif  // TERMINAL_H
