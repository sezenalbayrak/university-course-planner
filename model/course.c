#include <stdbool.h>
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