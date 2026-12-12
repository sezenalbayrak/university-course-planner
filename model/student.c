#include "student.h"
#include <string.h>

double calculateGpa(const Student *s) {
    int totalEcts = 0;
    double weightedTotal = 0.0;

    for (int i = 0; i < s->previousCoursesCount; i++) {
        totalEcts += s->previousCourses[i].ects;
        weightedTotal += (s->previousCourses[i].ects)*(s->previousCourses[i].grade);
    }

    if (totalEcts == 0){
        return 0.0;
    }
    return weightedTotal/totalEcts;
}

/* Returns the maximum ECTS the student can register for, based on GPA.
   New students (no completed courses) get the normal limit. */
int getEctsLimit(const Student *s) {
    if (s->previousCoursesCount == 0){
        return ECTS_LIMIT_NORMAL;
    }

    double gpa = calculateGpa(s); /*s zaten bir adres olduğundan ve calculateGpa de adres istediğinden direkt yazılır. */

    if (gpa >= GPA_THRESHOLD_HIGH) {
        return ECTS_LIMIT_HIGH;
    }
    else if (gpa >= GPA_THRESHOLD_NORMAL) {
        return ECTS_LIMIT_NORMAL;
    }
    else {
        return ECTS_LIMIT_LOW;
    }
}

/*Checks if the student has passed the spesific course or not. */
bool hasPassedCourse(const Student *s, const char *courseCode) {
    for (int i = 0; i < s->previousCoursesCount; i++){
        if ((strcmp(s->previousCourses[i].courseCode, courseCode) == 0) && (s->previousCourses[i].grade >= PASSING_GRADE)) {
            return true;
        }
    }
    return false;
}

/*Checks if a student can get the spesific course based on their previously taken courses. */
bool meetsPrerequisites(const Student *s, const Course *course) {
    for (int i = 0; i < course->prereqCount; i++) {
        if (!(hasPassedCourse(s, course->prereq[i]))) {
            return false;
        }
    }
    return true;
}

/*Returns the total amount of registered ects. */
int getRegisteredEcts(const Student *s, const Catalogue *c) {
    int total = 0;

    for (int i = 0; i < s->registrationCount; i++){
        const Course *course = findCourseByCode(c, s->registrations[i].courseCode);
        if (course != NULL){
            total += course->ects;
        }
    }

    return total;
}

/*Checks if the student is already registered in the spesific course or not. */
bool isRegistered(const Student *s, const char *courseCode) {
    for (int i = 0; i < s->registrationCount; i++){
        if (strcmp(s->registrations[i].courseCode, courseCode) == 0){
            return true;
        }
    }
    return false;
}

/* Returns the registered course whose groups conflict with newGroup,
   or NULL if there is no conflict. */
const Course *findConflictingCourse(const Student *s, const Catalogue *c, const Group *newGroup) {
    for (int i = 0; i < s->registrationCount; i++){
        const Course *course = findCourseByCode(c, s->registrations[i].courseCode);
        if (course == NULL) {
            continue;
        }

        int lectureNumber = s->registrations[i].lectureGroup;
        const Group *registeredLectureGroup = &course->groups[lectureNumber];

        if (groupsConflict(newGroup, registeredLectureGroup)) {
            return course;
        }

        int labNumber = s->registrations[i].labGroup;
        if (labNumber != -1){
            const Group *registeredLabGroup = &course->groups[labNumber];

            if (groupsConflict(newGroup, registeredLabGroup)) {
                return course;
            }
        }
    }
    return NULL;
}

/* This function checks every condition to register a class and gets the results to a RegistrationCheck report and returns it. */
RegistrationCheck checkRegistration(const Student *s, const Catalogue *catalogue, const Course *course, int lectureNumber, int labNumber) {
    RegistrationCheck report = {0};
    
    int currentEcts = getRegisteredEcts(s, catalogue);
    int ectsLimit = getEctsLimit(s);
    report.ectsOk = currentEcts + course->ects <= ectsLimit;

    report.notDuplicateOk = !(isRegistered(s, course->code));

    report.prereqOk = meetsPrerequisites(s, course);

    bool lectureOk = isValidGroup(course, lectureNumber, GROUP_LECTURE);
    bool labOk;
    if (courseHasLab(course)){
        labOk = isValidGroup(course, labNumber, GROUP_LAB);
    } else {
        labOk = (labNumber == -1);
    }
    report.groupSelectionOk = (labOk && lectureOk);

    report.quotaOk = true;
    report.noConflictOk = true;
    if (report.groupSelectionOk) {
        const Group *lectureGroup = &course->groups[lectureNumber];
        report.quotaOk = !(isGroupFull(lectureGroup));

        if (labNumber != -1){
            const Group *labGroup = &course->groups[labNumber];
            report.quotaOk = report.quotaOk && !(isGroupFull(labGroup));
        }

        const Course *conflict = findConflictingCourse(s, catalogue, lectureGroup);
        if ((conflict == NULL) && (labNumber != -1)){
            conflict = findConflictingCourse(s, catalogue, &course->groups[labNumber]);
        }
        report.conflictCourse = conflict;
        report.noConflictOk = (conflict == NULL);
    }

    return report;
}

/* Checks if registration is possible based on the report. */
bool canRegister(const RegistrationCheck *report) {
    if (report->ectsOk && report->quotaOk && report->prereqOk && report->notDuplicateOk && report->groupSelectionOk && report->noConflictOk){
        return true;
    }
    return false;
}

bool registerCourse(Student *s, Catalogue *catalogue, const char *code, int lectureNumber, int labNumber) {
    Course *found = findCourseForUpdate(catalogue, code);
    if (found == NULL){
        return false;
    }

    if (s->registrationCount >= MAX_REGISTERED_COURSES){
        return false;
    }

    RegistrationCheck report = checkRegistration(s, catalogue, found, lectureNumber, labNumber);
    if (!(canRegister(&report))){
        return false;
    }

    Registration *newReg = &s->registrations[s->registrationCount];
    strcpy(newReg->courseCode, found->code);
    newReg->lectureGroup = lectureNumber;
    newReg->labGroup = labNumber;
    s->registrationCount++;
    found->groups[lectureNumber].stuCount++;
    if (labNumber != -1){
        found->groups[labNumber].stuCount++;
    }

    return true;
}

/* Dropping a course. */
bool dropCourse(Student *s, Catalogue *catalogue, const char *code) {
    int index = -1;
    for (int i = 0; i < s->registrationCount; i++){
        if (strcmp(s->registrations[i].courseCode, code) == 0){
            index = i;
            break;
        }
    }
    if (index == -1){
        return false;
    }

    Course *course = findCourseForUpdate(catalogue, code);
    if (course != NULL){
        int lectureNumber = s->registrations[index].lectureGroup;
        course->groups[lectureNumber].stuCount--;

        int labNumber = s->registrations[index].labGroup;
        if (labNumber != -1){
            course->groups[labNumber].stuCount--;
        }
    }

    for (int j = index; j < (s->registrationCount)-1; j++){
        s->registrations[j]= s->registrations[j+1];
    }

    s->registrationCount--;

    return true;
}

/* If the current group selection is not suitable, suggests a different group with the same group type. */
int findAlternativeGroup(const Student *s, const Catalogue *catalogue, const Course *course, GroupType groupType, int currentGroupNumber, int otherGroupNumber) {
    for (int i = 0; i < course->groupCount; i++){
        if (course->groups[i].type != groupType){
            continue;
        }

        if (i == currentGroupNumber){
            continue;
        }

        if (isGroupFull(&course->groups[i])){
            continue;
        }

        if (findConflictingCourse(s, catalogue, &course->groups[i]) != NULL){
            continue;
        }

        if ((otherGroupNumber != -1) && (groupsConflict(&course->groups[i], &course->groups[otherGroupNumber]))){
            continue;
        }

        return i;
    }
    return -1;
}

/* Returns the letter grade for a numeric grade on the 4.00 scale
   (4.00 = AA, 3.50 = BA, ... 0.00 = FF). */
const char *gradeToLetter(double grade) {
    if (grade == 4.00){
        return "AA";
    }
    else if (grade >= 3.50){
        return "BA";
    }
    else if (grade >= 3.00){
        return "BB";
    }
    else if (grade >= 2.50){
        return "CB";
    }
    else if (grade >= 2.00){
        return "CC";
    }
    else if (grade >= 1.50){
        return "DC";
    }
    else if (grade >= 1.00){
        return "DD";
    }
    else if (grade >= 0.50){
        return "FD";
    }
    else{
        return "FF";
    }
}