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


