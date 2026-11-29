#include <stdbool.h>
#include <string.h>
#include "course.h"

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
