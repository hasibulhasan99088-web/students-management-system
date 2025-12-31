/*
  Student Management System (Upgraded)
  ✅ Fixed available course list (students can only choose from it)
  ✅ Course Management (Add/Edit/Delete available courses)
  ✅ Save/Load (Data persistence) using 3 text files:
        available_courses.txt
        students.txt
        enrollments.txt
  ✅ Search by ID + Search by Name (partial)
  ✅ Filter: show students by course
  ✅ Sort students by ID / Name
  ✅ Reports: course-wise student count
  ✅ Basic validation: email format + phone digits

  ✅ NEW (your request):
  -> Prottekta action er por "Go Back" ba "Exit" করা যাবে।
     - Main menu action শেষে: Go back (b) / Exit (0)
     - Course Management menu action শেষে: Back to course menu (b) / Exit (0)

  Build: gcc main.c -o sms
  (Windows) you can use MinGW
*/

#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include <stdlib.h>
#include <ctype.h>

#define MAX_STUDENTS            100
#define MAX_ENROLLMENTS         500
#define MAX_AVAILABLE_COURSES   50

#define FILE_COURSES     "available_courses.txt"
#define FILE_STUDENTS    "students.txt"
#define FILE_ENROLL      "enrollments.txt"

struct StudentInfo
{
    char ID[10];
    char Name[20];
    char Email[30];
    char Phone[20];
    int  NumberOfCourse;
};

struct EnrollmentInfo
{
    char StudentID[10];
    char Code[10];
    char Name[20];
};

struct AvailableCourse
{
    char Code[10];
    char Name[20];
};

static struct StudentInfo     Students[MAX_STUDENTS];
static struct EnrollmentInfo  Enrollments[MAX_ENROLLMENTS];
static struct AvailableCourse AvailableCourses[MAX_AVAILABLE_COURSES];

static int TotalStudents = 0;
static int TotalEnroll   = 0;
static int TotalAvail    = 0;

static bool IsRunning = true;

/* ===== Forward declarations ===== */
static void ExitProject();

/* ===== Helpers ===== */

static void trim_newline(char *s)
{
    size_t n = strlen(s);
    while(n > 0 && (s[n-1] == '\n' || s[n-1] == '\r'))
    {
        s[n-1] = '\0';
        n--;
    }
}

static void input_line(const char *prompt, char *buf, int size)
{
    while(1)
    {
        printf("%s", prompt);
        if(!fgets(buf, size, stdin))
        {
            buf[0] = '\0';
            return;
        }
        trim_newline(buf);
        if(strlen(buf) == 0)
        {
            printf(" Error: Empty input not allowed.\n\n");
            continue;
        }
        return;
    }
}

static void input_line_allow_skip(const char *prompt, char *buf, int size)
{
    printf("%s", prompt);
    if(!fgets(buf, size, stdin))
    {
        strcpy(buf, "0");
        return;
    }
    trim_newline(buf);
    if(strlen(buf) == 0)
    {
        strcpy(buf, "0"); // treat empty as skip
    }
}

static int input_int_range(const char *prompt, int minv, int maxv)
{
    char tmp[64];
    while(1)
    {
        printf("%s", prompt);
        if(!fgets(tmp, sizeof(tmp), stdin)) return minv;
        trim_newline(tmp);
        if(strlen(tmp)==0) { printf(" Error: enter a number.\n\n"); continue; }

        char *endp = NULL;
        long v = strtol(tmp, &endp, 10);

        if(endp == tmp || *endp != '\0')
        {
            printf(" Error: invalid number.\n\n");
            continue;
        }
        if(v < minv || v > maxv)
        {
            printf(" Error: number must be %d to %d.\n\n", minv, maxv);
            continue;
        }
        return (int)v;
    }
}

static bool is_valid_email(const char *email)
{
    const char *at = strchr(email, '@');
    if(!at) return false;
    const char *dot = strchr(at, '.');
    if(!dot) return false;
    if(at == email) return false;
    if(*(at+1) == '\0') return false;
    if(*(dot+1) == '\0') return false;
    return true;
}

static bool is_digits_only(const char *s)
{
    if(strlen(s) == 0) return false;
    for(size_t i=0;i<strlen(s);i++)
    {
        if(!isdigit((unsigned char)s[i])) return false;
    }
    return true;
}

/* ===== Go Back / Exit ===== */
static void GoBackOrExit_Main()
{
    char buf[16];
    printf("\nGo back (b) or Exit (0)?: ");
    if(!fgets(buf, sizeof(buf), stdin))
        ExitProject();

    if(buf[0] == '0')
        ExitProject();

    system("cls"); // back to main menu
}

static void GoBackOrExit_CourseMenu()
{
    char buf[16];
    printf("\nBack to Course Menu (b) or Exit (0)?: ");
    if(!fgets(buf, sizeof(buf), stdin))
        ExitProject();

    if(buf[0] == '0')
        ExitProject();

    // else: return to course menu loop; caller continues
}

/* ===== Save/Load ===== */

static void SeedAvailableCourses()
{
    TotalAvail = 6;
    strcpy(AvailableCourses[0].Code, "CSE-101"); strcpy(AvailableCourses[0].Name, "Intro to C");
    strcpy(AvailableCourses[1].Code, "CSE-102"); strcpy(AvailableCourses[1].Name, "Data Struct");
    strcpy(AvailableCourses[2].Code, "CSE-103"); strcpy(AvailableCourses[2].Name, "Algorithms");
    strcpy(AvailableCourses[3].Code, "CSE-104"); strcpy(AvailableCourses[3].Name, "DBMS");
    strcpy(AvailableCourses[4].Code, "CSE-105"); strcpy(AvailableCourses[4].Name, "OOP");
    strcpy(AvailableCourses[5].Code, "CSE-106"); strcpy(AvailableCourses[5].Name, "Networks");
}

static void SaveAvailableCourses()
{
    FILE *f = fopen(FILE_COURSES, "w");
    if(!f) return;
    for(int i=0;i<TotalAvail;i++)
    {
        fprintf(f, "%s|%s\n", AvailableCourses[i].Code, AvailableCourses[i].Name);
    }
    fclose(f);
}

static void SaveStudents()
{
    FILE *f = fopen(FILE_STUDENTS, "w");
    if(!f) return;
    for(int i=0;i<TotalStudents;i++)
    {
        fprintf(f, "%s|%s|%s|%s|%d\n",
            Students[i].ID, Students[i].Name, Students[i].Email, Students[i].Phone, Students[i].NumberOfCourse);
    }
    fclose(f);
}

static void SaveEnrollments()
{
    FILE *f = fopen(FILE_ENROLL, "w");
    if(!f) return;
    for(int i=0;i<TotalEnroll;i++)
    {
        fprintf(f, "%s|%s|%s\n", Enrollments[i].StudentID, Enrollments[i].Code, Enrollments[i].Name);
    }
    fclose(f);
}

static void SaveAll()
{
    SaveAvailableCourses();
    SaveStudents();
    SaveEnrollments();
}

static void LoadAvailableCourses()
{
    FILE *f = fopen(FILE_COURSES, "r");
    if(!f)
    {
        SeedAvailableCourses();
        SaveAvailableCourses();
        return;
    }

    TotalAvail = 0;
    char line[256];
    while(fgets(line, sizeof(line), f) && TotalAvail < MAX_AVAILABLE_COURSES)
    {
        trim_newline(line);
        if(strlen(line)==0) continue;

        char *code = strtok(line, "|");
        char *name = strtok(NULL, "|");
        if(!code || !name) continue;

        strncpy(AvailableCourses[TotalAvail].Code, code, sizeof(AvailableCourses[TotalAvail].Code)-1);
        AvailableCourses[TotalAvail].Code[sizeof(AvailableCourses[TotalAvail].Code)-1] = '\0';

        strncpy(AvailableCourses[TotalAvail].Name, name, sizeof(AvailableCourses[TotalAvail].Name)-1);
        AvailableCourses[TotalAvail].Name[sizeof(AvailableCourses[TotalAvail].Name)-1] = '\0';

        TotalAvail++;
    }
    fclose(f);

    if(TotalAvail == 0)
    {
        SeedAvailableCourses();
        SaveAvailableCourses();
    }
}

static void LoadStudents()
{
    FILE *f = fopen(FILE_STUDENTS, "r");
    if(!f) { TotalStudents = 0; return; }

    TotalStudents = 0;
    char line[512];
    while(fgets(line, sizeof(line), f) && TotalStudents < MAX_STUDENTS)
    {
        trim_newline(line);
        if(strlen(line)==0) continue;

        char *id    = strtok(line, "|");
        char *name  = strtok(NULL, "|");
        char *email = strtok(NULL, "|");
        char *phone = strtok(NULL, "|");
        char *noc   = strtok(NULL, "|");

        if(!id || !name || !email || !phone || !noc) continue;

        strncpy(Students[TotalStudents].ID, id, sizeof(Students[TotalStudents].ID)-1);
        Students[TotalStudents].ID[sizeof(Students[TotalStudents].ID)-1] = '\0';

        strncpy(Students[TotalStudents].Name, name, sizeof(Students[TotalStudents].Name)-1);
        Students[TotalStudents].Name[sizeof(Students[TotalStudents].Name)-1] = '\0';

        strncpy(Students[TotalStudents].Email, email, sizeof(Students[TotalStudents].Email)-1);
        Students[TotalStudents].Email[sizeof(Students[TotalStudents].Email)-1] = '\0';

        strncpy(Students[TotalStudents].Phone, phone, sizeof(Students[TotalStudents].Phone)-1);
        Students[TotalStudents].Phone[sizeof(Students[TotalStudents].Phone)-1] = '\0';

        Students[TotalStudents].NumberOfCourse = atoi(noc);
        TotalStudents++;
    }
    fclose(f);
}

static void LoadEnrollments()
{
    FILE *f = fopen(FILE_ENROLL, "r");
    if(!f) { TotalEnroll = 0; return; }

    TotalEnroll = 0;
    char line[256];
    while(fgets(line, sizeof(line), f) && TotalEnroll < MAX_ENROLLMENTS)
    {
        trim_newline(line);
        if(strlen(line)==0) continue;

        char *sid  = strtok(line, "|");
        char *code = strtok(NULL, "|");
        char *name = strtok(NULL, "|");
        if(!sid || !code || !name) continue;

        strncpy(Enrollments[TotalEnroll].StudentID, sid, sizeof(Enrollments[TotalEnroll].StudentID)-1);
        Enrollments[TotalEnroll].StudentID[sizeof(Enrollments[TotalEnroll].StudentID)-1] = '\0';

        strncpy(Enrollments[TotalEnroll].Code, code, sizeof(Enrollments[TotalEnroll].Code)-1);
        Enrollments[TotalEnroll].Code[sizeof(Enrollments[TotalEnroll].Code)-1] = '\0';

        strncpy(Enrollments[TotalEnroll].Name, name, sizeof(Enrollments[TotalEnroll].Name)-1);
        Enrollments[TotalEnroll].Name[sizeof(Enrollments[TotalEnroll].Name)-1] = '\0';

        TotalEnroll++;
    }
    fclose(f);
}

static void LoadAll()
{
    LoadAvailableCourses();
    LoadStudents();
    LoadEnrollments();

    // re-sync NumberOfCourse (so file mismatch হলেও ঠিক থাকবে)
    for(int s=0; s<TotalStudents; s++)
    {
        int c=0;
        for(int e=0; e<TotalEnroll; e++)
            if(strcmp(Enrollments[e].StudentID, Students[s].ID)==0) c++;
        Students[s].NumberOfCourse = c;
    }
}

/* ===== Core utilities ===== */

static int FindStudentIndexByID(const char *id)
{
    for(int i=0;i<TotalStudents;i++)
        if(strcmp(Students[i].ID, id) == 0) return i;
    return -1;
}

static int CountEnrollmentsOfStudent(const char *id)
{
    int c=0;
    for(int i=0;i<TotalEnroll;i++)
        if(strcmp(Enrollments[i].StudentID, id) == 0) c++;
    return c;
}

static int FindAvailCourseIndexByCode(const char *code)
{
    for(int i=0;i<TotalAvail;i++)
        if(strcmp(AvailableCourses[i].Code, code)==0) return i;
    return -1;
}

static bool EnrollmentExists(const char *sid, const char *code)
{
    for(int i=0;i<TotalEnroll;i++)
        if(strcmp(Enrollments[i].StudentID, sid)==0 && strcmp(Enrollments[i].Code, code)==0)
            return true;
    return false;
}

static int IsAlreadyExists(char GivenLine[300], char InfoType, char StudentID[300])
{
    int EmailExists = 0, PhoneExists = 0, IDExists = 0;

    for(int ep=0; ep<TotalStudents; ep++)
    {
        if(strcmp(GivenLine, Students[ep].ID) == 0) IDExists++;
        if(strcmp(GivenLine, Students[ep].Email) == 0 && strcmp(StudentID, Students[ep].ID) != 0) EmailExists++;
        if(strcmp(GivenLine, Students[ep].Phone) == 0 && strcmp(StudentID, Students[ep].ID) != 0) PhoneExists++;
    }

    if(InfoType == 'i') return IDExists;
    if(InfoType == 'e') return EmailExists;
    if(InfoType == 'p') return PhoneExists;
    return 0;
}

static void DeleteEnrollmentByIndex(int idx)
{
    for(int i=idx;i<TotalEnroll-1;i++) Enrollments[i] = Enrollments[i+1];
    TotalEnroll--;
}

static void DeleteStudentByIndex(int idx)
{
    for(int i=idx;i<TotalStudents-1;i++) Students[i] = Students[i+1];
    TotalStudents--;
}

/* ===== UI / Features ===== */

static void ShowAvailableCourses()
{
    printf("\nAvailable Courses:\n");
    printf("------------------\n");
    for(int i=0;i<TotalAvail;i++)
    {
        printf(" [%d] %s - %s\n", i+1, AvailableCourses[i].Code, AvailableCourses[i].Name);
    }
    printf("\n");
}

static void AddNewStudent()
{
    if(TotalStudents >= MAX_STUDENTS)
    {
        printf(" Error: Student limit reached.\n");
        return;
    }
    if(TotalAvail == 0)
    {
        printf(" Error: No available courses. Add courses first.\n");
        return;
    }

    char id[300], name[300], email[300], phone[300];

    while(1)
    {
        input_line(" Enter The ID (max 9 chars): ", id, sizeof(id));
        if((int)strlen(id) > 9) { printf(" Error: too long.\n\n"); continue; }
        if(IsAlreadyExists(id,'i',id) > 0) { printf(" Error: ID already exists.\n\n"); continue; }
        break;
    }

    while(1)
    {
        input_line(" Enter The Name (max 19 chars): ", name, sizeof(name));
        if((int)strlen(name) > 19) { printf(" Error: too long.\n\n"); continue; }
        break;
    }

    while(1)
    {
        input_line(" Enter The Email (max 29 chars): ", email, sizeof(email));
        if((int)strlen(email) > 29) { printf(" Error: too long.\n\n"); continue; }
        if(!is_valid_email(email)) { printf(" Error: invalid email format.\n\n"); continue; }
        if(IsAlreadyExists(email,'e',id) > 0) { printf(" Error: Email already exists.\n\n"); continue; }
        break;
    }

    while(1)
    {
        input_line(" Enter The Phone (digits only, max 19): ", phone, sizeof(phone));
        if((int)strlen(phone) > 19) { printf(" Error: too long.\n\n"); continue; }
        if(!is_digits_only(phone)) { printf(" Error: digits only.\n\n"); continue; }
        if(IsAlreadyExists(phone,'p',id) > 0) { printf(" Error: Phone already exists.\n\n"); continue; }
        break;
    }

    int maxSelectable = (TotalAvail < 4) ? TotalAvail : 4;
    int numCourses = input_int_range(" Number of courses (1-4): ", 1, maxSelectable);

    // store student
    strcpy(Students[TotalStudents].ID, id);
    strcpy(Students[TotalStudents].Name, name);
    strcpy(Students[TotalStudents].Email, email);
    strcpy(Students[TotalStudents].Phone, phone);
    Students[TotalStudents].NumberOfCourse = 0; // will set after enroll
    TotalStudents++;

    // choose courses
    for(int k=0;k<numCourses;k++)
    {
        while(1)
        {
            ShowAvailableCourses();
            int choice = input_int_range(" Select a course by number: ", 1, TotalAvail);
            const char *ccode = AvailableCourses[choice-1].Code;
            const char *cname = AvailableCourses[choice-1].Name;

            if(EnrollmentExists(id, ccode))
            {
                printf(" Error: already selected.\n\n");
                continue;
            }
            if(TotalEnroll >= MAX_ENROLLMENTS)
            {
                printf(" Error: enrollment limit reached.\n");
                break;
            }

            strcpy(Enrollments[TotalEnroll].StudentID, id);
            strcpy(Enrollments[TotalEnroll].Code, ccode);
            strcpy(Enrollments[TotalEnroll].Name, cname);
            TotalEnroll++;
            break;
        }
    }

    // update NOC
    int si = FindStudentIndexByID(id);
    if(si >= 0) Students[si].NumberOfCourse = CountEnrollmentsOfStudent(id);

    SaveAll();
    printf("\n Student Added Successfully.\n");
}

static void ShowAllStudents()
{
    if(TotalStudents == 0)
    {
        printf(" No students.\n");
        return;
    }

    printf("|==========|====================|==============================|====================|=============|\n");
    printf("|    ID    |        Name        |            Email             |       Phone        |  NO.Course  |\n");
    printf("|==========|====================|==============================|====================|=============|\n");

    for(int i=0; i<TotalStudents; i++)
    {
        printf("|%s", Students[i].ID);
        for(int j=0; j < (10-(int)strlen(Students[i].ID)); j++) printf(" ");

        printf("|%s", Students[i].Name);
        for(int j=0; j < (20-(int)strlen(Students[i].Name)); j++) printf(" ");

        printf("|%s", Students[i].Email);
        for(int j=0; j < (30-(int)strlen(Students[i].Email)); j++) printf(" ");

        printf("|%s", Students[i].Phone);
        for(int j=0; j < (20-(int)strlen(Students[i].Phone)); j++) printf(" ");

        printf("|%d", Students[i].NumberOfCourse);
        for(int j=0; j < 12; j++) printf(" ");

        printf("|\n");
        printf("|----------|--------------------|------------------------------|--------------------|-------------|\n");
    }
}

static void ShowStudentDetails(const char *id)
{
    int idx = FindStudentIndexByID(id);
    if(idx < 0)
    {
        printf(" No Student Found.\n");
        return;
    }

    printf("\n Student Informations\n");
    printf("-------------------------\n");
    printf(" ID:    %s\n", Students[idx].ID);
    printf(" Name:  %s\n", Students[idx].Name);
    printf(" Email: %s\n", Students[idx].Email);
    printf(" Phone: %s\n", Students[idx].Phone);
    printf(" Total Courses: %d\n", Students[idx].NumberOfCourse);

    int c=0;
    for(int i=0;i<TotalEnroll;i++)
    {
        if(strcmp(Enrollments[i].StudentID, id)==0)
        {
            c++;
            printf(" Course %d Code: %s\n", c, Enrollments[i].Code);
            printf(" Course %d Name: %s\n", c, Enrollments[i].Name);
        }
    }
}

static void SearchByID()
{
    char id[64];
    input_line(" Enter Student ID: ", id, sizeof(id));
    ShowStudentDetails(id);
}

static void SearchByName()
{
    char key[128];
    input_line(" Enter Name keyword: ", key, sizeof(key));

    char keyL[128];
    strncpy(keyL, key, sizeof(keyL)-1); keyL[sizeof(keyL)-1]='\0';
    for(size_t i=0;i<strlen(keyL);i++) keyL[i] = (char)tolower((unsigned char)keyL[i]);

    int found = 0;
    for(int i=0;i<TotalStudents;i++)
    {
        char nameL[64];
        strncpy(nameL, Students[i].Name, sizeof(nameL)-1); nameL[sizeof(nameL)-1]='\0';
        for(size_t j=0;j<strlen(nameL);j++) nameL[j] = (char)tolower((unsigned char)nameL[j]);

        if(strstr(nameL, keyL))
        {
            found++;
            printf("\n[%d]\n", found);
            ShowStudentDetails(Students[i].ID);
        }
    }

    if(found==0) printf(" No match found.\n");
}

static void DeleteStudent()
{
    char id[64];
    input_line(" Enter Student ID to delete: ", id, sizeof(id));

    int idx = FindStudentIndexByID(id);
    if(idx < 0)
    {
        printf(" No Student Found.\n");
        return;
    }

    printf("\nAbout to delete:\n");
    ShowStudentDetails(id);

    printf("\nAre you sure? (Y/N): ");
    char ans[8];
    if(!fgets(ans, sizeof(ans), stdin)) return;

    if(ans[0] != 'Y' && ans[0] != 'y')
    {
        printf(" Cancelled.\n");
        return;
    }

    for(int i=0;i<TotalEnroll;)
    {
        if(strcmp(Enrollments[i].StudentID, id)==0) DeleteEnrollmentByIndex(i);
        else i++;
    }

    DeleteStudentByIndex(idx);
    SaveAll();
    printf(" Deleted successfully.\n");
}

static void EditStudent()
{
    char id[64];
    input_line(" Enter Student ID to edit: ", id, sizeof(id));

    int idx = FindStudentIndexByID(id);
    if(idx < 0)
    {
        printf(" No Student Found.\n");
        return;
    }

    printf("\nCurrent data:\n");
    ShowStudentDetails(id);

    char newName[300], newEmail[300], newPhone[300];

    input_line_allow_skip("\n Enter New Name (0 to skip): ", newName, sizeof(newName));
    if(strcmp(newName,"0")!=0)
    {
        if((int)strlen(newName) > 19) printf(" Error: name too long. Skipped.\n");
        else strcpy(Students[idx].Name, newName);
    }

    input_line_allow_skip(" Enter New Email (0 to skip): ", newEmail, sizeof(newEmail));
    if(strcmp(newEmail,"0")!=0)
    {
        if((int)strlen(newEmail) > 29) printf(" Error: email too long. Skipped.\n");
        else if(!is_valid_email(newEmail)) printf(" Error: invalid email. Skipped.\n");
        else if(IsAlreadyExists(newEmail,'e',Students[idx].ID) > 0) printf(" Error: email exists. Skipped.\n");
        else strcpy(Students[idx].Email, newEmail);
    }

    input_line_allow_skip(" Enter New Phone (0 to skip): ", newPhone, sizeof(newPhone));
    if(strcmp(newPhone,"0")!=0)
    {
        if((int)strlen(newPhone) > 19) printf(" Error: phone too long. Skipped.\n");
        else if(!is_digits_only(newPhone)) printf(" Error: digits only. Skipped.\n");
        else if(IsAlreadyExists(newPhone,'p',Students[idx].ID) > 0) printf(" Error: phone exists. Skipped.\n");
        else strcpy(Students[idx].Phone, newPhone);
    }

    int maxSelectable = (TotalAvail < 4) ? TotalAvail : 4;
    int newCount = input_int_range("\n Change courses? Enter new course count (0 skip, 1-4 change): ", 0, maxSelectable);

    if(newCount != 0)
    {
        for(int i=0;i<TotalEnroll;)
        {
            if(strcmp(Enrollments[i].StudentID, id)==0) DeleteEnrollmentByIndex(i);
            else i++;
        }

        for(int k=0;k<newCount;k++)
        {
            while(1)
            {
                ShowAvailableCourses();
                int choice = input_int_range(" Select a course by number: ", 1, TotalAvail);
                const char *ccode = AvailableCourses[choice-1].Code;
                const char *cname = AvailableCourses[choice-1].Name;

                if(EnrollmentExists(id, ccode))
                {
                    printf(" Error: already selected.\n\n");
                    continue;
                }

                strcpy(Enrollments[TotalEnroll].StudentID, id);
                strcpy(Enrollments[TotalEnroll].Code, ccode);
                strcpy(Enrollments[TotalEnroll].Name, cname);
                TotalEnroll++;
                break;
            }
        }
        Students[idx].NumberOfCourse = CountEnrollmentsOfStudent(id);
    }

    SaveAll();
    printf("\n Updated successfully.\n");
}

static void DeleteAllStudents()
{
    printf(" Are you sure to delete ALL students? (Y/N): ");
    char ans[8];
    if(!fgets(ans, sizeof(ans), stdin)) return;

    if(ans[0] != 'Y' && ans[0] != 'y')
    {
        printf(" Cancelled.\n");
        return;
    }

    TotalStudents = 0;
    TotalEnroll   = 0;
    SaveAll();
    printf(" All students deleted.\n");
}

/* ===== Sorting ===== */
static void SortStudentsByID()
{
    for(int a=0;a<TotalStudents-1;a++)
        for(int b=0;b<TotalStudents-1-a;b++)
            if(strcmp(Students[b].ID, Students[b+1].ID) > 0)
            {
                struct StudentInfo tmp = Students[b];
                Students[b] = Students[b+1];
                Students[b+1] = tmp;
            }

    SaveStudents();
    printf(" Sorted by ID.\n");
}

static void SortStudentsByName()
{
    for(int a=0;a<TotalStudents-1;a++)
        for(int b=0;b<TotalStudents-1-a;b++)
            if(strcmp(Students[b].Name, Students[b+1].Name) > 0)
            {
                struct StudentInfo tmp = Students[b];
                Students[b] = Students[b+1];
                Students[b+1] = tmp;
            }

    SaveStudents();
    printf(" Sorted by Name.\n");
}

/* ===== Filter / Reports ===== */

static void FilterStudentsByCourse()
{
    if(TotalAvail == 0) { printf(" No available courses.\n"); return; }

    ShowAvailableCourses();
    int choice = input_int_range(" Select course number to list students: ", 1, TotalAvail);
    const char *code = AvailableCourses[choice-1].Code;

    printf("\nStudents enrolled in %s (%s):\n", AvailableCourses[choice-1].Code, AvailableCourses[choice-1].Name);
    printf("-------------------------------------------------\n");

    int shown = 0;
    for(int i=0;i<TotalStudents;i++)
    {
        bool ok = false;
        for(int e=0;e<TotalEnroll;e++)
        {
            if(strcmp(Enrollments[e].StudentID, Students[i].ID)==0 &&
               strcmp(Enrollments[e].Code, code)==0)
            {
                ok = true; break;
            }
        }
        if(ok)
        {
            shown++;
            printf(" %d) %s - %s\n", shown, Students[i].ID, Students[i].Name);
        }
    }

    if(shown==0) printf(" (No students found in this course)\n");
}

static void CourseWiseReport()
{
    if(TotalAvail == 0) { printf(" No courses.\n"); return; }

    printf("\nCourse-wise Student Count:\n");
    printf("--------------------------\n");
    for(int c=0;c<TotalAvail;c++)
    {
        int cnt = 0;
        for(int e=0;e<TotalEnroll;e++)
            if(strcmp(Enrollments[e].Code, AvailableCourses[c].Code)==0)
                cnt++;

        printf(" %s (%s) -> %d student(s)\n", AvailableCourses[c].Code, AvailableCourses[c].Name, cnt);
    }
}

/* ===== Course Management ===== */

static void AddAvailableCourse()
{
    if(TotalAvail >= MAX_AVAILABLE_COURSES)
    {
        printf(" Error: course limit reached.\n");
        return;
    }

    char code[64], name[128];
    while(1)
    {
        input_line(" Enter new course CODE (max 9 chars): ", code, sizeof(code));
        if((int)strlen(code) > 9) { printf(" Error: too long.\n\n"); continue; }
        if(FindAvailCourseIndexByCode(code) >= 0) { printf(" Error: code already exists.\n\n"); continue; }
        break;
    }
    while(1)
    {
        input_line(" Enter new course NAME (max 19 chars): ", name, sizeof(name));
        if((int)strlen(name) > 19) { printf(" Error: too long.\n\n"); continue; }
        break;
    }

    strcpy(AvailableCourses[TotalAvail].Code, code);
    strcpy(AvailableCourses[TotalAvail].Name, name);
    TotalAvail++;

    SaveAvailableCourses();
    printf(" Course added.\n");
}

static void EditAvailableCourse()
{
    if(TotalAvail == 0) { printf(" No courses.\n"); return; }

    ShowAvailableCourses();
    int choice = input_int_range(" Select course number to edit: ", 1, TotalAvail);

    char newName[128];
    input_line_allow_skip(" Enter new NAME (0 skip): ", newName, sizeof(newName));
    if(strcmp(newName,"0")!=0)
    {
        if((int)strlen(newName) > 19)
        {
            printf(" Error: too long.\n");
        }
        else
        {
            strcpy(AvailableCourses[choice-1].Name, newName);

            for(int e=0;e<TotalEnroll;e++)
                if(strcmp(Enrollments[e].Code, AvailableCourses[choice-1].Code)==0)
                    strcpy(Enrollments[e].Name, newName);

            SaveAll();
            printf(" Course updated.\n");
        }
    }
    else
    {
        printf(" Skipped.\n");
    }
}

static void DeleteAvailableCourse()
{
    if(TotalAvail == 0) { printf(" No courses.\n"); return; }

    ShowAvailableCourses();
    int choice = input_int_range(" Select course number to delete: ", 1, TotalAvail);
    char code[10];
    strcpy(code, AvailableCourses[choice-1].Code);

    printf(" Are you sure to delete %s? (Y/N): ", code);
    char ans[8];
    if(!fgets(ans, sizeof(ans), stdin)) return;

    if(ans[0] != 'Y' && ans[0] != 'y')
    {
        printf(" Cancelled.\n");
        return;
    }

    for(int e=0;e<TotalEnroll;)
    {
        if(strcmp(Enrollments[e].Code, code)==0)
        {
            char sid[10];
            strcpy(sid, Enrollments[e].StudentID);
            DeleteEnrollmentByIndex(e);

            int si = FindStudentIndexByID(sid);
            if(si >= 0) Students[si].NumberOfCourse = CountEnrollmentsOfStudent(sid);
        }
        else e++;
    }

    for(int i=choice-1;i<TotalAvail-1;i++) AvailableCourses[i] = AvailableCourses[i+1];
    TotalAvail--;

    SaveAll();
    printf(" Course deleted (and removed from enrollments).\n");
}

static void CourseManagementMenu()
{
    while(1)
    {
        system("cls");
        printf("\n\t\t **** Course Management ****\n\n");
        printf(" [1] Show Available Courses\n");
        printf(" [2] Add New Course\n");
        printf(" [3] Edit Course Name\n");
        printf(" [4] Delete Course\n");
        printf(" [0] Back to Main Menu\n\n");

        int op = input_int_range(" Enter Choice: ", 0, 4);
        system("cls");

        if(op==0) break;

        if(op==1) { ShowAvailableCourses(); GoBackOrExit_CourseMenu(); }
        if(op==2) { AddAvailableCourse(); GoBackOrExit_CourseMenu(); }
        if(op==3) { EditAvailableCourse(); GoBackOrExit_CourseMenu(); }
        if(op==4) { DeleteAvailableCourse(); GoBackOrExit_CourseMenu(); }
    }
}

/* ===== About / Exit ===== */
static void UserGuideline()
{
    printf("\n\t\t **** User Guideline ****\n\n");
    printf(" -> Fixed course list: students can only select available courses.\n");
    printf(" -> Courses can be managed from Course Management menu.\n");
    printf(" -> Data is saved automatically to text files.\n");
    printf(" -> Search by ID, Search by Name, Filter by course, Reports.\n\n");
}

static void AboutUs()
{
    printf("\n\t\t **** About ****\n\n");
    printf(" Upgraded Student Management System in C.\n");
    printf(" Features: CRUD, fixed courses, persistence, search, filter, sort, reports.\n\n");
}

static void ExitProject()
{
    system("cls");
    char ThankYou[]   = " ========= Thank You =========\n";
    char SeeYouSoon[] = " ========= See You Soon ======\n";
    for(int i=0;i<(int)strlen(ThankYou);i++) { printf("%c", ThankYou[i]); Sleep(20); }
    for(int i=0;i<(int)strlen(SeeYouSoon);i++) { printf("%c", SeeYouSoon[i]); Sleep(20); }
    exit(0);
}

/* ===== Main Menu ===== */
static void Menu()
{
    printf("\n\n\t**Student Management System (Upgraded)\n\n");
    printf("\t\t\tMAIN MENU\n");
    printf("\t\t=============================\n");
    printf("\t\t[1] Add A New student\n");
    printf("\t\t[2] Show All students\n");
    printf("\t\t[3] Search student by ID\n");
    printf("\t\t[4] Search student by Name\n");
    printf("\t\t[5] Edit a student\n");
    printf("\t\t[6] Delete a student\n");
    printf("\t\t[7] Delete all students\n");
    printf("\t\t[8] Sort students by ID\n");
    printf("\t\t[9] Sort students by Name\n");
    printf("\t\t[10] Filter students by Course\n");
    printf("\t\t[11] Report: Course-wise student count\n");
    printf("\t\t[12] Course Management (Admin)\n");
    printf("\t\t[13] User Guideline\n");
    printf("\t\t[14] About\n");
    printf("\t\t[0] Exit\n");
    printf("\t\t=============================\n");
}

/* ===== main ===== */
int main()
{
    LoadAll();

    while(IsRunning)
    {
        system("cls");
        Menu();

        int Option = input_int_range(" Enter The Choice: ", 0, 14);
        system("cls");

        switch(Option)
        {
        case 0:
            IsRunning = false;
            ExitProject();
            break;

        case 1:
            printf("\n\t\t **** Add A New Student ****\n\n");
            AddNewStudent();
            GoBackOrExit_Main();
            break;

        case 2:
            printf("\n\t\t **** All Students ****\n\n");
            ShowAllStudents();
            GoBackOrExit_Main();
            break;

        case 3:
            printf("\n\t\t **** Search Student By ID ****\n\n");
            SearchByID();
            GoBackOrExit_Main();
            break;

        case 4:
            printf("\n\t\t **** Search Student By Name ****\n\n");
            SearchByName();
            GoBackOrExit_Main();
            break;

        case 5:
            printf("\n\t\t **** Edit Student ****\n\n");
            EditStudent();
            GoBackOrExit_Main();
            break;

        case 6:
            printf("\n\t\t **** Delete Student ****\n\n");
            DeleteStudent();
            GoBackOrExit_Main();
            break;

        case 7:
            printf("\n\t\t **** Delete ALL Students ****\n\n");
            DeleteAllStudents();
            GoBackOrExit_Main();
            break;

        case 8:
            SortStudentsByID();
            GoBackOrExit_Main();
            break;

        case 9:
            SortStudentsByName();
            GoBackOrExit_Main();
            break;

        case 10:
            printf("\n\t\t **** Filter By Course ****\n\n");
            FilterStudentsByCourse();
            GoBackOrExit_Main();
            break;

        case 11:
            printf("\n\t\t **** Course-wise Report ****\n\n");
            CourseWiseReport();
            GoBackOrExit_Main();
            break;

        case 12:
            CourseManagementMenu(); // inside it has back/exit already
            break;

        case 13:
            UserGuideline();
            GoBackOrExit_Main();
            break;

        case 14:
            AboutUs();
            GoBackOrExit_Main();
            break;

        default:
            GoBackOrExit_Main();
            break;
        }
    }

    return 0;
}
