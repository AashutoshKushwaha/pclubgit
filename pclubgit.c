#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>

#include "pclubgit.h"
#include "util.h"

const char* go_pclub = "GO PCLUB!";

/**
 * Initializes the pclubgit repository by creating the .pclubgit directory,
 * an empty .index file, and a .prev file with an initial commit ID of all zeros.
 * Returns 0 on success.
 */
int pclubgit_init(void) {
    fs_mkdir(".pclubgit");

    FILE* findex = fopen(".pclubgit/.index", "w");
    fclose(findex);

    write_string_to_file(".pclubgit/.prev", "0000000000000000000000000000000000000000");

    return 0;
}

/**
 * Adds the specified filename to the .pclubgit/.index file if it isn't already tracked.
 * Returns 0 on success, 3 if the file is already added with an error message to stderr.
 */
int pclubgit_add(const char* filename) {
    FILE* findex = fopen(".pclubgit/.index", "r");
    FILE* fnewindex = fopen(".pclubgit/.newindex", "w");

    char line[FILENAME_SIZE];
    while (fgets(line, sizeof(line), findex)) {
        strtok(line, "\n");
        if (strcmp(line, filename) == 0) {
            fprintf(stderr, "ERROR: File %s already added\n", filename);
            fclose(findex);
            fclose(fnewindex);
            fs_rm(".pclubgit/.newindex");
            return 3;
        }
        fprintf(fnewindex, "%s\n", line);
    }

    fprintf(fnewindex, "%s\n", filename);
    fclose(findex);
    fclose(fnewindex);

    fs_mv(".pclubgit/.newindex", ".pclubgit/.index");

    return 0;
}

/**
 * Removes the specified filename from the .pclubgit/.index file if it is tracked.
 * Returns 0 on success, 1 if the file is not tracked with an error message to stderr.
 */
int pclubgit_rm(const char* filename) {
    FILE* index = fopen(".pclubgit/.index", "r");
    if (index == NULL) {
        fprintf(stderr, "ERROR: File %s not tracked\n", filename);
        return 1;
    }
    FILE* tmp = fopen(".pclubgit/.index.tmp", "w");
    if (tmp == NULL) {
        fclose(index);
        fprintf(stderr, "ERROR: File %s not tracked\n", filename);
        return 1;
    }
    char line[FILENAME_SIZE];
    int found = 0;
    while (fgets(line, sizeof(line), index) != NULL) {
        line[strcspn(line, "\n")] = '\0';
        if (strcmp(line, filename) == 0) {
            found = 1;
        } else {
            fprintf(tmp, "%s\n", line);
        }
    }
    fclose(index);
    fclose(tmp);
    if (found) {
        fs_mv(".pclubgit/.index.tmp", ".pclubgit/.index");
        return 0;
    } else {
        fs_rm(".pclubgit/.index.tmp");
        fprintf(stderr, "ERROR: File %s not tracked\n", filename);
        return 1;
    }
}

/**
 * Checks if the commit message contains "GO PCLUB!".
 * Returns 1 if true, 0 if false.
 */
int is_commit_msg_ok(const char* msg) {
    return strstr(msg, go_pclub) != NULL;
}

/**
 * Generates the next commit ID by modifying the input commit_id in place.
 * If the input is "000...0" (no commits yet), sets it to "666...6".
 * Otherwise, increments the ID where '6' -> '1', '1' -> 'c', 'c' -> '6' with carry.
 * Commit IDs are 40-character strings containing only '6', '1', 'c'.
 */
void next_commit_id(char* commit_id) {
    if (strcmp(commit_id, "0000000000000000000000000000000000000000") == 0) {
        strcpy(commit_id, "6666666666666666666666666666666666666666");
        return;
    }
    int carry = 1;
    for (int i = COMMIT_ID_BYTES - 1; i >= 0; i--) {
        if (carry == 0) break;
        if (commit_id[i] == '6') {
            commit_id[i] = '1';
            carry = 0;
        } else if (commit_id[i] == '1') {
            commit_id[i] = 'c';
            carry = 0;
        } else if (commit_id[i] == 'c') {
            commit_id[i] = '6';
            carry = 1;
        }
    }
    if (carry == 1) {
        // All characters were 'c', wrap around to "666...6"
        strcpy(commit_id, "6666666666666666666666666666666666666666");
    }
}

/**
 * Commits the current state of tracked files with the given message.
 * Returns 0 on success, 1 on error with an error message to stderr.
 */
int pclubgit_commit(const char* msg) {
    if (!is_commit_msg_ok(msg)) {
        fprintf(stderr, "ERROR: Message must contain \"%s\"\n", go_pclub);
        return 1;
    }

    char prev_id[COMMIT_ID_SIZE];
    read_string_from_file(".pclubgit/.prev", prev_id, COMMIT_ID_SIZE);

    char new_id[COMMIT_ID_SIZE];
    strcpy(new_id, prev_id);
    next_commit_id(new_id);

    char dir[512];
    sprintf(dir, ".pclubgit/%s", new_id);
    fs_mkdir(dir);

    FILE* index = fopen(".pclubgit/.index", "r");
    if (index != NULL) {
        char line[FILENAME_SIZE];
        while (fgets(line, sizeof(line), index) != NULL) {
            line[strcspn(line, "\n")] = '\0';
            char dst[512];
            sprintf(dst, "%s/%s", dir, line);
            fs_cp(line, dst);
        }
        fclose(index);
    }

    char index_dst[512];
    sprintf(index_dst, "%s/.index", dir);
    fs_cp(".pclubgit/.index", index_dst);

    char msg_path[512], prev_path[512];
    sprintf(msg_path, "%s/.msg", dir);
    sprintf(prev_path, "%s/.prev", dir);
    write_string_to_file(msg_path, msg);
    write_string_to_file(prev_path, prev_id);

    write_string_to_file(".pclubgit/.prev", new_id);

    return 0;
}

/**
 * Prints the list of tracked files and the total count to stdout.
 * Each file is printed on a new line with two spaces before it.
 * Returns 0 on success.
 */
int pclubgit_status() {
    FILE* index_file = fopen(".pclubgit/.index", "r");
    if (index_file == NULL) {
        printf("Tracked files:\n0 files total\n");
        return 0;
    }
    char line[FILENAME_SIZE];
    int count = 0;
    printf("Tracked files:\n");
    while (fgets(line, sizeof(line), index_file) != NULL) {
        line[strcspn(line, "\n")] = '\0';
        printf("  %s\n", line);
        count++;
    }
    fclose(index_file);
    printf("%d files total\n", count);
    return 0;
}

/**
 * Prints the commit history from the latest commit to the earliest.
 * Returns 0 on success, 1 if there are no commits with an error to stderr.
 */
int pclubgit_log() {
    char current_id[COMMIT_ID_SIZE];
    read_string_from_file(".pclubgit/.prev", current_id, COMMIT_ID_SIZE);

    if (strcmp(current_id, "0000000000000000000000000000000000000000") == 0) {
        fprintf(stderr, "ERROR: There are no commits!\n");
        return 1;
    }

    while (strcmp(current_id, "0000000000000000000000000000000000000000") != 0) {
        printf("\ncommit %s\n", current_id);
        char msg_path[512];
        sprintf(msg_path, ".pclubgit/%s/.msg", current_id);
        char msg[MSG_SIZE];
        read_string_from_file(msg_path, msg, MSG_SIZE);
        printf("%s\n", msg);

        char prev_path[512];
        sprintf(prev_path, ".pclubgit/%s/.prev", current_id);
        read_string_from_file(prev_path, current_id, COMMIT_ID_SIZE);
    }

    printf("\n");
    return 0;
}
