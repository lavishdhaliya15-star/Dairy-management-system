#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define MAX_COWS 100
#define MAX_RECORDS 10000
#define NAME_LEN 30
#define DATE_LEN 11
#define COW_FILE "cows.csv"
#define RECORD_FILE "records.csv"
#define REPORT_FILE "summary_report.txt"

typedef struct {
    int id;
    char name[NAME_LEN];
} Cow;

typedef struct {
    char date[DATE_LEN];
    int cowId;
    float morning;
    float evening;
} Record;

static Cow cows[MAX_COWS];
static Record records[MAX_RECORDS];
static int cowCount = 0;
static int recCount = 0;

/* Input Helpers */

static void readLine(const char *prompt, char *buf, size_t size)
{
    printf("%s", prompt);

    if (fgets(buf, (int)size, stdin) == NULL) {
        buf[0] = '\0';
        return;
    }

    buf[strcspn(buf, "\r\n")] = '\0';
}

static int readInt(const char *prompt)
{
    char buf[64];
    char *end;
    long v;

    for (;;) {
        readLine(prompt, buf, sizeof buf);
        v = strtol(buf, &end, 10);

        if (end != buf && *end == '\0')
            return (int)v;

        printf("Invalid number, try again.\n");
    }
}

static float readLitres(const char *prompt)
{
    char buf[64];
    char *end;
    float v;

    for (;;) {
        readLine(prompt, buf, sizeof buf);
        v = strtof(buf, &end);

        if (end != buf && *end == '\0' &&
            v >= 0.0f && v <= 100.0f)
            return v;

        printf("Enter litres between 0 and 100.\n");
    }
}

/* Date Validation (DD-MM-YYYY) */
static int dateCmp(const char *a, const char *b)
{
    int c = strncmp(a + 6, b + 6, 4);   /* year */
    if (c) return c;
    c = strncmp(a + 3, b + 3, 2);       /* month */
    if (c) return c;
    return strncmp(a, b, 2);            /* day */
}

/* Lookup Helpers */
static int findCow(int id)
{
    for (int i = 0; i < cowCount; i++)
        if (cows[i].id == id)
            return i;

    return -1;
}

static int findRecord(const char *date, int cowId)
{
    for (int i = 0; i < recCount; i++)
        if (records[i].cowId == cowId &&
            strcmp(records[i].date, date) == 0)
            return i;

    return -1;
}

/* File Storage */
static void loadData(void)
{
    char line[256];

    FILE *fp = fopen(COW_FILE, "r");

    if (fp) {
        while (cowCount < MAX_COWS &&
               fgets(line, sizeof line, fp)) {
            Cow c;

            if (sscanf(line, "%d,%29[^\r\n]",
                       &c.id, c.name) == 2)
                cows[cowCount++] = c;
        }

        fclose(fp);
    }

    fp = fopen(RECORD_FILE, "r");

    if (fp) {
        while (recCount < MAX_RECORDS &&
               fgets(line, sizeof line, fp)) {
            Record r;

            if (sscanf(line, "%10[^,],%d,%f,%f",
                       r.date, &r.cowId,
                       &r.morning, &r.evening) == 4)
                records[recCount++] = r;
        }

        fclose(fp);
    }
}

static void saveCows(void)
{
    FILE *fp = fopen(COW_FILE, "w");

    if (!fp) {
        printf("Error: cannot write %s\n", COW_FILE);
        return;
    }

    for (int i = 0; i < cowCount; i++)
        fprintf(fp, "%d,%s\n",
                cows[i].id, cows[i].name);

    fclose(fp);
}

static void saveRecords(void)
{
    FILE *fp = fopen(RECORD_FILE, "w");

    if (!fp) {
        printf("Error: cannot write %s\n", RECORD_FILE);
        return;
    }

    for (int i = 0; i < recCount; i++)
        fprintf(fp, "%s,%d,%.2f,%.2f\n",
                records[i].date,
                records[i].cowId,
                records[i].morning,
                records[i].evening);

    fclose(fp);
}

/* Menu Actions */
