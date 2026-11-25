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