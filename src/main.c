#define _POSIX_C_SOURCE 200809L

#include "checksums.h"

#include <errno.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

typedef struct {
    const char *label;
    uint64_t processed_inputs;
    uint64_t hist[CHECKSUM_OP_COUNT][CHECKSUM_VALUE_COUNT];
    uint32_t occupied[CHECKSUM_OP_COUNT];
    uint64_t max_freq[CHECKSUM_OP_COUNT];
    uint8_t most_freq_val[CHECKSUM_OP_COUNT];
} dataset_result_t;

static void print_usage(const char *prog) {
    fprintf(stderr,
            "Usage: %s <usernames_wordlist> <passwords_wordlist> <output_dir>\n"
            "\n"
            "Computes histograms and summary statistics for nine 8-bit checksum\n"
            "operations over two wordlists and generates Gnuplot 3x3 PNG plots.\n",
            prog);
}

static int ensure_directory(const char *path) {
    if (path == NULL || path[0] == '\0') {
        return -1;
    }

    size_t len = strlen(path);
    char *buf = malloc(len + 1);
    if (buf == NULL) {
        perror("malloc");
        return -1;
    }
    memcpy(buf, path, len + 1);

    while (len > 1 && buf[len - 1] == '/') {
        buf[--len] = '\0';
    }

    for (size_t i = 1; i < len; i++) {
        if (buf[i] == '/') {
            buf[i] = '\0';
            if (mkdir(buf, 0755) != 0 && errno != EEXIST) {
                perror("mkdir");
                free(buf);
                return -1;
            }
            buf[i] = '/';
        }
    }

    if (mkdir(buf, 0755) != 0 && errno != EEXIST) {
        perror("mkdir");
        free(buf);
        return -1;
    }

    free(buf);
    return 0;
}

static char *join_path(const char *dir, const char *filename) {
    size_t dir_len = strlen(dir);
    while (dir_len > 1 && dir[dir_len - 1] == '/') {
        dir_len--;
    }

    const char *sep = (dir_len == 1 && dir[0] == '/') ? "" : "/";
    size_t file_len = strlen(filename);
    size_t total = dir_len + strlen(sep) + file_len + 1;

    char *out = malloc(total);
    if (out == NULL) {
        perror("malloc");
        return NULL;
    }
    snprintf(out, total, "%.*s%s%s", (int)dir_len, dir, sep, filename);
    return out;
}

static int analyze_dataset(const char *filepath, const char *label, dataset_result_t *res) {
    memset(res, 0, sizeof(*res));
    res->label = label;

    FILE *fp = fopen(filepath, "rb");
    if (fp == NULL) {
        fprintf(stderr, "Error opening '%s': %s\n", filepath, strerror(errno));
        return -1;
    }

    size_t cap = 1024;
    uint8_t *buf = malloc(cap);
    if (buf == NULL) {
        perror("malloc");
        fclose(fp);
        return -1;
    }

    const checksum_op_t *ops = checksum_get_operations();
    int ch;
    do {
        size_t len = 0;
        while ((ch = fgetc(fp)) != EOF && ch != '\n') {
            if (len == cap) {
                size_t new_cap = cap * 2;
                uint8_t *tmp = realloc(buf, new_cap);
                if (tmp == NULL) {
                    perror("realloc");
                    free(buf);
                    fclose(fp);
                    return -1;
                }
                buf = tmp;
                cap = new_cap;
            }
            buf[len++] = (uint8_t)ch;
        }

        while (len > 0 && buf[len - 1] == '\r') {
            len--;
        }

        if (len > 0) {
            res->processed_inputs++;
            for (size_t i = 0; i < CHECKSUM_OP_COUNT; i++) {
                uint8_t cksum = ops[i].fn(buf, len);
                res->hist[i][cksum]++;
            }
        }
    } while (ch != EOF);

    if (ferror(fp)) {
        fprintf(stderr, "Error reading '%s': %s\n", filepath, strerror(errno));
        free(buf);
        fclose(fp);
        return -1;
    }

    free(buf);
    fclose(fp);

    for (size_t i = 0; i < CHECKSUM_OP_COUNT; i++) {
        uint32_t occupied = 0;
        uint64_t max_freq = 0;
        uint8_t best_val = 0;

        for (size_t v = 0; v < CHECKSUM_VALUE_COUNT; v++) {
            uint64_t freq = res->hist[i][v];
            if (freq > 0) {
                occupied++;
            }
            if (freq > max_freq) {
                max_freq = freq;
                best_val = (uint8_t)v;
            }
        }

        res->occupied[i] = occupied;
        res->max_freq[i] = max_freq;
        res->most_freq_val[i] = best_val;
    }

    return 0;
}

static int write_summary_csv(const char *csv_path,
                             const dataset_result_t *usernames,
                             const dataset_result_t *passwords) {
    FILE *fp = fopen(csv_path, "w");
    if (fp == NULL) {
        fprintf(stderr, "Error writing '%s': %s\n", csv_path, strerror(errno));
        return -1;
    }

    const checksum_op_t *ops = checksum_get_operations();
    const dataset_result_t *datasets[2] = {usernames, passwords};

    fprintf(fp, "dataset,operation,processed_inputs,occupied_values,max_frequency,most_frequent_value\n");
    for (size_t d = 0; d < 2; d++) {
        const dataset_result_t *ds = datasets[d];
        for (size_t i = 0; i < CHECKSUM_OP_COUNT; i++) {
            fprintf(fp, "%s,%s,%" PRIu64 ",%" PRIu32 ",%" PRIu64 ",%u\n",
                    ds->label,
                    ops[i].name,
                    ds->processed_inputs,
                    ds->occupied[i],
                    ds->max_freq[i],
                    (unsigned int)ds->most_freq_val[i]);
        }
    }

    if (ferror(fp) || fclose(fp) != 0) {
        fprintf(stderr, "Error finalizing '%s'\n", csv_path);
        return -1;
    }

    return 0;
}

static void print_dataset_summary(const dataset_result_t *ds) {
    const checksum_op_t *ops = checksum_get_operations();
    printf("\n=== Dataset: %s (%" PRIu64 " inputs) ===\n", ds->label, ds->processed_inputs);
    printf("%-20s %10s %14s %12s\n", "Operation", "Occupied", "Max Freq", "Mode Value");
    for (size_t i = 0; i < CHECKSUM_OP_COUNT; i++) {
        printf("%-20s %10" PRIu32 " %14" PRIu64 " %12u\n",
               ops[i].name,
               ds->occupied[i],
               ds->max_freq[i],
               (unsigned int)ds->most_freq_val[i]);
    }
}

static void fprint_gp_single_quoted(FILE *gp, const char *s) {
    fputc('\'', gp);
    for (const char *p = s; *p != '\0'; p++) {
        if (*p == '\'') {
            fputs("''", gp);
        } else {
            fputc(*p, gp);
        }
    }
    fputc('\'', gp);
}

static int plot_histograms(const char *png_path,
                           const char *title,
                           const char *bar_color,
                           const dataset_result_t *ds) {
    FILE *gp = popen("gnuplot", "w");
    if (gp == NULL) {
        fprintf(stderr, "Error launching gnuplot: %s\n", strerror(errno));
        return -1;
    }

    const checksum_op_t *ops = checksum_get_operations();

    fprintf(gp, "set terminal pngcairo size 1800,1350 noenhanced font 'Sans,11'\n");
    fprintf(gp, "set output ");
    fprint_gp_single_quoted(gp, png_path);
    fprintf(gp, "\n");

    for (size_t i = 0; i < CHECKSUM_OP_COUNT; i++) {
        fprintf(gp, "$hist_%zu << EOD\n", i);
        for (size_t v = 0; v < CHECKSUM_VALUE_COUNT; v++) {
            fprintf(gp, "%zu %" PRIu64 "\n", v, ds->hist[i][v]);
        }
        fprintf(gp, "EOD\n");
    }

    fprintf(gp, "set multiplot layout 3,3 title '%s (N = %" PRIu64 ")' font 'Sans,16'\n",
            title, ds->processed_inputs);

    for (size_t i = 0; i < CHECKSUM_OP_COUNT; i++) {
        fprintf(gp, "set title '%s' font 'Sans,12'\n", ops[i].name);
        fprintf(gp, "set xlabel 'Checksum Value (0-255)'\n");
        fprintf(gp, "set ylabel 'Frequency'\n");
        fprintf(gp, "set xrange [-3:258]\n");
        fprintf(gp, "set xtics (0, 64, 128, 192, 255)\n");
        fprintf(gp, "set yrange [0:*]\n");
        fprintf(gp, "set offset 0, 0, graph 0.08, 0\n");
        fprintf(gp, "set format y '%%.0f'\n");
        fprintf(gp, "set boxwidth 0.9\n");
        fprintf(gp, "set style fill solid 0.85 noborder\n");
        fprintf(gp, "set grid ytics lc rgb '#dddddd'\n");
        fprintf(gp, "unset key\n");
        fprintf(gp, "plot $hist_%zu using 1:2 with boxes lc rgb '%s'\n", i, bar_color);
    }

    fprintf(gp, "unset multiplot\n");
    fprintf(gp, "unset output\n");

    if (ferror(gp)) {
        fprintf(stderr, "Error writing commands to gnuplot\n");
        pclose(gp);
        return -1;
    }

    int status = pclose(gp);
    if (status != 0) {
        fprintf(stderr, "gnuplot exited with status %d\n", status);
        return -1;
    }

    return 0;
}

int main(int argc, char *argv[]) {
    if (argc == 2 && (strcmp(argv[1], "-h") == 0 || strcmp(argv[1], "--help") == 0)) {
        print_usage(argv[0]);
        return EXIT_SUCCESS;
    }

    if (argc != 4) {
        print_usage(argv[0]);
        return EXIT_FAILURE;
    }

    const char *usernames_path = argv[1];
    const char *passwords_path = argv[2];
    const char *output_dir = argv[3];

    if (ensure_directory(output_dir) != 0) {
        return EXIT_FAILURE;
    }

    dataset_result_t usernames;
    dataset_result_t passwords;

    if (analyze_dataset(usernames_path, "usernames", &usernames) != 0) {
        return EXIT_FAILURE;
    }
    if (analyze_dataset(passwords_path, "passwords", &passwords) != 0) {
        return EXIT_FAILURE;
    }

    char *csv_path = join_path(output_dir, "summary.csv");
    char *usernames_png = join_path(output_dir, "usernames.png");
    char *passwords_png = join_path(output_dir, "passwords.png");
    if (csv_path == NULL || usernames_png == NULL || passwords_png == NULL) {
        free(csv_path);
        free(usernames_png);
        free(passwords_png);
        return EXIT_FAILURE;
    }

    int rc = EXIT_SUCCESS;
    if (write_summary_csv(csv_path, &usernames, &passwords) != 0) {
        rc = EXIT_FAILURE;
    }
    if (rc == EXIT_SUCCESS &&
        plot_histograms(usernames_png,
                        "8-bit Checksum Distributions: Usernames",
                        "#2b6cb0",
                        &usernames) != 0) {
        rc = EXIT_FAILURE;
    }
    if (rc == EXIT_SUCCESS &&
        plot_histograms(passwords_png,
                        "8-bit Checksum Distributions: Passwords",
                        "#2f855a",
                        &passwords) != 0) {
        rc = EXIT_FAILURE;
    }

    if (rc == EXIT_SUCCESS) {
        print_dataset_summary(&usernames);
        print_dataset_summary(&passwords);
        printf("\nGenerated outputs in '%s':\n  %s\n  %s\n  %s\n",
               output_dir, csv_path, usernames_png, passwords_png);
    }

    free(csv_path);
    free(usernames_png);
    free(passwords_png);
    return rc;
}
