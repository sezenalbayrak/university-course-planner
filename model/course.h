#ifndef COURSE_H
#define COURSE_H

#include <stdbool.h>

#define CODE_LENGTH 10
#define MAX_SLOTS 5
#define MAX_GROUPS 8
#define MAX_PREREQ 3
#define MAX_COURSES_IN_CATALOGUE 50
#define TIME_TEXT_LENGTH 6

typedef enum { MON, TUE, WED, THU, FRI } Day;
typedef enum { GROUP_LECTURE, GROUP_LAB } GroupType;
typedef enum { COURSE_MANDATORY, COURSE_ELECTIVE } CourseType;
typedef enum { SORT_BY_CODE, SORT_BY_NAME, SORT_BY_ECTS } SortField;

/*One weekly meeting of a group. Times are minutes since midnight (10:00 = 600)*/
typedef struct {
    Day day;
    int startTime;
    int endTime;
} TimeSlot;

/*Describes the information of a subjects one group (such as Digital Systems, LAB A)*/
typedef struct {
    char name[40];
    GroupType type;
    int quota;
    int stuCount;
    TimeSlot timeSlots[MAX_SLOTS];
    int timeSlotCount;
} Group;

/* A course in the catalog */
typedef struct {
    char code[CODE_LENGTH];
    char name[40];
    char teacher[40];
    int ects;
    CourseType type;
    char prereq[MAX_PREREQ][CODE_LENGTH]; /* Prereq zaten bir char dizisi, prereq[0] = M A T H 1 0 1, prereq[1] = M A T H 2 0 1*/
    int prereqCount;
    Group groups[MAX_GROUPS];
    int groupCount;
} Course;

/* Course catalogue */
typedef struct {
    Course courses[MAX_COURSES_IN_CATALOGUE];
    int courseCount;
} Catalogue;

/* Which catalogue courses to show and in which order, after search and filter.
   Holds indexes into the catalogue, the catalogue itself is never changed. */
typedef struct {
    int courseNumbers[MAX_COURSES_IN_CATALOGUE];
    int courseCount;
} CourseList;

/* Search and filter options chosen on the catalogue screen.
   An empty search text or a type of -1 means "no filter". */
typedef struct {
    char search[40];
    int courseType;
    bool onlyAvailable;
} CourseFilter;


/*
pass-by-value vs passing a pointer:
NON-const --> we are giving the copy of the information so the actual information does not budge
*/

bool timeSlotsOverlap(TimeSlot a, TimeSlot b); /*Bu fonksiyon zaten a ve b nin gerçek değerlerini değiştirmeyeceğinden const kullanmamıza gerek yok. */

bool groupsConflict(const Group *a, const Group *b); /*fonksiyonun a ve b değerlerini değiştirme ihtimali var, yüzden const kullanıyoruz ki asıl değerler değişmesin. */

const Course *findCourseByCode(const Catalogue *catalogue, const char *code); /*Katalogdan aranan dersi bulur. */

bool courseHasLab(const Course *course); /* Dersin minimum bir labı olup olmadığını kontrol eder. */

bool isValidGroup(const Course *course, int groupNumber, GroupType groupType); /* Bu numara, bu derste istenen tipte geçerli bir grup mu? */

Course *findCourseForUpdate(Catalogue *catalogue, const char *code); /* Admin modu için findCourseByCode. Verileri değiştirir, bu sebeple const kullanmıyoruz. */

bool addCourse(Catalogue *catalogue, const Course *newCourse); /*Kataloğa ders eklenir. */

bool removeCourse(Catalogue *catalogue, const char *code); /*katalogdan ders silinir. */

bool addGroup(Course *course, const Group *group); /*Derse yeni grup eklenir. */

bool setGroupQuota(Course *course, int groupCount, int newQuota); /*Yeni eklenen grubun kontenjanı belirlenir. */

bool removeGroup(Course *course, int groupNumber); /*Katalogdan grup çıkartmak için. */

bool addPrerequisite(Course *course, const char *code); /*Derse ön koşul eklenir. */

bool removePrerequisite(Course *course, const char *code); /*Derste var olan bir ön koşulu kaldırır. */

const char *dayToString(Day day); /*Enum olan gün bilgisini storage için string'e çevirir. */

int dayFromString(const char *text); /*String olan gün'ü fonksiyona işleyebilmek için sayıya çevirir. */

void formatTime(int minutes, char *out); /* Saatleri normalde 10*60 şeklinde tuttuğumuz için storage da printleyeceğimiz zaman 600 gözükmesi yerine 10:00 gözükmesi için kullanılır. */

int parseTime(const char *text); /* formatTime'ın tam tersini yapar: 10:00 --> 600*/ 

bool isGroupFull(const Group *group); /*Checks if a spesific groups capacity is full or not. */

CourseList filterCatalogue(const Catalogue *catalogue, const CourseFilter *courseFilter); /* Returns the catalogue courses that match the filter, in catalogue order. */

void sortCourseList(const Catalogue *catalogue, CourseList *list, SortField field); /* Sorts the course list in ascending order by the chosen field. Only the list is reordered, the catalogue does not change. */

/* Returns true if at least one lecture group of the course still has
   free places. Labs are not counted: a course is open if you can
   join one of its lectures. */
bool courseHasFreePlace(const Course *course);

#endif