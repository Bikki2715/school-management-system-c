/* School Management System - console application in C (C99).
 * Roles: Admin, Teacher, Student. Data is saved in binary files.
 * Build: gcc -std=c99 -Wall -Wextra school_management.c -o school
 */
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_USERS   500
#define MAX_ATT     20000
#define MAX_NOTICES 200
#define USERS_FILE  "users.dat"
#define ATT_FILE    "attendance.dat"
#define NOTICE_FILE "notices.dat"

enum { ADMIN = 1, TEACHER, STUDENT };

typedef struct {
    int id, role, approved;
    int cls;                /* class 1-12 (students only)       */
    double amount;          /* student: fee, teacher: salary    */
    char name[50], username[30];
    unsigned long password; /* hash, for learning purposes only */
} User;

typedef struct { int studentId; char date[11]; char status; } Attendance;
typedef struct { char author[50]; char text[200]; } Notice;

static User users[MAX_USERS];
static Attendance att[MAX_ATT];
static Notice notices[MAX_NOTICES];
static int nUsers, nAtt, nNotices;

/* ---------- file handling ---------- */
static int load(const char *file, void *data, size_t size, int max)
{
    FILE *f = fopen(file, "rb");
    if (!f) return 0;
    int n = (int)fread(data, size, (size_t)max, f);
    fclose(f);
    return n;
}

static void save(const char *file, const void *data, size_t size, int n)
{
    FILE *f = fopen(file, "wb");
    if (!f) { perror(file); return; }
    if (fwrite(data, size, (size_t)n, f) != (size_t)n) perror(file);
    fclose(f);
}

static void saveUsers(void) { save(USERS_FILE, users, sizeof(User), nUsers); }

/* ---------- input helpers ---------- */
static void readLine(const char *prompt, char *buf, int size)
{
    for (;;) {
        printf("%s", prompt);
        fflush(stdout);
        if (!fgets(buf, size, stdin)) { puts("\nGoodbye."); exit(0); }
        if (!strchr(buf, '\n')) {          /* discard the extra input */
            int c;
            while ((c = getchar()) != '\n' && c != EOF) {}
        }
        buf[strcspn(buf, "\r\n")] = '\0';
        if (buf[0]) return;
    }
}

static int readInt(const char *prompt, int lo, int hi)
{
    char buf[32], extra;
    int v;
    for (;;) {
        readLine(prompt, buf, sizeof buf);
        if (sscanf(buf, "%d %c", &v, &extra) == 1 && v >= lo && v <= hi) return v;
        printf("Enter a number from %d to %d.\n", lo, hi);
    }
}

static double readAmount(const char *prompt)
{
    char buf[32], extra;
    double v;
    for (;;) {
        readLine(prompt, buf, sizeof buf);
        if (sscanf(buf, "%lf %c", &v, &extra) == 1 && v >= 0 && v <= 1e9) return v;
        puts("Enter a valid amount.");
    }
}

static void readDate(char *date)
{
    static const int days[] = {31, 29, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    char buf[32];
    int y, m, d;
    for (;;) {
        readLine("Date (YYYY-MM-DD): ", buf, sizeof buf);
        if (strlen(buf) == 10 && buf[4] == '-' && buf[7] == '-' &&
            sscanf(buf, "%4d-%2d-%2d", &y, &m, &d) == 3 &&
            y > 2000 && m >= 1 && m <= 12 && d >= 1 && d <= days[m - 1] &&
            !(m == 2 && d == 29 && (y % 4 != 0 || (y % 100 == 0 && y % 400 != 0)))) {
            memcpy(date, buf, 11);
            return;
        }
        puts("Invalid date.");
    }
}

/* ---------- users ---------- */
static unsigned long hashPassword(const char *s)
{
    unsigned long h = 5381;
    while (*s) h = h * 33 + (unsigned char)*s++;
    return h;
}

static User *findById(int id)
{
    for (int i = 0; i < nUsers; i++)
        if (users[i].id == id) return &users[i];
    return NULL;
}

static User *findByUsername(const char *name)
{
    for (int i = 0; i < nUsers; i++)
        if (strcmp(users[i].username, name) == 0) return &users[i];
    return NULL;
}

static void addUser(int role, int approved)
{
    if (nUsers == MAX_USERS) { puts("User list is full."); return; }
    User u;
    char pass[40];
    memset(&u, 0, sizeof u);
    u.id = nUsers ? users[nUsers - 1].id + 1 : 1;
    u.role = role;
    u.approved = approved;
    readLine("Full name: ", u.name, sizeof u.name);
    for (;;) {
        readLine("Username: ", u.username, sizeof u.username);
        if (!findByUsername(u.username)) break;
        puts("Username already taken.");
    }
    readLine("Password: ", pass, sizeof pass);
    u.password = hashPassword(pass);
    if (role == STUDENT) u.cls = readInt("Class (1-12): ", 1, 12);
    if (approved && role == STUDENT) u.amount = readAmount("Fee: ");
    if (approved && role == TEACHER) u.amount = readAmount("Salary: ");
    users[nUsers++] = u;
    saveUsers();
    printf("Account created. ID: %d%s\n", u.id, approved ? "" : " (waiting for admin approval)");
}

static void listUsers(int role, int approved)
{
    int found = 0;
    printf("\n%-5s %-25s %-15s %-6s %s\n", "ID", "Name", "Username", "Class",
           role == STUDENT ? "Fee" : "Salary");
    for (int i = 0; i < nUsers; i++) {
        const User *u = &users[i];
        if (u->role != role || u->approved != approved) continue;
        printf("%-5d %-25.25s %-15.15s %-6d %.2f\n", u->id, u->name, u->username, u->cls, u->amount);
        found = 1;
    }
    if (!found) puts("No records.");
}

static User *pickUser(int role)
{
    User *u = findById(readInt("Enter ID (0 to cancel): ", 0, 1000000));
    if (u && u->role == role) return u;
    puts("No matching record.");
    return NULL;
}

static void deleteUser(User *u)
{
    int id = u->id, kept = 0;
    for (int i = 0; i < nAtt; i++)          /* remove their attendance too */
        if (att[i].studentId != id) att[kept++] = att[i];
    nAtt = kept;
    int pos = (int)(u - users);
    memmove(u, u + 1, (size_t)(nUsers - pos - 1) * sizeof(User));
    nUsers--;
    saveUsers();
    save(ATT_FILE, att, sizeof(Attendance), nAtt);
    puts("Record deleted.");
}

static void manage(int role)
{
    const char *title = role == TEACHER ? "Teacher" : "Student";
    for (;;) {
        printf("\n--- %s Management ---\n"
               "1. Add\n2. View\n3. Approve / reject requests\n4. Update\n5. Delete\n0. Back\n", title);
        int ch = readInt("Choice: ", 0, 5);
        User *u;
        if (ch == 0) return;
        if (ch == 1) addUser(role, 1);
        if (ch == 2) listUsers(role, 1);
        if (ch == 3) {
            listUsers(role, 0);
            u = pickUser(role);
            if (!u || u->approved) continue;
            if (readInt("1. Approve  2. Reject: ", 1, 2) == 2) { deleteUser(u); continue; }
            u->amount = readAmount(role == STUDENT ? "Fee: " : "Salary: ");
            u->approved = 1;
            saveUsers();
            puts("Approved.");
        }
        if (ch == 4) {
            listUsers(role, 1);
            if (!(u = pickUser(role))) continue;
            readLine("New name: ", u->name, sizeof u->name);
            if (role == STUDENT) u->cls = readInt("New class (1-12): ", 1, 12);
            u->amount = readAmount(role == STUDENT ? "New fee: " : "New salary: ");
            saveUsers();
            puts("Updated.");
        }
        if (ch == 5) {
            listUsers(role, 1);
            if ((u = pickUser(role))) deleteUser(u);
        }
    }
}

/* ---------- attendance ---------- */
static Attendance *findAttendance(int id, const char *date)
{
    for (int i = 0; i < nAtt; i++)
        if (att[i].studentId == id && strcmp(att[i].date, date) == 0) return &att[i];
    return NULL;
}

static void takeAttendance(void)
{
    int cls = readInt("Class (1-12): ", 1, 12), count = 0;
    char date[11], mark[8], prompt[80];
    readDate(date);
    for (int i = 0; i < nUsers; i++) {
        const User *u = &users[i];
        if (u->role != STUDENT || !u->approved || u->cls != cls) continue;
        snprintf(prompt, sizeof prompt, "%s (P/A): ", u->name);
        do {
            readLine(prompt, mark, sizeof mark);
            mark[0] = (char)toupper((unsigned char)mark[0]);
        } while (mark[0] != 'P' && mark[0] != 'A');
        Attendance *a = findAttendance(u->id, date);  /* update if already marked */
        if (!a) {
            if (nAtt == MAX_ATT) { puts("Attendance file is full."); break; }
            a = &att[nAtt++];
            a->studentId = u->id;
            memcpy(a->date, date, sizeof a->date);
        }
        a->status = mark[0];
        count++;
    }
    save(ATT_FILE, att, sizeof(Attendance), nAtt);
    printf("Attendance saved for %d student(s).\n", count);
}

static void viewClassAttendance(void)
{
    int cls = readInt("Class (1-12): ", 1, 12), found = 0;
    char date[11];
    readDate(date);
    for (int i = 0; i < nAtt; i++) {
        const User *u = findById(att[i].studentId);
        if (u && u->cls == cls && strcmp(att[i].date, date) == 0) {
            printf("%-25s %c\n", u->name, att[i].status);
            found = 1;
        }
    }
    if (!found) puts("No attendance found.");
}

static void viewMyAttendance(int id)
{
    int total = 0, present = 0;
    for (int i = 0; i < nAtt; i++) {
        if (att[i].studentId != id) continue;
        printf("%s  %c\n", att[i].date, att[i].status);
        total++;
        present += att[i].status == 'P';
    }
    if (total) printf("Present %d of %d days (%.1f%%)\n", present, total, 100.0 * present / total);
    else puts("No attendance yet.");
}

/* ---------- notices ---------- */
static void postNotice(const User *by)
{
    if (nNotices == MAX_NOTICES) {          /* drop the oldest notice */
        memmove(notices, notices + 1, (MAX_NOTICES - 1) * sizeof(Notice));
        nNotices--;
    }
    Notice *n = &notices[nNotices++];
    memset(n, 0, sizeof *n);
    memcpy(n->author, by->name, sizeof n->author);
    readLine("Notice: ", n->text, sizeof n->text);
    save(NOTICE_FILE, notices, sizeof(Notice), nNotices);
    puts("Posted.");
}

static void viewNotices(void)
{
    if (!nNotices) puts("No notices.");
    for (int i = nNotices - 1; i >= 0; i--)
        printf("- %s (by %s)\n", notices[i].text, notices[i].author);
}

/* ---------- dashboards ---------- */
static void adminMenu(const User *me)
{
    for (;;) {
        puts("\n=== Admin Dashboard ===\n1. Teachers\n2. Students\n3. Take attendance\n"
             "4. View attendance\n5. Post notice\n6. View notices\n7. Fees and salaries\n0. Logout");
        switch (readInt("Choice: ", 0, 7)) {
        case 0: return;
        case 1: manage(TEACHER); break;
        case 2: manage(STUDENT); break;
        case 3: takeAttendance(); break;
        case 4: viewClassAttendance(); break;
        case 5: postNotice(me); break;
        case 6: viewNotices(); break;
        case 7: {
            double fees = 0, salaries = 0;
            for (int i = 0; i < nUsers; i++) {
                if (users[i].role == STUDENT) fees += users[i].amount;
                if (users[i].role == TEACHER) salaries += users[i].amount;
            }
            listUsers(STUDENT, 1);
            listUsers(TEACHER, 1);
            printf("\nTotal fees: %.2f\nTotal salaries: %.2f\n", fees, salaries);
            break;
        }
        }
    }
}

static void teacherMenu(const User *me)
{
    for (;;) {
        puts("\n=== Teacher Dashboard ===\n1. Take attendance\n2. View attendance\n"
             "3. Post notice\n4. View notices\n5. My salary\n0. Logout");
        switch (readInt("Choice: ", 0, 5)) {
        case 0: return;
        case 1: takeAttendance(); break;
        case 2: viewClassAttendance(); break;
        case 3: postNotice(me); break;
        case 4: viewNotices(); break;
        case 5: printf("Salary: %.2f\n", me->amount); break;
        }
    }
}

static void studentMenu(const User *me)
{
    for (;;) {
        puts("\n=== Student Dashboard ===\n1. My attendance\n2. Notices\n3. My details\n0. Logout");
        switch (readInt("Choice: ", 0, 3)) {
        case 0: return;
        case 1: viewMyAttendance(me->id); break;
        case 2: viewNotices(); break;
        case 3: printf("Name: %s\nClass: %d\nFee: %.2f\n", me->name, me->cls, me->amount); break;
        }
    }
}

static void login(void)
{
    char name[30], pass[40];
    readLine("Username: ", name, sizeof name);
    readLine("Password: ", pass, sizeof pass);
    User *u = findByUsername(name);
    if (!u || u->password != hashPassword(pass)) { puts("Wrong username or password."); return; }
    if (!u->approved) { puts("Your account is waiting for admin approval."); return; }
    User me = *u;   /* copy: the array can shift when records are deleted */
    if (me.role == ADMIN) adminMenu(&me);
    else if (me.role == TEACHER) teacherMenu(&me);
    else studentMenu(&me);
}

int main(void)
{
    nUsers = load(USERS_FILE, users, sizeof(User), MAX_USERS);
    nAtt = load(ATT_FILE, att, sizeof(Attendance), MAX_ATT);
    nNotices = load(NOTICE_FILE, notices, sizeof(Notice), MAX_NOTICES);

    if (nUsers == 0) {                      /* only the first run creates an admin */
        puts("First run: create the admin account.");
        addUser(ADMIN, 1);
    }
    for (;;) {
        puts("\n=== School Management System ===\n1. Login\n2. Teacher signup\n3. Student signup\n0. Exit");
        switch (readInt("Choice: ", 0, 3)) {
        case 0: return 0;
        case 1: login(); break;
        case 2: addUser(TEACHER, 0); break;
        case 3: addUser(STUDENT, 0); break;
        }
    }
}