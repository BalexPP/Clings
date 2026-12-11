#define _GNU_SOURCE

#include <ctype.h>
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>

#define MAX_EXERCISES 128
#define MAX_PATH 512
#define MAX_HINT 512

struct exercise {
    char path[MAX_PATH];
    char hint[MAX_HINT];
};

static const char *topics[] = {
    "Variables",
    "datatypes",
    "loops",
    "arrays",
    "strings",
    "2Darrays",
    "functions",
    "pointers",
    "DynamicMemoryAllocation",
    "structures",
    "enums",
    "files",
    "macros",
    NULL
};

static void rstrip(char *s)
{
    size_t n = strlen(s);
    while (n > 0 && isspace((unsigned char)s[n - 1])) {
        s[--n] = '\0';
    }
}

static int ends_with(const char *s, const char *suffix)
{
    size_t n = strlen(s);
    size_t m = strlen(suffix);
    return n >= m && strcmp(s + n - m, suffix) == 0;
}

static int cmpstr(const void *a, const void *b)
{
    const char *const *sa = a;
    const char *const *sb = b;
    return strcmp(*sa, *sb);
}

static const char *find_compiler(void)
{
    if (system("command -v gcc >/dev/null 2>&1") == 0) {
        return "gcc";
    }
    if (system("command -v clang >/dev/null 2>&1") == 0) {
        return "clang";
    }
    return NULL;
}

static int join_path(char *dst, size_t dstlen, const char *dir, const char *name)
{
    size_t nd = strlen(dir);
    size_t nn = strlen(name);

    if (nd + 1 + nn + 1 > dstlen) {
        return -1;
    }
    memcpy(dst, dir, nd);
    dst[nd] = '/';
    memcpy(dst + nd + 1, name, nn + 1);
    return 0;
}

static void load_hint(const char *dir, int index, char *out, size_t outlen)
{
    char path[MAX_PATH];
    FILE *fp;
    char *line = NULL;
    size_t len = 0;
    int i = 0;
    int found = 0;

    snprintf(out, outlen, "No hint for this problem.");
    if (join_path(path, sizeof path, dir, "hint.txt") != 0) {
        return;
    }
    fp = fopen(path, "r");
    if (fp == NULL) {
        return;
    }

    while (getline(&line, &len, fp) != -1) {
        if (i == index) {
            rstrip(line);
            snprintf(out, outlen, "%s", line[0] ? line : "No hint for this problem.");
            found = 1;
            break;
        }
        i++;
    }
    free(line);
    fclose(fp);
    (void)found;
}

static int collect(struct exercise *ex, int max)
{
    int n = 0;
    int t;

    for (t = 0; topics[t] != NULL && n < max; t++) {
        char dirpath[MAX_PATH];
        DIR *dir;
        struct dirent *de;
        char *names[64];
        int nc = 0;
        int i;

        snprintf(dirpath, sizeof dirpath, "Problems/%s", topics[t]);
        dir = opendir(dirpath);
        if (dir == NULL) {
            continue;
        }

        while ((de = readdir(dir)) != NULL) {
            if (!ends_with(de->d_name, ".c") || nc >= 64) {
                continue;
            }
            names[nc] = strdup(de->d_name);
            if (names[nc] == NULL) {
                perror("strdup");
                closedir(dir);
                exit(1);
            }
            nc++;
        }
        closedir(dir);
        qsort(names, (size_t)nc, sizeof names[0], cmpstr);

        for (i = 0; i < nc && n < max; i++) {
            if (join_path(ex[n].path, sizeof ex[n].path, dirpath, names[i]) != 0) {
                fprintf(stderr, "Skipping overlong path under %s\n", dirpath);
                continue;
            }
            load_hint(dirpath, i, ex[n].hint, sizeof ex[n].hint);
            n++;
        }
        for (i = 0; i < nc; i++) {
            free(names[i]);
        }
    }
    return n;
}

static int compile_file(const char *cc, const char *path, int quiet)
{
    char *cmd = NULL;
    int rc;
    int written;

    written = asprintf(&cmd,
                       "%s -std=c11 -Wall -Wextra -o /tmp/clings-current '%s'%s",
                       cc, path, quiet ? " >/dev/null 2>&1" : "");
    if (written < 0 || cmd == NULL) {
        perror("asprintf");
        return 1;
    }
    if (!quiet) {
        printf("\n$ %s\n", cmd);
    }
    fflush(stdout);
    rc = system(cmd);
    free(cmd);
    if (rc == -1) {
        perror("system");
        return 1;
    }
    return WIFEXITED(rc) && WEXITSTATUS(rc) == 0 ? 0 : 1;
}

/* 1 if the exercise still contains the "I AM NOT DONE" marker. */
static int not_done(const char *path)
{
    FILE *fp = fopen(path, "r");
    char buf[1024];
    int found = 0;

    if (fp == NULL) {
        perror(path);
        return 1;
    }
    while (fgets(buf, sizeof buf, fp) != NULL) {
        if (strstr(buf, "I AM NOT DONE") != NULL) {
            found = 1;
            break;
        }
    }
    fclose(fp);
    return found;
}

/* Returns 0 on a line, -1 on EOF. */
static int read_line(char *buf, size_t n)
{
    if (fgets(buf, (int)n, stdin) == NULL) {
        buf[0] = '\0';
        return -1;
    }
    rstrip(buf);
    return 0;
}

static int prompt(char *buf, size_t n)
{
    printf("> ");
    fflush(stdout);
    return read_line(buf, n);
}

/* 0 to try again, -1 on EOF. A hint request prints the hint and waits for Enter. */
static int ask(const char *hint)
{
    char answer[64];

    if (prompt(answer, sizeof answer) != 0) {
        return -1;
    }
    if (strcmp(answer, "hint") == 0 || strcmp(answer, "problem.hint") == 0) {
        printf("Hint: %s\n", hint);
        printf("Press Enter to try again.\n");
        fflush(stdout);
        if (prompt(answer, sizeof answer) != 0) {
            return -1;
        }
    }
    return 0;
}

static int ensure_problems_dir(void)
{
    DIR *dir = opendir("Problems");
    if (dir == NULL) {
        fprintf(stderr, "Cannot open Problems/. Run ./compile from the C-lings directory.\n");
        return -1;
    }
    closedir(dir);
    return 0;
}

static int watch(const char *cc)
{
    struct exercise ex[MAX_EXERCISES];
    int n;
    int i;

    if (ensure_problems_dir() != 0) {
        return 1;
    }
    n = collect(ex, MAX_EXERCISES);
    if (n == 0) {
        fprintf(stderr, "No exercises found under Problems/.\n");
        return 1;
    }

    printf("C-lings: %d exercises, starting at the first one that still needs work.\n", n);
    printf("Edit the file in your editor. Type hint for a hint, or press Enter to compile again.\n");

    for (i = 0; i < n; i++) {
        printf("\n======== [%d/%d] %s ========\n", i + 1, n, ex[i].path);
        for (;;) {
            if (compile_file(cc, ex[i].path, 0) != 0) {
                printf("\nDoes not compile yet. Type hint, or press Enter to try again.\n");
                if (ask(ex[i].hint) != 0) {
                    printf("\nStopped.\n");
                    return 0;
                }
                continue;
            }
            if (not_done(ex[i].path)) {
                printf("\nIt compiles. When the exercise is finished, remove the \"I AM NOT DONE\" comment.\n");
                printf("Type hint for a hint, or press Enter to check again.\n");
                if (ask(ex[i].hint) != 0) {
                    printf("\nStopped.\n");
                    return 0;
                }
                continue;
            }
            printf("\nCONGRATULATIONS! %s is done.\n", ex[i].path);
            printf("Run it with: /tmp/clings-current\n");
            break;
        }
    }

    printf("\nAll exercises are done.\n");
    return 0;
}

static int verify(const char *cc)
{
    struct exercise ex[MAX_EXERCISES];
    int n;
    int i;
    int failed = 0;
    int pending = 0;
    int done = 0;

    if (ensure_problems_dir() != 0) {
        return 1;
    }
    n = collect(ex, MAX_EXERCISES);
    if (n == 0) {
        fprintf(stderr, "No exercises found under Problems/.\n");
        return 1;
    }

    for (i = 0; i < n; i++) {
        if (compile_file(cc, ex[i].path, 1) != 0) {
            printf("FAIL     %s\n", ex[i].path);
            failed++;
        } else if (not_done(ex[i].path)) {
            printf("PENDING  %s  (compiles, still marked I AM NOT DONE)\n", ex[i].path);
            pending++;
        } else {
            printf("OK       %s\n", ex[i].path);
            done++;
        }
    }

    printf("\n%d done, %d pending, %d do not compile, %d total.\n",
           done, pending, failed, n);
    return failed ? 1 : 0;
}

static void usage(const char *argv0)
{
    fprintf(stderr, "Usage: %s watch|verify\n", argv0);
    fprintf(stderr, "  watch   work through the exercises one by one\n");
    fprintf(stderr, "  verify  compile every exercise and report status\n");
}

int main(int argc, char **argv)
{
    const char *cc;

    if (argc != 2 || (strcmp(argv[1], "watch") != 0 && strcmp(argv[1], "verify") != 0)) {
        usage(argc > 0 ? argv[0] : "compile");
        return 1;
    }

    cc = find_compiler();
    if (cc == NULL) {
        fprintf(stderr, "Install GCC or Clang.\n");
        return 1;
    }

    if (strcmp(argv[1], "watch") == 0) {
        return watch(cc);
    }
    return verify(cc);
}
