/**
 * @file Terminal.cpp
 * @brief Platform-specific terminal handling (Windows vs. macOS/Linux).
 */
#include "ui/Terminal.h"

#include <cstdio>
#include <iostream>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <conio.h>
#include <io.h>
#include <windows.h>
#ifndef ENABLE_VIRTUAL_TERMINAL_PROCESSING
#define ENABLE_VIRTUAL_TERMINAL_PROCESSING 0x0004
#endif
#else
#include <poll.h>
#include <termios.h>
#include <time.h>
#include <unistd.h>
#endif

namespace terminal {

namespace {

/** Maps the last letter of an arrow-key escape sequence (ESC [ A..D) to a key code. */
int arrowFromLetter(int letter) {
    switch (letter) {
        case 'A': return KEY_UP;
        case 'B': return KEY_DOWN;
        case 'C': return KEY_RIGHT;
        case 'D': return KEY_LEFT;
        default: return KEY_NONE;
    }
}

const int CTRL_C = 3;

bool g_ansi = true;  // escape sequences on/off (see setAnsiEnabled)

}  // namespace

void setAnsiEnabled(bool enabled) { g_ansi = enabled; }
bool ansiEnabled() { return g_ansi; }

void init() {
#ifdef _WIN32
    HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode = 0;
    if (out != INVALID_HANDLE_VALUE && GetConsoleMode(out, &mode)) {
        SetConsoleMode(out, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
    }
    SetConsoleOutputCP(CP_UTF8);
#endif
}

void clearScreen() {
    if (g_ansi) std::cout << "\x1b[2J\x1b[H";
    else std::cout << "\n\n";  // plain mode: just separate screens
    std::cout << std::flush;
}
void hideCursor() {
    if (g_ansi) std::cout << "\x1b[?25l";
}
void showCursor() {
    if (g_ansi) std::cout << "\x1b[?25h" << std::flush;
}
void flush() { std::cout << std::flush; }

std::string homeSequence() { return g_ansi ? "\x1b[H" : ""; }
std::string clearBelowSequence() { return g_ansi ? "\x1b[J" : ""; }

void sleepMs(int milliseconds) {
    if (milliseconds <= 0) return;
#ifdef _WIN32
    Sleep(static_cast<DWORD>(milliseconds));
#else
    timespec duration;
    duration.tv_sec = milliseconds / 1000;
    duration.tv_nsec = static_cast<long>(milliseconds % 1000) * 1000000L;
    nanosleep(&duration, nullptr);
#endif
}

bool readLine(std::string& line) {
    if (!std::getline(std::cin, line)) return false;
    if (!line.empty() && line[line.size() - 1] == '\r') line.erase(line.size() - 1);
    return true;
}

bool inputIsInteractive() {
#ifdef _WIN32
    return _isatty(_fileno(stdin)) != 0;
#else
    return isatty(STDIN_FILENO) != 0;
#endif
}

// ---------------------------------------------------------------------------
// KeyReader
// ---------------------------------------------------------------------------

struct KeyReader::Saved {
#ifndef _WIN32
    termios settings;  // the terminal mode to restore when the game ends
#endif
    int placeholder = 0;
};

KeyReader::KeyReader() : raw_(false), position_(0), saved_(new Saved()) {
#ifdef _WIN32
    raw_ = inputIsInteractive();  // _getch() reads single keys without any setup
#else
    if (inputIsInteractive() && tcgetattr(STDIN_FILENO, &saved_->settings) == 0) {
        termios raw = saved_->settings;
        // No line buffering, no echo, and Ctrl+C arrives as a key so we can restore the terminal.
        raw.c_lflag &= ~static_cast<tcflag_t>(ICANON | ECHO | ISIG);
        raw.c_cc[VMIN] = 1;  // read() returns as soon as one byte is available
        raw.c_cc[VTIME] = 0;
        raw_ = (tcsetattr(STDIN_FILENO, TCSANOW, &raw) == 0);
    }
#endif
}

KeyReader::~KeyReader() {
#ifndef _WIN32
    if (raw_) {
        tcflush(STDIN_FILENO, TCIFLUSH);  // discard keys pressed after the game ended
        tcsetattr(STDIN_FILENO, TCSANOW, &saved_->settings);
    }
#endif
    delete saved_;
}

int KeyReader::readKey() {
    if (!raw_) return readFromLine();

#ifdef _WIN32
    int c = _getch();
    if (c == 0 || c == 224) {  // arrow keys arrive as a prefix code followed by a second code
        switch (_getch()) {
            case 72: return KEY_UP;
            case 80: return KEY_DOWN;
            case 75: return KEY_LEFT;
            case 77: return KEY_RIGHT;
            default: return KEY_NONE;
        }
    }
    return c == CTRL_C ? 'q' : c;
#else
    unsigned char c = 0;
    if (read(STDIN_FILENO, &c, 1) != 1) return KEY_EOF;
    if (c == 27) {
        // Arrow keys send ESC [ A/B/C/D in one burst. Wait briefly for the rest;
        // if nothing follows, it was a plain Escape key.
        pollfd pending;
        pending.fd = STDIN_FILENO;
        pending.events = POLLIN;
        pending.revents = 0;
        if (poll(&pending, 1, 50) > 0) {
            unsigned char bracket = 0;
            unsigned char letter = 0;
            if (read(STDIN_FILENO, &bracket, 1) == 1 && bracket == '[' &&
                read(STDIN_FILENO, &letter, 1) == 1) {
                return arrowFromLetter(letter);
            }
        }
        return 27;
    }
    return c == CTRL_C ? 'q' : c;
#endif
}

int KeyReader::readFromLine() {
    while (position_ >= pending_.size()) {
        if (!std::getline(std::cin, pending_)) return KEY_EOF;
        position_ = 0;
    }
    unsigned char c = static_cast<unsigned char>(pending_[position_++]);
    if (c == '\r') return readFromLine();
    // A scripted arrow key is the same 3-character escape sequence a terminal sends.
    if (c == 27 && position_ + 1 < pending_.size() && pending_[position_] == '[') {
        int letter = pending_[position_ + 1];
        position_ += 2;
        return arrowFromLetter(letter);
    }
    return c;
}

}  // namespace terminal
