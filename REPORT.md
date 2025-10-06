# REPORT - Feature 1: Project Setup and Initial Build

## Summary
Implemented a custom `ls-v1.0.0` program from scratch instead of using the instructor’s starter code. The base version lists files in the current directory using `opendir()` and `readdir()` system calls. No additional features (flags, sorting) are implemented yet.

## Steps
1. Created GitHub repo: https://github.com/AreebaAliAsghar/BSDSF23M029-OS-A02  
2. Created folder structure (src, bin, obj, man)  
3. Implemented basic ls logic in `src/ls-v1.0.0.c`  
4. Wrote Makefile for building binary into `bin/ls`  
5. Built and ran program using `make` and `./bin/ls`
### Report Questions (Feature 2)

**Q1. What is the crucial difference between stat() and lstat()? In the context of ls, when to use lstat()?**

`stat()` follows symbolic links and returns information about the target file. `lstat()` does not follow symbolic links and returns information about the link itself. For `ls -l` we use `lstat()` so symbolic links are displayed as links (type `l`) and their own metadata is shown rather than metadata of their targets.

**Q2. How to use bitwise operators and macros to extract file type and permissions from st_mode?**

The `st_mode` field contains both file-type and permission bits. Use bitwise AND (`&`) to test specific bits.

- File type: mask and compare the type bits:
```c
if ((st_mode & 0170000) == 0100000) /* regular file */
if ((st_mode & 0170000) == 0040000) /* directory */
if ((st_mode & 0170000) == 0120000) /* symlink */
if ((st_mode & 0170000) == 0020000) /* character */
if ((st_mode & 0170000) == 0060000) /* block */
if ((st_mode & 0170000) == 0010000) /* Named pipe */
if ((st_mode & 0170000) == 0140000) /* socket */

char permission[10] = "---------";
    // User permissions
    if ((mode & 0000400) == 0000400)
        permission[0] = 'r';
    if ((mode & 0000200) == 0000200)
        permission[1] = 'w';
    if ((mode & 0000100) == 0000100) {
        // user execute bit is set
        if ((mode & 0004000) == 0004000)
            permission[2] = 's';  // SUID + exec
        else
            permission[2] = 'x';  // normal exec
    } else {
        // user exec not set
        if ((mode & 0004000) == 0004000)
            permission[2] = 'S';  // SUID only (no exec)
    }
    // Group permissions
    if ((mode & 0000040) == 0000040)
        permission[3] = 'r';
    if ((mode & 0000020) == 0000020)
        permission[4] = 'w';
    if ((mode & 0000010) == 0000010) {
        if ((mode & 0002000) == 0002000)
            permission[5] = 's';  // SGID + exec
        else
            permission[5] = 'x';
    } else {
        if ((mode & 0002000) == 0002000)
            permission[5] = 'S';  // SGID only
    }
    // Others permissions
    if ((mode & 0000004) == 0000004)
        permission[6] = 'r';
    if ((mode & 0000002) == 0000002)
        permission[7] = 'w';
    if ((mode & 0000001) == 0000001) {
        if ((mode & 0001000) == 0001000)
            permission[8] = 't';  // Sticky + exec
        else
            permission[8] = 'x';
    } else {
        if ((mode & 0001000) == 0001000)
            permission[8] = 'T';  // Sticky only
    }
```c

## Feature 3: Columnar Display and Terminal Width Detection

###  1. Logic for "Down Then Across" Columnar Format

In this feature, filenames are displayed in a **down-then-across** order, similar to how the real `ls` command prints them.  

A **simple single loop** (e.g., `for (i = 0; i < count; i++)`) is not sufficient because it prints filenames **row by row**, resulting in a **left-to-right** arrangement — not the column-wise layout expected in `ls`.

To achieve **down-then-across** printing:
1. We first determine the **number of rows** and **columns** based on the terminal width and the longest filename.
2. We then use **nested loops**:
   - The **outer loop** iterates over rows (`r`)
   - The **inner loop** iterates over columns (`c`)
3. Each element’s index is calculated as:
   ```c
   idx = r + c * rows;

### 2. Purpose of ioctl System Call

The ioctl system call (short for I/O control) is used here with the TIOCGWINSZ request code to query the terminal’s current size (number of columns).
It fills a struct winsize structure with terminal dimensions.

struct winsize w;
ioctl(STDOUT_FILENO, TIOCGWINSZ, &w);
int terminal_width = w.ws_col
;
#### Limitation Without ioctl

If we used only a fixed fallback width (like 80 columns):

Output would not adapt to resized terminal windows.

On narrow terminals, filenames could wrap improperly.

On wide terminals, screen space would be underutilized.

Overall, the display would look inconsistent and less professional.

# Feature 4 Report: Column Display Implementation

## 1. Comparison of Implementation Complexity

In this feature, two display layouts were considered:

- **Down then Across (Vertical Filling)** – Used in the **default display** (`ls` without options)
- **Across (Horizontal Filling)** – Used in the **`-x`** option

### Vertical (Down then Across)
The **vertical filling** approach requires **more pre-calculation** because each column is filled **top to bottom** before moving to the next. To correctly determine the file to print at each position, the program needs to compute both:
- The **number of columns**, based on terminal width and column width.
- The **number of rows**, using ceiling division to ensure all files are displayed.

Then, during printing, the index of each file is calculated as:

index = row + column * total_rows
This calculation ensures proper mapping between 2D positions (rows and columns) and the 1D array of filenames. Therefore, **vertical printing requires more computation** to determine both layout dimensions and indexing positions.

### Horizontal (Across)
In contrast, the **horizontal filling** (`-x` mode) prints items **left to right** across each line, wrapping when the terminal width is exceeded. This logic is simpler because:
- Only the **maximum filename length** and **terminal width** are needed.
- The program simply tracks the **current line width** and starts a new line when the next column would overflow.

Thus, **horizontal printing is less complex**, as it does not need to compute total rows, columns, or use index mapping.

---

## 2. Strategy for Managing Display Modes

The program supports three modes:
- `ls` (default): **Vertical column display** (down-then-across)
- `ls -l`: **Long listing format**
- `ls -x`: **Horizontal column display**

### Mode Selection Strategy
The `main()` function examines the **first command-line argument** to determine the desired mode:

```c
if (argc == 1) {
    do_ls(".");
} 
else if (strcmp(argv[1], "-l") == 0) {
    do_l_ls(...);
} 
else if (strcmp(argv[1], "-x") == 0) {
    do_x_ls(...);
} 
else {
    do_ls(...);
}

