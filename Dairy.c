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
static void addCow(void)
{
    if (cowCount >= MAX_COWS) {
        printf("Cow list is full.\n");
        return;
    }

    int id = readInt("Cow ID (number): ");

    if (id <= 0) {
        printf("ID must be positive.\n");
        return;
    }

    if (findCow(id) >= 0) {
        printf("A cow with ID %d already exists.\n", id);
        return;
    }

    Cow c;
    c.id = id;

    readLine("Cow name: ", c.name, sizeof c.name);

    if (c.name[0] == '\0')
        strcpy(c.name, "Unnamed");

    for (char *p = c.name; *p; p++)
        if (*p == ',')
            *p = ' ';

    cows[cowCount++] = c;

    saveCows();

    printf("Cow %d (%s) registered.\n", c.id, c.name);
}

static void listCows(void)
{
    if (cowCount == 0) {
        printf("No cows registered yet.\n");
        return;
    }

    printf("\n %-8s %-20s\n"
           " -------- --------------------\n",
           "ID", "Name");

    for (int i = 0; i < cowCount; i++)
        printf(" %-8d %-20s\n",
               cows[i].id, cows[i].name);

    printf("Total cows: %d\n", cowCount);
}

static void recordProduction(void)
{
    if (cowCount == 0) {
        printf("Register a cow first.\n");
        return;
    }

    if (recCount >= MAX_RECORDS) {
        printf("Record storage is full.\n");
        return;
    }

    int id = readInt("Cow ID: ");
    int ci = findCow(id);

    if (ci < 0) {
        printf("No cow with ID %d.\n", id);
        return;
    }

    Record r;
    r.cowId = id;

    readDate("Date (DD-MM-YYYY): ", r.date);

    if (findRecord(r.date, id) >= 0) {
        printf("%s already has a record for %s.\n",
               cows[ci].name, r.date);
        return;
    }

    r.morning = readLitres("Morning milk (litres): ");
    r.evening = readLitres("Evening milk (litres): ");

    records[recCount++] = r;

    saveRecords();

    printf("Saved: %s on %s = %.2f L "
           "(morning %.2f + evening %.2f)\n",
           cows[ci].name, r.date,
           r.morning + r.evening,
           r.morning, r.evening);
}
static void dailyReport(void)
{
    char date[DATE_LEN + 5];

    readDate("Report date (DD-MM-YYYY): ", date);

    float totM = 0, totE = 0;
    int n = 0;

    printf("\n===== DAILY REPORT: %s =====\n", date);

    printf(" %-6s %-18s %9s %9s %9s\n",
           "ID", "Name", "Morning", "Evening", "Total");

    printf(" ------ ------------------ "
           "--------- --------- ---------\n");

    for (int i = 0; i < recCount; i++) {

        if (strcmp(records[i].date, date) != 0)
            continue;

        int ci = findCow(records[i].cowId);

        printf(" %-6d %-18s %9.2f %9.2f %9.2f\n",
               records[i].cowId,
               ci >= 0 ? cows[ci].name : "?",
               records[i].morning,
               records[i].evening,
               records[i].morning + records[i].evening);

        totM += records[i].morning;
        totE += records[i].evening;
        n++;
    }

    if (n == 0) {
        printf("No records for this date.\n");
        return;
    }

    printf(" ------ ------------------ "
           "--------- --------- ---------\n");

    printf(" %-25s %9.2f %9.2f %9.2f\n",
           "TOTAL", totM, totE, totM + totE);

    printf("Cows milked: %d Average per cow: %.2f L\n",
           n, (totM + totE) / n);
}

/* Summary Report */
static void writeSummary(FILE *out)
{
    if (recCount == 0) {
        fprintf(out, "No production records available.\n");
        return;
    }

    float cowTotal[MAX_COWS] = {0};
    int cowDays[MAX_COWS] = {0};

    float grandTotal = 0, grandM = 0, grandE = 0;

    char firstDate[DATE_LEN], lastDate[DATE_LEN];

    strcpy(firstDate, records[0].date);
    strcpy(lastDate, records[0].date);

    static char dates[MAX_RECORDS][DATE_LEN];
    static float dateTotal[MAX_RECORDS];

    int dateCount = 0;

    for (int i = 0; i < recCount; i++) {

        float t = records[i].morning + records[i].evening;

        int ci = findCow(records[i].cowId);

        if (ci >= 0) {
            cowTotal[ci] += t;
            cowDays[ci]++;
        }

        grandTotal += t;
        grandM += records[i].morning;
        grandE += records[i].evening;

        if (dateCmp(records[i].date, firstDate) < 0)
            strcpy(firstDate, records[i].date);

        if (dateCmp(records[i].date, lastDate) > 0)
            strcpy(lastDate, records[i].date);

        int d;

        for (d = 0; d < dateCount; d++)
            if (strcmp(dates[d], records[i].date) == 0)
                break;

        if (d == dateCount) {
            strcpy(dates[dateCount], records[i].date);
            dateTotal[dateCount++] = 0;
        }

        dateTotal[d] += t;
    }
