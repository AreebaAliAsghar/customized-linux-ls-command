# REPORT

## Feature 1: Project Setup and Initial Build

### Summary
Implemented a custom `ls-v1.0.0` program **from scratch** instead of using the instructor’s starter code.  
The base version lists files in the current directory using `opendir()` and `readdir()` system calls.  
No additional features (flags, sorting) are implemented yet.

### Steps
1. Created GitHub repo: [BSDSF23M029-OS-A02](https://github.com/AreebaAliAsghar/BSDSF23M029-OS-A02)
2. Created folder structure: `src`, `bin`, `obj`, `man`
3. Implemented basic ls logic in `src/ls-v1.0.0.c`
4. Wrote `Makefile` to build binary into `bin/ls`
5. Built and ran program using:
   ```bash
   make
   ./bin/ls
   ```
## Feature 2: Long Listing Format (-l Option)
Q1. What is the crucial difference between stat() and lstat()? When to use lstat() in ls?

stat() follows symbolic links and returns information about the target file.

lstat() does not follow symbolic links and returns information about the link itself.

 For ls -l, we use lstat() so that symbolic links display their own metadata (type l), not the metadata of the target.

Q2. How to use bitwise operators and macros to extract file type and permissions from st_mode?

The st_mode field contains both file type and permission bits.
We use bitwise AND (&) with specific masks to extract and test them.
```c
if ((st_mode & 0170000) == 0100000) /* Regular file */
if ((st_mode & 0170000) == 0040000) /* Directory */
if ((st_mode & 0170000) == 0120000) /* Symbolic link */
if ((st_mode & 0170000) == 0020000) /* Character device */
if ((st_mode & 0170000) == 0060000) /* Block device */
if ((st_mode & 0170000) == 0010000) /* Named pipe */
if ((st_mode & 0170000) == 0140000) /* Socket */
```
File Permission Extraction:
```c
char permission[10] = "---------";
// User permissions
if (mode & 0000400) permission[0] = 'r';
if (mode & 0000200) permission[1] = 'w';
if (mode & 0000100) permission[2] = (mode & 0004000) ? 's' : 'x';
if (!(mode & 0000100) && (mode & 0004000)) permission[2] = 'S';

// Group permissions
if (mode & 0000040) permission[3] = 'r';
if (mode & 0000020) permission[4] = 'w';
if (mode & 0000010) permission[5] = (mode & 0002000) ? 's' : 'x';
if (!(mode & 0000010) && (mode & 0002000)) permission[5] = 'S';

// Other permissions
if (mode & 0000004) permission[6] = 'r';
if (mode & 0000002) permission[7] = 'w';
if (mode & 0000001) permission[8] = (mode & 0001000) ? 't' : 'x';
if (!(mode & 0000001) && (mode & 0001000)) permission[8] = 'T';
```
### Feature 3: Columnar Display and Terminal Width Detection

1. Logic for "Down Then Across" Columnar Format

In this feature, filenames are displayed in a down-then-across order, like the real ls command.

A simple for loop printing row-by-row would create a left-to-right arrangement.
To achieve vertical (down-then-across) printing:

Determine the maximum filename length.

Use ioctl() to detect terminal width.

Compute:

col_width = max_filename_len + 2

cols = terminal_width / col_width

rows = ceil(count / cols)

Use nested loops:

```c
for (int r = 0; r < rows; r++) {
    for (int c = 0; c < cols; c++) {
        int idx = r + c * rows;
        if (idx < count)
            printf("%-*s", col_width, filenames[idx]);
    }
    printf("\n");
}
```
This ensures filenames fill columns vertically, not horizontally.
2. Purpose of ioctl() System Call

The ioctl() system call (I/O control) retrieves terminal dimensions using the TIOCGWINSZ request code.

```c
struct winsize w;
ioctl(STDOUT_FILENO, TIOCGWINSZ, &w);
int terminal_width = w.ws_col;
```

#### Limitation Without ioctl

If a fixed fallback (like 80 columns) is used:

Output won't adapt to resized terminals.

On narrow terminals, filenames will wrap incorrectly.

On wide terminals, space will be wasted.

Using ioctl() ensures dynamic, professional layout.

### Feature 4: Column Display Implementation (ls, ls -x, ls -l)
1. Comparison of Implementation Complexity
Vertical (Down-Then-Across)

Used in default ls.

Requires pre-computation:

Number of rows and columns

Index mapping: idx = row + column * total_rows

More mathematically complex layout.

Horizontal (Across)

Used in ls -x.

Simpler: print left-to-right until reaching terminal width, then wrap.

Does not need index mapping.

 Vertical layout = More computation
Horizontal layout = Easier printing logic

2. Strategy for Managing Display Modes

The main() function chooses display mode based on arguments:

```c
if (argc == 1) {
    do_ls(".");
} 
else if (strcmp(argv[1], "-l") == 0) {
    do_l_ls(".");
}
else if (strcmp(argv[1], "-x") == 0) {
    do_x_ls(".");
}
else {
    do_ls(argv[1]);
}
```

### Feature-5 ls-v1.4.0.c Alphabetical Display - qsort

Compare function for qsort:

```c
int compare_filenames(const void *a, const void *b) {
    const char *fa = *(const char **)a;
    const char *fb = *(const char **)b;
    return strcmp(fa, fb);
}
```

Q1. Why is it necessary to read all directory entries into memory before you can sort them? What are the potential drawbacks of this approach for directories containing millions of files?

Sorting requires access to all elements simultaneously, so:

You must store all filenames in memory (e.g., char **files).

qsort() rearranges pointers within this array to achieve alphabetical order.

If we tried to sort while reading, we couldn’t easily reorder items already printed.

Drawbacks for large directories:

High memory usage: storing millions of filenames may exceed memory limits.

Performance cost: allocating, copying, and sorting large arrays is time-consuming.

Potential failures: memory allocation (malloc) could fail on low-memory systems.

Real-world ls implementations may optimize by streaming output or partial sorting, but for this feature, full in-memory sorting is simplest and expected.

Q2. Explain the purpose and signature of the comparison function required by qsort(). How does it work, and why must it take const void * arguments?

Purpose:
The comparison function defines how two elements should be ordered.
For strings, it returns:

Negative if a < b

Zero if a == b

Positive if a > b

Signature:
```c
int compare(const void *a, const void *b);
```

Why const void *:

qsort() is generic, not tied to any data type.

It passes raw pointers (void *) to each element.

The function must cast these back to the correct type (e.g., char **).

const ensures elements are not modified during comparison.
