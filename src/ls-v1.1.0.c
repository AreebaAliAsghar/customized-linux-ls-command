#include <stdio.h>      // printf(), fprintf(), perror()
#include <stdlib.h>     // exit(), general utilities
#include <dirent.h>     // opendir(), readdir(), closedir()
#include <errno.h>      // errno, perror()
#include <sys/types.h>  // uid_t, gid_t, mode_t
#include <sys/stat.h>   // stat(), lstat(), struct stat
#include <unistd.h>     
#include <pwd.h>        // getpwuid()
#include <grp.h>        // getgrgid()
#include <time.h>       // ctime(), time_t
#include <string.h>     // strcmp(), strcspn(), snprintf()

void padding(const char *sr, int l, const char s) {
    int len = strlen(sr);
    int pad = l - len;
    if (pad < 0) pad = 0; // avoid negative padding
    if (s == 'S') {
        printf("%s", sr);  // print string
        for (int i = 0; i < pad; i++) printf(" ");  // trailing spaces
    } else {
        for (int i = 0; i < pad; i++) printf(" ");  // leading spaces
        printf("%s", sr);
    }
}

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


void do_l_ls(const char *dir) {
    DIR* dp = opendir(dir);
    struct dirent *entry;
    struct stat info;

    if (dp == NULL) {
        fprintf(stderr, "Can't open directory %s: ", dir);
        perror("");
        return;
    } 
    else {
        errno = 0;
        // compute total blocks and max field widths
        long total_blocks = 0;
        int max_size_width = 0;
        int max_user_width = 0;
        int max_group_width = 0;
        while ((entry = readdir(dp)) != NULL) {
            if (entry->d_name[0] == '.') continue;
            char fullpath[1024];
            snprintf(fullpath, sizeof(fullpath), "%s/%s", dir, entry->d_name);
            if (lstat(fullpath, &info) == -1) {
                perror("lstat");
                continue;
            }
            total_blocks += info.st_blocks;
            int size_width = snprintf(NULL, 0, "%ld", (long)info.st_size);
            if (size_width > max_size_width) {
                max_size_width = size_width;
            }

            struct passwd *pwd = getpwuid(info.st_uid);
            int user_len;
            if (pwd != NULL) {
                user_len = strlen(pwd->pw_name);
            } else {
                user_len = snprintf(NULL, 0, "%d", info.st_uid);
            }
            if (user_len > max_user_width) {
                max_user_width = user_len;
            }
            struct group *grp = getgrgid(info.st_gid);
            int group_len;
            if (grp != NULL) {
                group_len = strlen(grp->gr_name);
            } else {
                group_len = snprintf(NULL, 0, "%d", info.st_gid);
            }
            if (group_len > max_group_width) {
                max_group_width = group_len;
            }
        }
        printf("total %ld\n", total_blocks / 2);
        rewinddir(dp);
		// Printing
        while ((entry = readdir(dp)) != NULL) {
            if (entry->d_name[0] == '.') continue;

            char fullpath[1024];
            snprintf(fullpath, sizeof(fullpath), "%s/%s", dir, entry->d_name);
            if (lstat(fullpath, &info) == -1) {
                perror("lstat");
                continue;
            }

            get_file_mode(info.st_mode);
            get_file_permissions(info.st_mode);
            printf(" ");
            printf("%1ld ", (long)info.st_nlink);
            struct passwd *pwd = getpwuid(info.st_uid);
            char user_buf[64];
            if (pwd != NULL) {
                snprintf(user_buf, sizeof(user_buf), "%s", pwd->pw_name);
            } else {
                snprintf(user_buf, sizeof(user_buf), "%d", info.st_uid);
            }
            padding(user_buf, max_user_width, 'S');
            printf(" ");
            struct group *grp = getgrgid(info.st_gid);
            char group_buf[64];
            if (grp != NULL) {
                snprintf(group_buf, sizeof(group_buf), "%s", grp->gr_name);
            } else {
                snprintf(group_buf, sizeof(group_buf), "%d", info.st_gid);
            }
            padding(group_buf, max_group_width, 'S');
            printf(" ");
            char size_buf[32];
            snprintf(size_buf, sizeof(size_buf), "%ld", (long)info.st_size);
            padding(size_buf, max_size_width, 'L');
            printf(" ");
            convert_time(info.st_mtime);
            printf(" ");
            printf("%s\n", entry->d_name);
        }
    }
    if (errno != 0) {
        perror("Readdir failed.");
    }
    closedir(dp);
}

void do_ls(const char *dir){
	DIR *dp = opendir(dir); // Opens a directory and returns a DIR* stream
	struct dirent *entry;
	
	if (dp == NULL){
		fprintf(stderr, "Can't open directory.%s: ",dir);
		perror(""); // Prints the error description based on errno
		return;
	} else {
		errno = 0;

		while ((entry = readdir(dp)) != NULL) { // Reads one entry at a time (returns struct dirent*)
			if (entry->d_name[0] == '.'){
				continue;
			}
			printf("%s\n",entry->d_name);
		}
	}
	
	if (errno != 0){
		perror("Readdir failed.");
	}
	closedir(dp);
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
    else {
        for (int i = 1; i < argc; i++) {
            printf("Directory listing of %s:\n", argv[i]);
            do_ls(argv[i]);
        }
    }
    return 0;
}

