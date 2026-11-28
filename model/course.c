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