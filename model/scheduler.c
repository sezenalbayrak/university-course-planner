#include "scheduler.h"

static bool conflictsWithPlaced(const Course *courses[], const Schedule *partial, int placedCount, const Group *candidate) {
    for (int i = 0; i < placedCount; i++){
        int lectureNumber = partial->lectureGroups[i];
        const Group *lectureGroup = &courses[i]->groups[lectureNumber];

        if (groupsConflict(lectureGroup, candidate)){
            return true;
        }

        int labNumber = partial->labGroups[i];
        if (labNumber != -1){
            const Group *labGroup = &courses[i]->groups[labNumber];
            if (groupsConflict(labGroup, candidate) != 0){
                return true;
            }
        }
    }
    return false;
}

static void placeCourse(const Course *courses[], int courseCount, int index, Schedule *current, ScheduleList *result) {
    if (result->scheduleCount >= MAX_SCHEDULES){
        return;
    }

    if (index == courseCount){
        result->schedules[result->scheduleCount] = *current;
        result->scheduleCount++;
        return;
    }

    const Course *course = courses[index];

    bool hasLab = courseHasLab(course);

    for (int lec = 0; lec < course->groupCount; lec++){
        const Group *lectureGroup = &course->groups[lec];
        
        if (lectureGroup->type != GROUP_LECTURE){
            continue;
        }

        if (isGroupFull(lectureGroup)){
            continue;
        }

        if (conflictsWithPlaced(courses, current, index, lectureGroup)){
            continue;
        }

        if (hasLab == false){
            current->lectureGroups[index] = lec;
            current->labGroups[index] = -1;
            placeCourse(courses, courseCount, index + 1, current, result);
            continue;
        }

        for (int lab = 0; lab < course->groupCount; lab++){
            const Group *labGroup = &course->groups[lab];

            if (labGroup->type != GROUP_LAB){
                continue;
            }

            if (isGroupFull(labGroup)){
                continue;
            }

            if (groupsConflict(lectureGroup, labGroup)){
                continue;
            }

            if (conflictsWithPlaced(courses, current, index, labGroup)){
                continue;
            }

            current->lectureGroups[index] = lec;
            current->labGroups[index] = lab;
            placeCourse(courses, courseCount, index + 1, current, result);
        }
    }
}

/* Finds conflict-free timetables for the given courses using backtracking.
   Full groups are skipped. Stops after MAX_SCHEDULES timetables.
   Returns the number of timetables found. */
int generateSchedules(const Course *courses[], int courseCount, ScheduleList *result) {
    result->scheduleCount = 0;

    if (courseCount > MAX_PLAN_COURSES){
        return 0;
    }

    Schedule current = {0};
    placeCourse(courses, courseCount, 0, &current, result);
    return result->scheduleCount;
}

/* Calculates free days, gaps between classes, morning classes and late classes
   for one timetable. Used for display and for the preference score. */
ScheduleStats computeStats(const Schedule *schedule, const Course *courses[], int courseCount, const Preferences *preference) {
    ScheduleStats stats = {0};

    /* Array for every day of a week: */
    int earliestStarts[5];
    int latestEnds[5];
    int totalMinutesInDay[5];
    bool hasClasses[5];

    for (Day day = MON; day <= FRI; day++){
        earliestStarts[day] = 24*60;
        latestEnds[day] = 0;
        totalMinutesInDay[day] = 0;
        hasClasses[day]= false;
    }

    for (int course = 0; course < courseCount; course++){
        int lectureNumber = schedule->lectureGroups[course];
        int labNumber = schedule->labGroups[course];

        int groupNumbers[2] = {lectureNumber, labNumber};

        for (int number = 0; number < 2; number++){
            if (groupNumbers[number] == -1){
                continue;
            }
            const Group *group = &courses[course]->groups[groupNumbers[number]];

            for (int i = 0; i < group->timeSlotCount; i++){
                Day day = group->timeSlots[i].day;
                int start = group->timeSlots[i].startTime;
                int end = group->timeSlots[i].endTime;

                if (start < earliestStarts[day]){
                    earliestStarts[day] = start;
                }

                if (end > latestEnds[day]){
                    latestEnds[day] = end;
                }

                totalMinutesInDay[day] += end - start;
                hasClasses[day] = true;

                if (start < preference->earliestStart){
                    stats.morningClasses++;
                }

                if (end > preference->latestEnd){
                    stats.lateClasses++;
                }
            }
        }
    }

    for (Day day = MON; day <= FRI; day++){
        if (hasClasses[day] == false){
            stats.freeDays++;
        } 
        else{
            stats.gapMinutes += latestEnds[day] - earliestStarts[day] - totalMinutesInDay[day];
        }
    }

    stats.hasFridayClass = hasClasses[FRI];
    return stats;
}

/* Calculates a 0-100 score for a timetable based on the student's preferences.
   Starts from 100 and subtracts a penalty for each unwanted property. */
int scoreSchedule(const ScheduleStats *scheduleStats, const Preferences *preferences) {
    int score = 100;

    if (preferences->avoidMorning){
        score -= scheduleStats->morningClasses * PENALTY_MORNING;
    }

    score -= scheduleStats->lateClasses * PENALTY_LATE;

    if (preferences->minimizeGaps){
        score -= scheduleStats->gapMinutes * PENALTY_GAP_HOUR / 60;
    }

    if (preferences->maximizeFreeDays){
        int fullDays = 5 - scheduleStats->freeDays;
        score -= fullDays * PENALTY_BUSY_DAY;
    }

    if (preferences->keepFridayFree && scheduleStats->hasFridayClass){
        score -= PENALTY_FRIDAY;
    }

    if (score < 0){
        score = 0;
    }

    return score;
}

/* Scores every timetable in the list using the preferences
   and sorts the list from the highest score to the lowest. */
void rankSchedules(const Course *courses[], int courseCount, ScheduleList *scheduleList, const Preferences *preferences) {
    for (int i = 0; i < scheduleList->scheduleCount; i++){
        ScheduleStats stats = computeStats(&scheduleList->schedules[i], courses, courseCount, preferences);
        int score = scoreSchedule(&stats, preferences);
        scheduleList->schedules[i].score = score;
    }

    for (int i = 0; i < scheduleList->scheduleCount-1; i++){
        int best = i;

        for (int j = i+1; j < scheduleList->scheduleCount; j++){
            if (scheduleList->schedules[j].score > scheduleList->schedules[best].score){
                best = j;
            }
        }

        if (best != i){
            Schedule temp = scheduleList->schedules[i];
            scheduleList->schedules[i] = scheduleList->schedules[best];
            scheduleList->schedules[best] = temp;
        }
    }
}