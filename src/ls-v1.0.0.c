#include <stdio.h> // For printf(), fprintf(), perror()
#include <stdlib.h> // For general utilities like exit()
#include <dirent.h> // For directory handling functions (opendir, readdir, closedir)
#include <errno.h> // For errno and error reporting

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

int main(int argc, char const *argv[]){
	if (argc == 1){
		do_ls(".");
	} else {
		for(int i = 1; i < argc; i++){
			printf("Directory listing of %s : \n", argv[i]);
			do_ls(argv[i]);
		}
		
	}
	return 0;
}
