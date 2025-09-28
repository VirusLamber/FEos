#include <stdint.h>
#include <stddef.h>

// Function prototypes
size_t strlen(const char* str);
size_t my_strcpy(char* dest, const char* src);
int strcmp(const char* a, const char* b);
int strncmp(const char* a, const char* b, size_t n);
uint8_t inb(uint16_t port);

void outb(uint16_t port, uint8_t val);
void outw(uint16_t port, uint16_t val);

void snake_game();
int my_rand();

// VGA text mode constants
#define VGA_WIDTH 80
#define VGA_HEIGHT 25
#define VGA_BUFFER 0xB8000

// Colors
#define VGA_COLOR_BLACK 0
#define VGA_COLOR_WHITE 15
#define VGA_COLOR_GREEN 2
#define VGA_COLOR_GRAY 8

// Terminal structure
typedef struct {
    uint16_t* buffer;
    size_t row;
    size_t column;
    uint8_t color;
} terminal_t;

terminal_t terminal;

// Create VGA entry
uint16_t vga_entry(unsigned char uc, uint8_t color) {
    return (uint16_t) uc | (uint16_t) color << 8;
}

// Initialize terminal
void terminal_initialize() {
    terminal.buffer = (uint16_t*) VGA_BUFFER;
    terminal.row = 0;
    terminal.column = 0;
    terminal.color = VGA_COLOR_WHITE | (VGA_COLOR_BLACK << 4);
    for (size_t y = 0; y < VGA_HEIGHT; y++) {
        for (size_t x = 0; x < VGA_WIDTH; x++) {
            const size_t index = y * VGA_WIDTH + x;
            terminal.buffer[index] = vga_entry(' ', terminal.color);
        }
    }
}

// Put character
void terminal_putc(char c) {
    if (c == '\n') {
        terminal.column = 0;
        if (++terminal.row == VGA_HEIGHT) {
            terminal.row = 0;
        }
        return;
    } else if (c == '\b') {
        if (terminal.column > 0) {
            terminal.column--;
            const size_t index = terminal.row * VGA_WIDTH + terminal.column;
            terminal.buffer[index] = vga_entry(' ', terminal.color);
        }
        return;
    }
    const size_t index = terminal.row * VGA_WIDTH + terminal.column;
    terminal.buffer[index] = vga_entry(c, terminal.color);
    if (++terminal.column == VGA_WIDTH) {
        terminal.column = 0;
        if (++terminal.row == VGA_HEIGHT) {
            terminal.row = 0;
        }
    }
}

// Write string
void terminal_write(const char* data, size_t size) {
    for (size_t i = 0; i < size; i++) {
        terminal_putc(data[i]);
    }
}

// Write string (null-terminated)
void terminal_writestring(const char* data) {
    terminal_write(data, strlen(data));
}

// Set color
void set_color(uint8_t fg, uint8_t bg) {
    terminal.color = fg | (bg << 4);
}

// Scancode to ASCII mapping (basic, lowercase)
char scancode_to_ascii(uint8_t scancode) {
    static char map[128] = {
        0, 0, '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '-', '=', '\b', '\t',
        'q', 'w', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p', '[', ']', '\n', 0,
        'a', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', ';', '\'', '`', 0, '\\',
        'z', 'x', 'c', 'v', 'b', 'n', 'm', ',', '.', '/', 0, '*', 0, ' ', 0
    };
    if (scancode < 128) return map[scancode];
    return 0;
}

// Keyboard input (simple polling)
int getchar() {
    uint8_t scancode;
    do {
        while ((inb(0x64) & 1) == 0);
        scancode = inb(0x60);
    } while (scancode & 0x80); // Ignore key release
    if (scancode == 0xE0) {
        // Extended scancode
        while ((inb(0x64) & 1) == 0);
        uint8_t next = inb(0x60);
        if (next == 0x48) return -1; // Up arrow
        if (next == 0x50) return -2; // Down arrow
        if (next == 0x4B) return -3; // Left arrow
        if (next == 0x4D) return -4; // Right arrow
        return 0; // Ignore other extended
    }
    return scancode_to_ascii(scancode);
}

// Clear screen
void clear_screen() {
    for (size_t y = 0; y < VGA_HEIGHT; y++) {
        for (size_t x = 0; x < VGA_WIDTH; x++) {
            const size_t index = y * VGA_WIDTH + x;
            terminal.buffer[index] = vga_entry(' ', terminal.color);
        }
    }
    terminal.row = 0;
    terminal.column = 0;
}

void snake_game() {
    int width = 40;
    int height = 20;
    int snake_x[100];
    int snake_y[100];
    int snake_len = 3;
    int dir = 3; // 0 up, 1 down, 2 left, 3 right
    int food_x = 10;
    int food_y = 10;
    // Food will always respawn
    // init snake
    snake_x[0] = width / 2;
    snake_y[0] = height / 2;
    snake_x[1] = width / 2 - 1;
    snake_y[1] = height / 2;
    snake_x[2] = width / 2 - 2;
    snake_y[2] = height / 2;
    while (1) {
        // draw
        clear_screen();
        // top border
        for (int i = 0; i < width + 2; i++) terminal_putc('#');
        terminal_putc('\n');
        // board
        for (int j = 0; j < height; j++) {
            terminal_putc('#');
            for (int i = 0; i < width; i++) {
                if (i == food_x && j == food_y && food_x >= 0) {
                    terminal_putc('*');
                } else {
                    int is_snake = 0;
                    for (int k = 0; k < snake_len; k++) {
                        if (snake_x[k] == i && snake_y[k] == j) {
                            terminal_putc(k == 0 ? '@' : 'o');
                            is_snake = 1;
                            break;
                        }
                    }
                    if (!is_snake) terminal_putc(' ');
                }
            }
            terminal_putc('#');
            terminal_putc('\n');
        }
        // bottom border
        for (int i = 0; i < width + 2; i++) terminal_putc('#');
        terminal_putc('\n');
        terminal_writestring("Score: ");
        // print score
        int score = snake_len - 3;
        char buf[16];
        int j = 0;
        if (score == 0) {
            terminal_putc('0');
        } else {
            while (score > 0) {
                buf[j++] = '0' + (score % 10);
                score /= 10;
            }
            while (j > 0) {
                terminal_putc(buf[--j]);
            }
        }
        terminal_writestring("  Use w a s d to move, q to quit\n");
        // input
        int key = getchar();
        if (key == 'w' || key == 'W') dir = 0;
        else if (key == 's' || key == 'S') dir = 1;
        else if (key == 'a' || key == 'A') dir = 2;
        else if (key == 'd' || key == 'D') dir = 3;
        else if (key == 'q' || key == 'Q') break;
        // move
        int new_x = snake_x[0];
        int new_y = snake_y[0];
        if (dir == 0) new_y--;
        else if (dir == 1) new_y++;
        else if (dir == 2) new_x--;
        else if (dir == 3) new_x++;
        // check wall
        if (new_x < 0 || new_x >= width || new_y < 0 || new_y >= height) {
            clear_screen();
            terminal_writestring("Game Over! Hit wall. Score: ");
            // print score
            int game_score = snake_len - 3;
            char score_buf[16];
            int idx = 0;
            if (game_score == 0) {
                terminal_putc('0');
            } else {
                while (game_score > 0) {
                    score_buf[idx++] = '0' + (game_score % 10);
                    game_score /= 10;
                }
                while (idx > 0) {
                    terminal_putc(score_buf[--idx]);
                }
            }
            terminal_putc('\n');
            break;
        }
        // check self
        int hit_self = 0;
        for (int k = 0; k < snake_len; k++) {
            if (snake_x[k] == new_x && snake_y[k] == new_y) {
                hit_self = 1;
                break;
            }
        }
        if (hit_self) {
            clear_screen();
            terminal_writestring("Game Over! Hit self. Score: ");
            int game_score = snake_len - 3;
            char score_buf[16];
            int idx = 0;
            if (game_score == 0) {
                terminal_putc('0');
            } else {
                while (game_score > 0) {
                    score_buf[idx++] = '0' + (game_score % 10);
                    game_score /= 10;
                }
                while (idx > 0) {
                    terminal_putc(score_buf[--idx]);
                }
            }
            terminal_putc('\n');
            break;
        }
        // move body
        for (int k = snake_len - 1; k > 0; k--) {
            snake_x[k] = snake_x[k - 1];
            snake_y[k] = snake_y[k - 1];
        }
        snake_x[0] = new_x;
        snake_y[0] = new_y;
        // eat
        if (new_x == food_x && new_y == food_y) {
            snake_len++;
            // new food
            int on_snake;
            do {
                food_x = my_rand() % width;
                food_y = my_rand() % height;
                on_snake = 0;
                for (int k = 0; k < snake_len; k++) {
                    if (snake_x[k] == food_x && snake_y[k] == food_y) {
                        on_snake = 1;
                        break;
                    }
                }
            } while (on_snake);
        }
        // delay
        for (int d = 0; d < 500000; d++) ; // busy wait
    }
}

// Function to split input into arguments
int split_args(char* input, char* argv[], int max_args) {
    int argc = 0;
    char* p = input;
    while (*p && argc < max_args) {
        while (*p == ' ' || *p == '\t') p++;
        if (*p == '\0') break;
        argv[argc++] = p;
        while (*p && *p != ' ' && *p != '\t') p++;
        if (*p) *p++ = '\0';
    }
    return argc;
}

// User structure
typedef struct {
    char name[256];
    int is_root; // 1 for root, 0 for user
} user_t;

// Simple shell
void shell() {
    char input[256];
    size_t input_len = 0;
    size_t cursor_pos = 0;
    char cwd[256] = "/";  // Current working directory

    // Simple in-memory file system
    char files[10][256];
    int file_count = 0;
    char dirs[10][256];
    int dir_count = 0;

    // Users
    user_t users[10];
    int user_count = 1; // Start with root
    char current_user[256] = "root";
    int current_is_root = 1;

    // Initialize root user
    my_strcpy(users[0].name, "root");
    users[0].is_root = 1;

    // Command history
    char history[5][256];
    int history_count = 0;
    int history_pos = 0;  // Current position in history (0 = most recent)

    for (int i = 0; i < 5; i++) {
        history[i][0] = '\0';
    }

    terminal_writestring("FEos Terminal System\n");
    terminal_writestring(current_user);
    terminal_writestring("> ");
    while (1) {
        int key = getchar();
        if (key == '\n' || key == '\r') {
            input[input_len] = '\0';
            // Trim leading whitespace
            size_t start = 0;
            while (input[start] == ' ' || input[start] == '\t') start++;
            if (start > 0) {
                size_t i = 0;
                while (input[start + i]) {
                    input[i] = input[start + i];
                    i++;
                }
                input[i] = '\0';
            }
            // Trim trailing whitespace
            size_t len = strlen(input);
            while (len > 0 && (input[len - 1] == ' ' || input[len - 1] == '\t')) {
                input[--len] = '\0';
            }
            terminal_putc('\n');

            // Split into arguments
            char* argv[10];
            int argc = split_args(input, argv, 10);

            // Add to history if not empty
            if (strlen(input) > 0) {
                // Shift history down
                for (int i = 4; i > 0; i--) {
                    my_strcpy(history[i], history[i-1]);
                }
                my_strcpy(history[0], input);
                if (history_count < 5) history_count++;
            }

            // Reset history position
            history_pos = 0;

            // Process command
            if (argc > 0 && strcmp(argv[0], "help") == 0) {
                terminal_writestring("Available commands: ");
                set_color(VGA_COLOR_GREEN, VGA_COLOR_BLACK);
                terminal_writestring("help");
                set_color(VGA_COLOR_WHITE, VGA_COLOR_BLACK);
                terminal_writestring(", ");
                set_color(VGA_COLOR_GREEN, VGA_COLOR_BLACK);
                terminal_writestring("echo");
                set_color(VGA_COLOR_GRAY, VGA_COLOR_BLACK);
                terminal_writestring(" <text>");
                set_color(VGA_COLOR_WHITE, VGA_COLOR_BLACK);
                terminal_writestring(", ");
                set_color(VGA_COLOR_GREEN, VGA_COLOR_BLACK);
                terminal_writestring("ls");
                set_color(VGA_COLOR_WHITE, VGA_COLOR_BLACK);
                terminal_writestring(", ");
                set_color(VGA_COLOR_GREEN, VGA_COLOR_BLACK);
                terminal_writestring("pwd");
                set_color(VGA_COLOR_WHITE, VGA_COLOR_BLACK);
                terminal_writestring(", ");
                set_color(VGA_COLOR_GREEN, VGA_COLOR_BLACK);
                terminal_writestring("uname");
                set_color(VGA_COLOR_WHITE, VGA_COLOR_BLACK);
                terminal_writestring(", ");
                set_color(VGA_COLOR_GREEN, VGA_COLOR_BLACK);
                terminal_writestring("clear");
                set_color(VGA_COLOR_WHITE, VGA_COLOR_BLACK);
                terminal_writestring(", ");
                set_color(VGA_COLOR_GREEN, VGA_COLOR_BLACK);
                terminal_writestring("cls");
                set_color(VGA_COLOR_WHITE, VGA_COLOR_BLACK);
                terminal_writestring(", ");
                set_color(VGA_COLOR_GREEN, VGA_COLOR_BLACK);
                terminal_writestring("cd");
                set_color(VGA_COLOR_GRAY, VGA_COLOR_BLACK);
                terminal_writestring(" <dir>");
                set_color(VGA_COLOR_WHITE, VGA_COLOR_BLACK);
                terminal_writestring(", ");
                set_color(VGA_COLOR_GREEN, VGA_COLOR_BLACK);
                terminal_writestring("mkdir");
                set_color(VGA_COLOR_GRAY, VGA_COLOR_BLACK);
                terminal_writestring(" <dir>");
                set_color(VGA_COLOR_WHITE, VGA_COLOR_BLACK);
                terminal_writestring(", ");
                set_color(VGA_COLOR_GREEN, VGA_COLOR_BLACK);
                terminal_writestring("fastfetch");
                set_color(VGA_COLOR_WHITE, VGA_COLOR_BLACK);
                terminal_writestring(", ");
                set_color(VGA_COLOR_GREEN, VGA_COLOR_BLACK);
                terminal_writestring("date");
                set_color(VGA_COLOR_WHITE, VGA_COLOR_BLACK);
                terminal_writestring(", ");
                set_color(VGA_COLOR_GREEN, VGA_COLOR_BLACK);
                terminal_writestring("calc");
                set_color(VGA_COLOR_GRAY, VGA_COLOR_BLACK);
                terminal_writestring(" <expr>");
                set_color(VGA_COLOR_WHITE, VGA_COLOR_BLACK);
                terminal_writestring(", ");
                set_color(VGA_COLOR_GREEN, VGA_COLOR_BLACK);
                terminal_writestring("download");
                set_color(VGA_COLOR_GRAY, VGA_COLOR_BLACK);
                terminal_writestring(" <url>");
                set_color(VGA_COLOR_WHITE, VGA_COLOR_BLACK);
                terminal_writestring(", ");
                set_color(VGA_COLOR_GREEN, VGA_COLOR_BLACK);
                terminal_writestring("exit");
                set_color(VGA_COLOR_WHITE, VGA_COLOR_BLACK);
                terminal_writestring(", cat <file>, touch <file>, rm <file>, cp <src> <dst>, mv <src> <dst>, whoami, adduser <username> (root only), su <username> (switch user), uptime, history, reboot, shutdown, ps, snake, top, df, free, ping <host>, wget <url>, tar <options> <file>, grep <pattern> <file>, sort <file>, uniq <file>, head <file>, tail <file>\n");
            } else if (argc > 0 && strcmp(argv[0], "echo") == 0) {
                int no_newline = 0;
                int start = 1;
                if (argc > 1 && strcmp(argv[1], "-n") == 0) {
                    no_newline = 1;
                    start = 2;
                }
                for (int i = start; i < argc; i++) {
                    if (i > start) terminal_putc(' ');
                    terminal_writestring(argv[i]);
                }
                if (!no_newline) terminal_putc('\n');
            } else if (argc == 1 && strcmp(argv[0], "ls") == 0) {
                if (dir_count == 0 && file_count == 0) {
                    terminal_writestring("No files or directories in root directory.\n");
                } else {
                    terminal_writestring("Directories:\n");
                    for (int i = 0; i < dir_count; i++) {
                        terminal_writestring("d ");
                        terminal_writestring(dirs[i]);
                        terminal_putc('\n');
                    }
                    terminal_writestring("Files:\n");
                    for (int i = 0; i < file_count; i++) {
                        terminal_writestring("- ");
                        terminal_writestring(files[i]);
                        terminal_putc('\n');
                    }
                }
            } else if (argc == 1 && strcmp(argv[0], "pwd") == 0) {
                terminal_writestring(cwd);
                terminal_putc('\n');
            } else if (argc == 1 && strcmp(argv[0], "uname") == 0) {
                terminal_writestring("FEos 1.0\n");
            } else if (argc == 1 && strcmp(argv[0], "fastfetch") == 0) {
                terminal_writestring("\n");
                terminal_writestring("  FFFF   EEE   OOO  SSSS \n");
                terminal_writestring("  FF    EE   OO   SS    \n");
                terminal_writestring("  FF    EEE  OO   SSSS  \n");
                terminal_writestring("  FF    EE   OO   SS    \n");
                terminal_writestring("  FFFF  EEE  OOO  SSSS  \n");
                terminal_writestring("\n");
                terminal_writestring("OS: FEos 1.0 x86_64\n");
                terminal_writestring("Kernel: Custom Terminal Kernel\n");
                terminal_writestring("Uptime: Booted now\n");
                terminal_writestring("Shell: FEos Shell\n");
                terminal_writestring("\n");
            } else if (argc == 1 && strcmp(argv[0], "date") == 0) {
                terminal_writestring("Current date: 2023-10-01\n");
            } else if (argc > 0 && strcmp(argv[0], "calc") == 0) {
                if (argc < 2) {
                    terminal_writestring("Usage: calc <expr>\n");
                    goto next_calc;
                }
                const char* expr = argv[1];
                int a = 0, b = 0;
                char op = 0;
                size_t i = 0;
                while (expr[i] >= '0' && expr[i] <= '9') {
                    a = a * 10 + (expr[i] - '0');
                    i++;
                }
                op = expr[i];
                i++;
                while (expr[i] >= '0' && expr[i] <= '9') {
                    b = b * 10 + (expr[i] - '0');
                    i++;
                }
                int result = 0;
                if (op == '+') result = a + b;
                else if (op == '-') result = a - b;
                else if (op == '*') result = a * b;
                else if (op == '/' && b != 0) result = a / b;
                else {
                    terminal_writestring("Invalid expression\n");
                    goto next_calc;
                }
                terminal_writestring("Result: ");
                // Simple itoa
                char buf[16];
                int j = 0;
                if (result < 0) {
                    terminal_putc('-');
                    result = -result;
                }
                if (result == 0) {
                    terminal_putc('0');
                } else {
                    while (result > 0) {
                        buf[j++] = '0' + (result % 10);
                        result /= 10;
                    }
                    while (j > 0) {
                        terminal_putc(buf[--j]);
                    }
                }
                terminal_putc('\n');
                next_calc:;
            } else if (argc == 1 && (strcmp(argv[0], "clear") == 0 || strcmp(argv[0], "cls") == 0)) {
                clear_screen();
            } else if (argc > 0 && strcmp(argv[0], "cd") == 0) {
                if (argc < 2) {
                    terminal_writestring("Usage: cd <dir>\n");
                } else {
                    char* dir = argv[1];
                    if (strcmp(dir, "..") == 0) {
                        my_strcpy(cwd, "/");
                    } else if (dir[0] == '/') {
                        my_strcpy(cwd, dir);
                    } else {
                        my_strcpy(cwd, "/");
                    }
                    terminal_writestring("Changed to ");
                    terminal_writestring(cwd);
                    terminal_putc('\n');
                }
            } else if (argc > 0 && strcmp(argv[0], "mkdir") == 0) {
                if (argc < 2) {
                    terminal_writestring("Usage: mkdir <dir>\n");
                } else {
                    int exists = 0;
                    for (int i = 0; i < dir_count; i++) {
                        if (strcmp(dirs[i], argv[1]) == 0) {
                            exists = 1;
                            break;
                        }
                    }
                    if (exists) {
                        terminal_writestring("mkdir: ");
                        terminal_writestring(argv[1]);
                        terminal_writestring(": Directory exists\n");
                    } else if (dir_count < 10) {
                        my_strcpy(dirs[dir_count++], argv[1]);
                        terminal_writestring("Directory created: ");
                        terminal_writestring(argv[1]);
                        terminal_putc('\n');
                    } else {
                        terminal_writestring("mkdir: Too many directories\n");
                    }
                }
            } else if (argc > 0 && strcmp(argv[0], "del") == 0) {
                if (argc < 2) {
                    terminal_writestring("Usage: del <file/dir> or sys\n");
                } else {
                    terminal_writestring("Deleting ");
                    terminal_writestring(argv[1]);
                    if (strcmp(argv[1], "sys") == 0) {
                        if (!current_is_root) {
                            terminal_writestring("del: Permission denied\n");
                        } else {
                            terminal_writestring(" (DANGER: This will delete the entire system!)\nAre you sure? (y/n): ");
                            char confirm = getchar();
                            terminal_putc(confirm);
                            terminal_putc('\n');
                            if (confirm == 'y' || confirm == 'Y') {
                                clear_screen();
                                terminal_writestring("System deleted. Goodbye.\n");
                                while(1); // Halt the system
                            } else {
                                terminal_writestring("Operation cancelled.\n");
                            }
                        }
                    } else {
                        terminal_writestring(" (placeholder)\n");
                    }
                }
            } else if (argc > 0 && strcmp(argv[0], "download") == 0) {
                if (argc < 2) {
                    terminal_writestring("Usage: download <url>\n");
                } else {
                    terminal_writestring("Downloading ");
                    terminal_writestring(argv[1]);
                    terminal_writestring(" (placeholder)\n");
                }
            } else if (argc > 0 && strcmp(argv[0], "cat") == 0) {
                if (argc < 2) {
                    terminal_writestring("Usage: cat <file>\n");
                } else {
                    terminal_writestring("cat: ");
                    terminal_writestring(argv[1]);
                    terminal_writestring(": File system not available\n");
                }
            } else if (argc > 0 && strcmp(argv[0], "touch") == 0) {
                if (argc < 2) {
                    terminal_writestring("Usage: touch <file>\n");
                } else {
                    int exists = 0;
                    for (int i = 0; i < file_count; i++) {
                        if (strcmp(files[i], argv[1]) == 0) {
                            exists = 1;
                            break;
                        }
                    }
                    if (!exists && file_count < 10) {
                        my_strcpy(files[file_count++], argv[1]);
                        terminal_writestring("File created: ");
                        terminal_writestring(argv[1]);
                        terminal_putc('\n');
                    } else if (exists) {
                        // Update timestamp, but placeholder
                    } else {
                        terminal_writestring("touch: Too many files\n");
                    }
                }
            } else if (argc > 0 && strcmp(argv[0], "rm") == 0) {
                if (argc < 2) {
                    terminal_writestring("Usage: rm <file>\n");
                } else {
                    int found = 0;
                    for (int i = 0; i < file_count; i++) {
                        if (strcmp(files[i], argv[1]) == 0) {
                            found = 1;
                            // Shift left
                            for (int j = i; j < file_count - 1; j++) {
                                my_strcpy(files[j], files[j + 1]);
                            }
                            file_count--;
                            terminal_writestring("File removed: ");
                            terminal_writestring(argv[1]);
                            terminal_putc('\n');
                            break;
                        }
                    }
                    if (!found) {
                        terminal_writestring("rm: ");
                        terminal_writestring(argv[1]);
                        terminal_writestring(": No such file\n");
                    }
                }
            } else if (argc > 0 && strcmp(argv[0], "cp") == 0) {
                if (argc < 3) {
                    terminal_writestring("Usage: cp <src> <dst>\n");
                } else {
                    int src_found = 0;
                    for (int i = 0; i < file_count; i++) {
                        if (strcmp(files[i], argv[1]) == 0) {
                            src_found = 1;
                            break;
                        }
                    }
                    if (!src_found) {
                        terminal_writestring("cp: ");
                        terminal_writestring(argv[1]);
                        terminal_writestring(": No such file\n");
                    } else {
                        int dst_exists = 0;
                        for (int i = 0; i < file_count; i++) {
                            if (strcmp(files[i], argv[2]) == 0) {
                                dst_exists = 1;
                                break;
                            }
                        }
                        if (dst_exists) {
                            terminal_writestring("cp: ");
                            terminal_writestring(argv[2]);
                            terminal_writestring(": File exists\n");
                        } else if (file_count < 10) {
                            my_strcpy(files[file_count++], argv[2]);
                            terminal_writestring("File copied: ");
                            terminal_writestring(argv[1]);
                            terminal_writestring(" -> ");
                            terminal_writestring(argv[2]);
                            terminal_putc('\n');
                        } else {
                            terminal_writestring("cp: Too many files\n");
                        }
                    }
                }
            } else if (argc > 0 && strcmp(argv[0], "mv") == 0) {
                if (argc < 3) {
                    terminal_writestring("Usage: mv <src> <dst>\n");
                } else {
                    int src_found = 0;
                    int src_index = -1;
                    for (int i = 0; i < file_count; i++) {
                        if (strcmp(files[i], argv[1]) == 0) {
                            src_found = 1;
                            src_index = i;
                            break;
                        }
                    }
                    if (!src_found) {
                        terminal_writestring("mv: ");
                        terminal_writestring(argv[1]);
                        terminal_writestring(": No such file\n");
                    } else {
                        int dst_exists = 0;
                        for (int i = 0; i < file_count; i++) {
                            if (strcmp(files[i], argv[2]) == 0) {
                                dst_exists = 1;
                                break;
                            }
                        }
                        if (dst_exists) {
                            terminal_writestring("mv: ");
                            terminal_writestring(argv[2]);
                            terminal_writestring(": File exists\n");
                        } else {
                            // Rename by copying name and removing old
                            my_strcpy(files[src_index], argv[2]);
                            terminal_writestring("File moved: ");
                            terminal_writestring(argv[1]);
                            terminal_writestring(" -> ");
                            terminal_writestring(argv[2]);
                            terminal_putc('\n');
                        }
                    }
                }
            } else if (argc == 1 && strcmp(argv[0], "whoami") == 0) {
                terminal_writestring(current_user);
                terminal_putc('\n');
            } else if (argc > 0 && strcmp(argv[0], "adduser") == 0) {
                if (!current_is_root) {
                    terminal_writestring("adduser: Permission denied\n");
                } else if (argc < 2) {
                    terminal_writestring("Usage: adduser <username>\n");
                } else {
                    int exists = 0;
                    for (int i = 0; i < user_count; i++) {
                        if (strcmp(users[i].name, argv[1]) == 0) {
                            exists = 1;
                            break;
                        }
                    }
                    if (exists) {
                        terminal_writestring("adduser: User already exists\n");
                    } else if (user_count < 10) {
                        my_strcpy(users[user_count].name, argv[1]);
                        users[user_count].is_root = 0;
                        user_count++;
                        terminal_writestring("User added: ");
                        terminal_writestring(argv[1]);
                        terminal_putc('\n');
                    } else {
                        terminal_writestring("adduser: Too many users\n");
                    }
                }
            } else if (argc > 0 && strcmp(argv[0], "su") == 0) {
                if (argc < 2) {
                    terminal_writestring("Usage: su <username>\n");
                } else {
                    int found = 0;
                    for (int i = 0; i < user_count; i++) {
                        if (strcmp(users[i].name, argv[1]) == 0) {
                            found = 1;
                            my_strcpy(current_user, users[i].name);
                            current_is_root = users[i].is_root;
                            terminal_writestring("Switched to user: ");
                            terminal_writestring(current_user);
                            terminal_putc('\n');
                            break;
                        }
                    }
                    if (!found) {
                        terminal_writestring("su: User not found\n");
                    }
                }
            } else if (argc == 1 && strcmp(argv[0], "uptime") == 0) {
                terminal_writestring("up 0 days, 0:00\n");
            } else if (argc == 1 && strcmp(argv[0], "history") == 0) {
                terminal_writestring("Command history:\n");
                for (int i = 0; i < history_count && i < 5; i++) {
                    terminal_writestring(history[i]);
                    terminal_putc('\n');
                }
            } else if (argc == 1 && strcmp(argv[0], "reboot") == 0) {
                terminal_writestring("Rebooting system...\n");
                outb(0x64, 0xFE);
                while(1);
            } else if (argc == 1 && strcmp(argv[0], "shutdown") == 0) {
                terminal_writestring("Shutting down system...\n");
                outw(0x604, 0x2000);
                while(1);
            } else if (argc == 1 && strcmp(argv[0], "ps") == 0) {
                terminal_writestring("PID TTY          TIME CMD\n");
                terminal_writestring("  1 pts/0    00:00:00 shell\n");
            } else if (argc == 1 && strcmp(argv[0], "snake") == 0) {
                snake_game();
            } else if (argc == 1 && strcmp(argv[0], "top") == 0) {
                terminal_writestring("top - 00:00:00 up 0 days, 0:00,  1 user,  load average: 0.00, 0.00, 0.00\n");
                terminal_writestring("Tasks:   1 total,   1 running,   0 sleeping,   0 stopped,   0 zombie\n");
                terminal_writestring("%Cpu(s):  0.0 us,  0.0 sy,  0.0 ni,100.0 id,  0.0 wa,  0.0 hi,  0.0 si,  0.0 st\n");
                terminal_writestring("KiB Mem :   1000000 total,    100000 used,    900000 free,         0 buffers\n");
                terminal_writestring("KiB Swap:        0 total,        0 used,        0 free,        0 cached\n");
                terminal_writestring("\n");
                terminal_writestring("  PID USER      PR  NI    VIRT    RES    SHR S  %CPU %MEM     TIME+ COMMAND\n");
                terminal_writestring("    1 root      20   0    1000    100      0 S   0.0  0.0   0:00.00 shell\n");
            } else if (argc == 1 && strcmp(argv[0], "df") == 0) {
                terminal_writestring("Filesystem     1K-blocks  Used Available Use% Mounted on\n");
                terminal_writestring("tmpfs              100000     0    100000   0% /tmp\n");
                terminal_writestring("none               100000     0    100000   0% /dev\n");
            } else if (argc == 1 && strcmp(argv[0], "free") == 0) {
                terminal_writestring("              total        used        free      shared  buff/cache   available\n");
                terminal_writestring("Mem:        1000000      100000      900000           0           0      900000\n");
                terminal_writestring("Swap:             0           0           0\n");
            } else if (argc > 0 && strcmp(argv[0], "ping") == 0) {
                if (argc < 2) {
                    terminal_writestring("Usage: ping <host>\n");
                } else {
                    terminal_writestring("ping: Network not available\n");
                }
            } else if (argc > 0 && strcmp(argv[0], "wget") == 0) {
                if (argc < 2) {
                    terminal_writestring("Usage: wget <url>\n");
                } else {
                    terminal_writestring("wget: Network not available\n");
                }
            } else if (argc > 0 && strcmp(argv[0], "tar") == 0) {
                if (argc < 2) {
                    terminal_writestring("Usage: tar <options> <file>\n");
                } else {
                    terminal_writestring("tar: File system not available\n");
                }
            } else if (argc > 0 && strcmp(argv[0], "grep") == 0) {
                if (argc < 3) {
                    terminal_writestring("Usage: grep <pattern> <file>\n");
                } else {
                    terminal_writestring("grep: File system not available\n");
                }
            } else if (argc > 0 && strcmp(argv[0], "sort") == 0) {
                if (argc < 2) {
                    terminal_writestring("Usage: sort <file>\n");
                } else {
                    terminal_writestring("sort: File system not available\n");
                }
            } else if (argc > 0 && strcmp(argv[0], "uniq") == 0) {
                if (argc < 2) {
                    terminal_writestring("Usage: uniq <file>\n");
                } else {
                    terminal_writestring("uniq: File system not available\n");
                }
            } else if (argc > 0 && strcmp(argv[0], "head") == 0) {
                if (argc < 2) {
                    terminal_writestring("Usage: head <file>\n");
                } else {
                    terminal_writestring("head: File system not available\n");
                }
            } else if (argc > 0 && strcmp(argv[0], "tail") == 0) {
                if (argc < 2) {
                    terminal_writestring("Usage: tail <file>\n");
                } else {
                    terminal_writestring("tail: File system not available\n");
                }
            } else if (argc == 1 && strcmp(argv[0], "exit") == 0) {
                break;
            } else {
                terminal_writestring("FEsh: ");
                if (argc > 0) {
                    terminal_writestring(argv[0]);
                } else {
                    terminal_writestring(input);
                }
                terminal_writestring(": command not found\n");
            }
            terminal_writestring(current_user);
            terminal_writestring("> ");
            input_len = 0;
            cursor_pos = 0;
        } else if (key == -1) { // Up arrow - previous command
            if (history_count > 0 && history_pos < history_count) {
                history_pos++;
                // Clear current line
                for (size_t i = 0; i < input_len; i++) {
                    terminal_putc('\b');
                    terminal_putc(' ');
                    terminal_putc('\b');
                }
                input_len = 0;
                cursor_pos = 0;
                // Load history command
                int hist_idx = history_count - history_pos;
                if (hist_idx >= 0 && hist_idx < 5) {
                    my_strcpy(input, history[hist_idx]);
                    input_len = strlen(input);
                    cursor_pos = input_len;
                    terminal_writestring(input);
                }
            }
        } else if (key == -2) { // Down arrow - next command
            if (history_pos > 0) {
                history_pos--;
                // Clear current line
                for (size_t i = 0; i < input_len; i++) {
                    terminal_putc('\b');
                    terminal_putc(' ');
                    terminal_putc('\b');
                }
                input_len = 0;
                cursor_pos = 0;
                if (history_pos == 0) {
                    // Empty
                } else {
                    int hist_idx = history_count - history_pos;
                    if (hist_idx >= 0 && hist_idx < 5) {
                        my_strcpy(input, history[hist_idx]);
                        input_len = strlen(input);
                        cursor_pos = input_len;
                        terminal_writestring(input);
                    }
                }
            }
        } else if (key == -3) { // Left arrow
            if (cursor_pos > 0) {
                cursor_pos--;
                terminal_putc('\b');
            }
        } else if (key == -4) { // Right arrow
            if (cursor_pos < input_len) {
                terminal_putc(input[cursor_pos]);
                cursor_pos++;
            }
        } else if (key == 8) { // Backspace
            if (cursor_pos > 0) {
                cursor_pos--;
                // Shift left from cursor_pos
                for (size_t i = cursor_pos; i < input_len; i++) {
                    input[i] = input[i + 1];
                }
                input_len--;
                // Redraw from cursor_pos
                terminal_putc('\b');
                for (size_t i = cursor_pos; i < input_len; i++) {
                    terminal_putc(input[i]);
                }
                terminal_putc(' ');
                // Back to cursor_pos
                for (size_t i = input_len; i > cursor_pos; i--) {
                    terminal_putc('\b');
                }
            }
        } else if (key > 0 && key < 128) { // Normal char
            char c = (char)key;
            if (input_len < 255) {
                // Insert at cursor_pos
                for (size_t i = input_len; i > cursor_pos; i--) {
                    input[i] = input[i - 1];
                }
                input[cursor_pos] = c;
                input_len++;
                cursor_pos++;
                // Redraw from cursor_pos - 1
                terminal_putc(c);
                for (size_t i = cursor_pos; i < input_len; i++) {
                    terminal_putc(input[i]);
                }
                // Back to cursor_pos
                for (size_t i = input_len; i > cursor_pos; i--) {
                    terminal_putc('\b');
                }
            }
        }
    }
}

// Kernel main
void kernel_main() {
    terminal_initialize();
    terminal_writestring("Welcome to FEos!\n");
    terminal_writestring("terminal system. Type 'help' for commands.\n");
    shell();
}

// Helper functions
size_t strlen(const char* str) {
    size_t len = 0;
    while (str[len]) len++;
    return len;
}

size_t my_strcpy(char* dest, const char* src) {
    size_t i = 0;
    while (src[i]) {
        dest[i] = src[i];
        i++;
    }
    dest[i] = '\0';
    return i;
}

int strcmp(const char* a, const char* b) {
    while (*a && *b && *a == *b) {
        a++;
        b++;
    }
    return *a - *b;
}

int strncmp(const char* a, const char* b, size_t n) {
    while (n-- && *a && *b && *a == *b) {
        a++;
        b++;
    }
    return n ? *a - *b : 0;
}

uint8_t inb(uint16_t port) {
    uint8_t ret;
    asm volatile ("inb %1, %0" : "=a"(ret) : "Nd"(port));
    return ret;
}

void outb(uint16_t port, uint8_t val) {
    asm volatile ("outb %0, %1" : : "a"(val), "Nd"(port));
}

void outw(uint16_t port, uint16_t val) {
    asm volatile ("outw %0, %1" : : "a"(val), "Nd"(port));
}

int rand_seed = 12345;

int my_rand() {
    rand_seed = (rand_seed * 1103515245 + 12345) % 2147483648;
    return rand_seed;
}

