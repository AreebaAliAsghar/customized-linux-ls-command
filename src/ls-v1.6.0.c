//  ls-v1.6.0 – Recursive Listing (-R Option) 

#include <stdio.h>      // printf(), fprintf(), perror()
#include <stdlib.h>     // exit(), general utilities
#include <dirent.h>     // opendir(), readdir(), closedir()
#include <errno.h>      // errno, perror()
#include <sys/types.h>  // uid_t, gid_t, mode_t
#include <sys/stat.h>   // stat(), lstat(), struct stat
#include <sys/ioctl.h>
#include <unistd.h>     
#include <pwd.h>        // getpwuid()
#include <grp.h>        // getgrgid()
#include <time.h>       // ctime(), time_t
#include <string.h>     // strcmp(), strcspn(), snprintf()

// Define ANSI color codes as macros
#define ANSI_COLOR_RED      "\033[31m"
#define ANSI_COLOR_GREEN    "\033[32m"
#define ANSI_COLOR_YELLOW   "\033[33m"
#define ANSI_COLOR_BLUE     "\033[34m"
#define ANSI_COLOR_MAGENTA  "\033[35m"
#define ANSI_COLOR_CYAN     "\033[36m"
#define ANSI_COLOR_RESET    "\033[0m"
#define ANSI_STYLE_REVERSE "\033[7m"

void uid_to_name(uid_t uid){ 
	struct passwd *pwd = getpwuid(uid);     
	if (pwd == NULL){
		printf("%d",uid);
	} else {
		printf("%s",pwd->pw_name);
	}
}

void gid_to_name(gid_t gid){ 
	struct group *grp = getgrgid(gid);
	if (grp == NULL){
		printf("%d",gid);
	} else {
		printf("%s",grp->gr_name);
	}
}

void get_file_mode(mode_t mode){
	if((mode & 0170000) == 0100000) printf("-"); //Regular file
	else if ((mode & 0170000) == 0040000) printf("d"); //Directory file
	else if ((mode & 0170000) == 0060000) printf("b"); //Block file
	else if ((mode & 0170000) == 0020000) printf("c"); // Character file
	else if ((mode & 0170000) == 0120000) printf("l");// Symbolic link (soft link)
	else if ((mode & 0170000) == 0140000) printf("s"); // Socket file
	else if ((mode & 0170000) == 0010000) printf("p"); // FIFO
}

void get_file_permissions(mode_t mode) {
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
    permission[9] = '\0'; // Null terminator
    printf("%s", permission);
}

void print_colored(mode_t mode, const char *filename) {
	if (strstr(filename, ".tar") || strstr(filename, ".gz") || strstr(filename, ".zip")) {
    printf(ANSI_COLOR_RED);
	// Directories (0040000)
	}else if ((mode & 0170000) == 0040000) {
        printf(ANSI_COLOR_BLUE);
    // Symbolic links (0120000)
    } else if ((mode & 0170000) == 0120000) {
        printf(ANSI_COLOR_MAGENTA);
    // Character special files (0020000) or Block special files (0060000)
    } else if ((mode & 0170000) == 0020000 || (mode & 0170000) == 0060000) {
        printf(ANSI_STYLE_REVERSE);
    // Socket (0140000) or FIFO (0010000)
    } else if ((mode & 0170000) == 0140000 || (mode & 0170000) == 0010000) {
        printf(ANSI_STYLE_REVERSE);
    // Regular files (0100000)
    } else if ((mode & 0170000) == 0100000) {
        // Check executable bits
        if ((mode & 0000100) || (mode & 0000010) || (mode & 0000001)) {
            // Executable by user/group/others
            printf(ANSI_COLOR_GREEN);
        } else {
            // Regular non-executable file (no color)
            printf(ANSI_COLOR_RESET);
        }
    }
    // Finally, print the filename and reset
    printf("%s", filename);
    printf(ANSI_COLOR_RESET);
}



void convert_time(time_t mtime) {
    char *time_str = ctime(&mtime); // "Sat Oct  4 21:11:09 2025\n"
    time_t now;
    time(&now);
    double diff = difftime(now, mtime); // correct order

    if (time_str == NULL) return;

    // Skip weekday (first 4 chars)
    time_str += 4; // "Oct  4 21:11:09 2025\n"

    if (diff < 0 || diff > 15552000) {
        // Older than ~6 months → show "Oct  4  2025"
        // Print month/day
        for (int i = 0; i < 6; i++) printf("%c", time_str[i]); // "Oct  4"
       // printf(" "); // 2 spaces (instead of time)
        // Print year (indexes 15-18)
        for (int i = 15; i < 19; i++) printf("%c", time_str[i]);
    } else {
        // Recent file → show "Oct  4 21:11"
        for (int i = 0; i < 12; i++) printf("%c", time_str[i]);
    }
}

// Comparison function for qsort function
int compare_filenames(const void *a, const void *b) {
    const char *fa = *(const char **)a;
    const char *fb = *(const char **)b;
    return strcmp(fa, fb);
}

char **get_filenames(const char *dir, int *count) {
    DIR *dp = opendir(dir);
    struct dirent *entry;
    char **files = NULL;
    *count = 0;
    if (dp == NULL) {
        fprintf(stderr, "Can't open directory %s: ", dir);
        perror("");
        return NULL;
    }
    // Count number of non-hidden files
    while ((entry = readdir(dp)) != NULL) {
        if (entry->d_name[0] != '.') {
            (*count)++;
        }
    }
    // If no visible files, return NULL
    if (*count == 0) {
        closedir(dp);
        return NULL;
    }
    // Allocate memory for file names
    files = malloc((*count) * sizeof(char *));
    if (!files) {
        perror("malloc");
        closedir(dp);
        return NULL;
    }
    rewinddir(dp);
    int i = 0;
    while ((entry = readdir(dp)) != NULL) {
        if (entry->d_name[0] == '.') continue;
        files[i] = malloc(strlen(entry->d_name) + 1);
        if (!files[i]) {
            perror("malloc");
            // Clean up previously allocated names to prevent memory leak
            for (int j = 0; j < i; j++) {
                free(files[j]);
            }
            free(files);
            closedir(dp);
            *count = 0;
            return NULL;
        }

        strcpy(files[i], entry->d_name);
        i++;
    }
    *count = i;
	// Sort filenames alphabetically
	qsort(files, *count, sizeof(char *), compare_filenames);
    closedir(dp);
    return files;
}

// Get file name (Including hidden files)
char **get_filenames_including_hidden_files(const char *dir, int *count) {
    DIR *dp = opendir(dir);
    struct dirent *entry;
    char **files = NULL;
    *count = 0;
    if (dp == NULL) {
        fprintf(stderr, "Can't open directory %s: ", dir);
        perror("");
        return NULL;
    }
    // Count number of non-hidden files
    while ((entry = readdir(dp)) != NULL) {
            (*count)++;
    }
    // If no visible files, return NULL
    if (*count == 0) {
        closedir(dp);
        return NULL;
    }
    // Allocate memory for file names
    files = malloc((*count) * sizeof(char *));
    if (!files) {
        perror("malloc");
        closedir(dp);
        return NULL;
    }
    rewinddir(dp);
    int i = 0;
    while ((entry = readdir(dp)) != NULL) {
        files[i] = malloc(strlen(entry->d_name) + 1);
        if (!files[i]) {
            perror("malloc");
            // Clean up previously allocated names to prevent memory leak
            for (int j = 0; j < i; j++) {
                free(files[j]);
            }
            free(files);
            closedir(dp);
            *count = 0;
            return NULL;
        }

        strcpy(files[i], entry->d_name);
        i++;
    }
    *count = i;
	// Sort filenames alphabetically
	qsort(files, *count, sizeof(char *), compare_filenames);
    closedir(dp);
    return files;
}

void free_files(char **files, int count){
	if (files == NULL) {
        return;
    }
    for (int i = 0; i < count; i++) {
        free(files[i]);
    }
    free(files);
}

unsigned short get_terminal_width(void) {
    struct winsize w;
    // ioctl makes a system call to get the window size and fills the `w` struct.
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &w) < 0) { //TIOCGWINSZ : A constant that tells ioctl to "Get Window Size"
        // If the ioctl call fails, return a fallback value, e.g., 80 columns.
        return 80;
    }
    return w.ws_col;
}

void do_x_ls(const char *dir){
	int count = 0;
	char **file_names = get_filenames(dir, &count);
	if (file_names == NULL || count == 0){
		return;
	}
	// Finding max file length
	int max_len = 0;
	for(int i = 0; i<count ; i++){
		int len = strlen(file_names[i]);
		if (len > max_len) {
			max_len = len;
		}
	}
	// Compute terminal_width & col_width
	int terminal_width = get_terminal_width();
	int col_width = max_len + 2;
	//Printing Horizontal (ls -x)
	int current_width = 0;//To track how much of line is filled
	for (int i = 0; i < count; i++){
		if (current_width + col_width > terminal_width) {
			printf("\n");
			current_width = 0;
		}
		char fullpath[1024];
		snprintf(fullpath, sizeof(fullpath), "%s/%s", dir, file_names[i]);
		struct stat info;
		if (lstat(fullpath, &info) == 0) {
			print_colored(info.st_mode, file_names[i]);
			int len = strlen(file_names[i]);
			for (int p = 0; p < col_width - len; p++) printf(" ");
		} else {
			printf("%-*s", col_width, file_names[i]);
		}

		current_width += col_width;
	}
	printf("\n");
	free_files(file_names, count);
}

void do_ls(const char *dir){
	int count = 0;
	char **file_names = get_filenames(dir, &count);
	if (file_names == NULL || count == 0){
		return;
	}
	// Finding max file length
	int max_len = 0;
	for(int i = 0; i<count ; i++){
		int len = strlen(file_names[i]);
		if (len > max_len) {
			max_len = len;
		}
	}
	// Compute column & rows
	int terminal_width = get_terminal_width();
	int col_width = max_len + 2;
	int cols = terminal_width / col_width;
	if (cols < 1) {
		cols = 1;
	}
	int rows = (count + cols - 1) / cols; // ceil division
	//print down then acrosss
	for (int r = 0; r < rows; r++) {
        for (int c = 0; c < cols; c++) {
            int idx = r + c * rows;
            if (idx < count){
				char fullpath[1024];
                snprintf(fullpath, sizeof(fullpath), "%s/%s", dir, file_names[idx]);
                struct stat info;
                if (lstat(fullpath, &info) == 0) {
                    print_colored(info.st_mode, file_names[idx]);
                    int len = strlen(file_names[idx]);
                    for (int p = 0; p < col_width - len; p++) printf(" ");
                } else {
                    printf("%-*s", col_width, file_names[idx]);
				}
			}
        }
        printf("\n");
    }
	free_files(file_names, count);
}

void do_l_ls(const char *dir) {
    int count = 0;
    char **file_names = get_filenames(dir, &count);
    if (file_names == NULL || count == 0) {
        return;
    }
    struct stat info;
    long total_blocks = 0;
    int max_size_width = 0;
    // Calculate total blocks and max width for file size column
    for (int i = 0; i < count; i++) {
        char fullpath[1024];
        snprintf(fullpath, sizeof(fullpath), "%s/%s", dir, file_names[i]);

        if (lstat(fullpath, &info) == -1) {
            perror("lstat");
            continue;
        }

        total_blocks += info.st_blocks;
        int size_width = snprintf(NULL, 0, "%ld", (long)info.st_size);
        if (size_width > max_size_width)
            max_size_width = size_width;
    }
    printf("total %ld\n", total_blocks / 2);
    // Print each file’s detailed info
    for (int i = 0; i < count; i++) {
        char fullpath[1024];
        snprintf(fullpath, sizeof(fullpath), "%s/%s", dir, file_names[i]);

        if (lstat(fullpath, &info) == -1) {
            perror("lstat");
            continue;
        }

        get_file_mode(info.st_mode);
        get_file_permissions(info.st_mode);
        printf(" ");
        printf("%1ld ", (long)info.st_nlink);
        uid_to_name(info.st_uid);
        printf(" ");
        gid_to_name(info.st_gid);
        printf(" ");
        printf("%*ld ", max_size_width, (long)info.st_size);
        printf(" ");
        convert_time(info.st_mtime);
        printf(" ");
        print_colored(info.st_mode, file_names[i]);
		printf("\n");
    }
    free_files(file_names, count);
}

void do_ls_R(const char *dir) {
    int count = 0;
    char **file_names = get_filenames(dir, &count);
    printf("%s:\n", dir);
    if (file_names == NULL || count == 0) {
        return;
    }
    // First pass: print all entries in this directory
    for (int i = 0; i < count; i++) {
        // Build full path for each entry
        char fullpath[1024];
        snprintf(fullpath, sizeof(fullpath), "%s/%s", dir, file_names[i]);
        struct stat info;
        if (lstat(fullpath, &info) == -1) {
            perror("lstat");
            continue;
        }
        // Print colored filename
        print_colored(info.st_mode, file_names[i]);
        printf(" ");
    }
    printf("\n");
    // Second pass: recurse into subdirectories
    for (int i = 0; i < count; i++) {
        char fullpath[1024];
        snprintf(fullpath, sizeof(fullpath), "%s/%s", dir, file_names[i]);
        struct stat info;
        if (lstat(fullpath, &info) == -1) {
            perror("lstat");
            continue;
        }
        // Skip . and ..
        if (strcmp(file_names[i], ".") == 0 || strcmp(file_names[i], "..") == 0)
            continue;
        // If entry is a directory, recurse
        if ((info.st_mode & 0170000) == 0040000) { // Directory
            printf("\n");
            do_ls_R(fullpath);
        }
    }
    free_files(file_names, count);
}


int main(int argc, char const *argv[]) {
    if (argc == 1) {
        do_ls(".");
    } 
    else if (strcmp(argv[1], "-l") == 0) {
        if (argc == 2) {
            do_l_ls(".");
        } else {
            for (int i = 2; i < argc; i++) {
                printf("Directory listing of %s:\n", argv[i]);
                do_l_ls(argv[i]);
            }
        }
    } 
	else if (strcmp(argv[1], "-x") == 0){
		if (argc == 2) {
			do_x_ls(".");
		} else {
			for (int i = 2; i < argc; i++) {
                printf("Directory listing of %s:\n", argv[i]);
                do_x_ls(argv[i]);
            }
		}
	}
	else if (strcmp(argv[1], "-R") == 0){
		if (argc == 2) {
			do_ls_R(".");
		} else {
			for (int i = 2; i < argc; i++) {
                printf("Directory listing of %s:\n", argv[i]);
                do_ls_R(argv[i]);
            }
		}
	}
    else {
        for (int i = 1; i < argc; i++) {
            printf("Directory listing of %s:\n", argv[i]);
            do_ls(argv[i]);
        }
    }
    return 0;
}

