#include <stdio.h>
#include <stdbool.h>
#include <string.h>
#include "course.h"

static const char *DAY_NAMES[] = { "MON", "TUE", "WED", "THU", "FRI" };

bool timeSlotsOverlap(TimeSlot a, TimeSlot b) {
    if (a.day != b.day){
        return false;
    }
    else {
        if (a.startTime < b.endTime && b.startTime < a.endTime){
            return true;
        }
        else {
            return false;
        }
    }
}

bool groupsConflict(const Group *a, const Group *b) {
    for (int i = 0; i < a->timeSlotCount; i++){
        for (int j = 0; j < b->timeSlotCount; j++){
            if (timeSlotsOverlap(a->timeSlots[i], b->timeSlots[j])){
                return true;
            }
        }
    }
    return false;
}

const Course *findCourseByCode(const Catalogue *catalogue, const char *code) {
    for (int i = 0; i < catalogue->courseCount; i++){
        if (strcmp(catalogue->courses[i].code, code) == 0){
            return &catalogue->courses[i];
        }
    }
    return NULL;
}

bool courseHasLab(const Course *course) {
    for (int i = 0; i < course->groupCount; i++){
        if (course->groups[i].type == GROUP_LAB){
            return true;
        }
    }
    return false;
}

bool isValidGroup(const Course *course, int groupNumber, GroupType groupType) {
    if ((groupNumber >= 0) && (groupNumber < course->groupCount) && (course->groups[groupNumber].type == groupType)){
        return true;
    }
    return false;
}

Course *findCourseForUpdate(Catalogue *catalogue, const char *code) {
    for (int i = 0; i < catalogue->courseCount; i++){
        if (strcmp(catalogue->courses[i].code, code) == 0){
            return &catalogue->courses[i];
        }
    }
    return NULL;
}

bool addCourse(Catalogue *catalogue, const Course *newCourse) {
    if (catalogue->courseCount >=  MAX_COURSES_IN_CATALOGUE){
        return false;
    }

    if (findCourseByCode(catalogue, newCourse->code) != NULL){
        return false;
    }

    catalogue->courses[catalogue->courseCount] = *newCourse;
    catalogue->courseCount++;
    return true;
}

bool removeCourse(Catalogue *catalogue, const char *code) {
    int index = -1;
    for (int i = 0; i < catalogue->courseCount; i++){
        if (strcmp(catalogue->courses[i].code, code) == 0){
            index = i;
            break;
        }
    }

    if (index == -1){
        return false;
    }

    for (int j = index; j < catalogue->courseCount-1; j++){
        catalogue->courses[j] = catalogue->courses[j+1];
    }
    catalogue->courseCount--;
    return true;
}

bool addGroup(Course *course, const Group *newGroup) {
    if (course->groupCount >=  MAX_GROUPS){
        return false;
    }

    course->groups[course->groupCount] = *newGroup;
    course->groupCount++;
    return true;
}

bool setGroupQuota(Course *course, int groupNumber, int newQuota) {
    if (((groupNumber < 0) || (groupNumber >= course->groupCount)) || (newQuota < 0)){
        return false;
    }

    course->groups[groupNumber].quota = newQuota;
    return true;
}

bool removeGroup(Course *course, int groupNumber) {
    if ((groupNumber < 0) || (groupNumber >= course->groupCount)){
        return false;
    }

    for (int i = 0; i < course->groupCount; i++){
        if (course->groups[i].stuCount > 0){
            return false;
        }
    }

    for (int i = groupNumber; i < course->groupCount - 1; i++){
        course->groups[i] = course->groups[i+1];
    }

    course->groupCount--;
    return true;
}

bool addPrerequisite(Course *course, const char *code) {
    if (course->prereqCount == MAX_PREREQ){
        return false;
    }
    if (strcmp(course->code, code) == 0){
        return false;
    }
    for (int i = 0; i < course->prereqCount; i++){
        if (strcmp(course->prereq[i], code) == 0){
            return false;
        }
    }
    strcpy(course->prereq[course->prereqCount], code);
    course->prereqCount++;
    return true;
}
bool removePrerequisite(Course *course, const char *code) {
    int index = -1;
    for (int i = 0; i < course->prereqCount; i++){
        if (strcmp(course->prereq[i], code) == 0){
            index = i;
            break;
        }
    }
    if (index == -1){
        return false;
    }
    for (int i = index; i < course->prereqCount-1; i++){
        strcpy(course->prereq[i], course->prereq[i+1]);
    }
    course->prereqCount--;
    return true;
}

const char *dayToString(Day day) {
    if (day >= MON && day <= FRI){
        return DAY_NAMES[day];
    } else{
        return "???";
    }
}

int dayFromString(const char *text) {
    for (int i = MON; i <= FRI; i++){
        if (strcmp(DAY_NAMES[i], text) == 0){
            return i;
        }
    }
    return -1;
}

void formatTime(int minutes, char *out) {
    int hour = minutes / 60;
    int minute = minutes%60;

    snprintf(out, TIME_TEXT_LENGTH, "%02d:%02d", hour, minute);
}

int parseTime(const char *text) {
    int hour, minute;
    int count = sscanf(text, "%d:%d", &hour, &minute);

    if (count != 2){
        return -1;
    }

    if (hour < 0 || hour > 23){
        return -1;
    }

    if (minute < 0 || minute > 59){
        return -1;
    }

    return hour*60 + minute;
}

/*Checks if a spesific groups capacity is full or not. */
bool isGroupFull(const Group *group) {
    if (group->quota <= group->stuCount){
        return true;
    }
    return false;
}

/* Returns true if the course passes every rule of the filter. */
static bool courseMatchesFilter(const Course *course, const CourseFilter *courseFilter) {
    if (courseFilter->search[0] != '\0'){
        if (strstr(course->code, courseFilter->search) == NULL && strstr(course->name, courseFilter->search) == NULL){
            return false;
        }
    }

    if (courseFilter->courseType != -1){
        if (courseFilter->courseType != (int)course->type){
            return false;
        }
    }

    if (courseFilter->onlyAvailable == true && !courseHasFreePlace(course)){
        return false;
    }
    return true;
}

/* Returns the catalogue courses that match the filter, in catalogue order. */
CourseList filterCatalogue(const Catalogue *catalogue, const CourseFilter *courseFilter) {
    CourseList courseList = {0};

    for (int i = 0; i < catalogue->courseCount; i++){
        if (!(courseMatchesFilter(&catalogue->courses[i], courseFilter))){
            continue;
        }
        courseList.courseNumbers[courseList.courseCount] = i;
        courseList.courseCount++;
    }
    return courseList;
}

/* Compares two courses by the given field.
   Negative: a comes first, 0: equal, positive: b comes first. */
static int compareCourses(const Course *courseA, const Course *courseB, SortField field) {
    if (field == SORT_BY_CODE){
        return strcmp(courseA->code, courseB->code);
    }

    if (field == SORT_BY_NAME){
        return strcmp(courseA->name, courseB->name);
    }

    if (field == SORT_BY_ECTS){
        return courseA->ects - courseB->ects;
    }
    return 0;
}

/* Sorts the course list in ascending order by the chosen field.
   Only the list is reordered, the catalogue does not change. */
void sortCourseList(const Catalogue *catalogue, CourseList *list, SortField field) {
    for (int i = 0; i < list->courseCount-1; i++){
        int smallest = i;

        for (int j = i+1; j < list->courseCount; j++){
            if(compareCourses(&catalogue->courses[list->courseNumbers[j]], &catalogue->courses[list->courseNumbers[smallest]], field) < 0){
                smallest = j;
            } 
        }

        if (smallest != i){
            int temp = list->courseNumbers[i];
            list->courseNumbers[i] = list->courseNumbers[smallest];
            list->courseNumbers[smallest] = temp;
        }
    }
}

/* Returns true if at least one lecture group of the course still has
   free places. Labs are not counted: a course is open if you can
   join one of its lectures. */
bool courseHasFreePlace(const Course *course) {
    for (int i = 0; i < course->groupCount; i++){
        if (course->groups[i].type ==  GROUP_LECTURE && isGroupFull(&course->groups[i]) == false){
            return true;
        }
    }
    return false;

}