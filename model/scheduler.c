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