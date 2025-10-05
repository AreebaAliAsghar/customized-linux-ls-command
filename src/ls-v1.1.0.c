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


void do_l_ls(const char *dir){
    DIR* dp = opendir(dir);
    struct dirent *entry;
    struct stat info; // not pointer

    if (dp == NULL){
        fprintf(stderr, "Can't open directory %s: ", dir);
        perror("");
        return;
    } else {
        errno = 0;
		// Calculating block size and max_size of file
		long total_blocks = 0;
		int max_size_width = 0;
		while((entry = readdir(dp)) != NULL){
			
			if (entry->d_name[0] == '.') continue;
			
			char fullpath[1024];
			snprintf(fullpath, sizeof(fullpath), "%s/%s", dir, entry->d_name);
			if (lstat(fullpath, &info) == -1) {
                perror("lstat");
                continue;
            }
			
			total_blocks += info.st_blocks;
			int size_width = snprintf(NULL, 0, "%ld", (long)info.st_size);
			if (size_width > max_size_width) max_size_width = size_width;
		}
		
		printf("total %ld\n",total_blocks/2);
		rewinddir(dp);
        while((entry = readdir(dp)) != NULL){
			
            if (entry->d_name[0] == '.') continue;

            char fullpath[1024];
            snprintf(fullpath, sizeof(fullpath), "%s/%s", dir, entry->d_name); //snprintf() function returns the number of characters that would have been written if size were sufficiently large, excluding the null-terminating character. If an encoding error occurs, a negative value is returned.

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
            printf("%*ld ", max_size_width, (long)info.st_size);  // right-align size in 8-character field
            printf(" ");
            convert_time(info.st_mtime);
            printf(" ");
            printf("%s\n", entry->d_name);
        }
    }
    if (errno != 0){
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

