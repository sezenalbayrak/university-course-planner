#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "scheduler.h"
#include "storage.h"
#include "course.h"
#include "student.h"
#include "settings.h"

void check(int testNumber, bool expected, bool actual){
    if (expected == actual) {
        printf("Test %d: expected %d, got %d -> PASS\n", testNumber, expected, actual);
    } else {
        printf("Test %d: expected %d, got %d -> FAIL\n", testNumber, expected, actual);
    }
}

bool almostEqual(double a, double b) {
        double difference = a - b;
        
        return difference < 0.001 && difference > -0.001;
    }

int main(void){
    TimeSlot mon10to12 = { MON, 10*60, 12*60 };
    TimeSlot mon11to13 = { MON, 11*60, 13*60 };
    TimeSlot tue10to12 = { TUE, 10*60, 12*60 };
    TimeSlot mon12to14 = { MON, 12*60, 14*60 };
    TimeSlot mon10to14 = { MON, 10*60, 14*60 };
    TimeSlot mon11to12 = { MON, 11*60, 12*60 };

    check(1, true, timeSlotsOverlap(mon10to12, mon11to13));
    check(2, false, timeSlotsOverlap(mon10to12, tue10to12));
    check(3, false, timeSlotsOverlap(mon10to12, mon12to14));
    check(4, true, timeSlotsOverlap(mon10to14, mon11to12));


    Group groupA = {
        .name = "Group A",
        .type = GROUP_LECTURE,
        .quota = 30,
        .stuCount = 30,
        .timeSlots = {
            { MON, 10*60, 12*60 },
            { WED, 14*60, 16*60 }
        },
        .timeSlotCount = 2
    };

    Group groupB = {
        .name = "Group B",
        .type = GROUP_LECTURE,
        .quota = 30,
        .stuCount = 0,
        .timeSlots = {
            { TUE, 10*60, 12*60 },
            { WED, 15*60, 17*60 }
        },
        .timeSlotCount = 2
    };

    Group groupC = {
        .name = "Group C",
        .type = GROUP_LECTURE,
        .quota = 30,
        .stuCount = 0,
        .timeSlots = {
            { TUE, 10*60, 12*60 },
            { THU, 14*60, 16*60 }
        },
        .timeSlotCount = 2
    };    

    check(5, true, groupsConflict(&groupA, &groupB));
    check(6, false, groupsConflict(&groupA, &groupC));

    Student studentWithHistory = {
        .id = 1,
        .name = "Sezen Albayrak",
        .department = "Electronics Engineering",
        .semester = "Fall 2026",
        .previousCourses = {
            { "MATH101", "Calculus 1", 6, 3.5},
            { "PHYS101", "Physics 1", 5, 3.0},
            { "CSE101", "Programming", 6, 4.0},
            { "ECE101", "Circuit Theory", 5, 2.5}
        },
        .previousCoursesCount = 4
    };

    Student newStudent = {
        .id = 2,
        .name = "Rubin Ekin Er",
        .department = "Civil Engineering",
        .semester = "Fall 2026",
        .previousCoursesCount = 0
    };

    Student oneCourseStudent = {
        .previousCourses = {
            { "MATH101", "Calculus 1", 6, 0.0},
        },
        .previousCoursesCount = 1
    };

    check(7, true, almostEqual(calculateGpa(&studentWithHistory), 72.5/22.0));
    check(8, true, almostEqual(calculateGpa(&newStudent), 0.0));

    check(9, true, almostEqual(getEctsLimit(&studentWithHistory), 35));
    check(10, true, almostEqual(getEctsLimit(&newStudent), 30));

    check(11, true, almostEqual(getEctsLimit(&oneCourseStudent), 25)); /*we change the oneCourseStudent's gpa every time to test it*/

    check(12, true, hasPassedCourse(&studentWithHistory, "ECE101"));
    check(13, false, hasPassedCourse(&studentWithHistory, "ECE201"));

    check(14, false, hasPassedCourse(&oneCourseStudent, "MATH101"));

    Course noPrereqCourse = {
        .code = "MATH101",
        .prereqCount = 0
    };

    check(15, true, meetsPrerequisites(&newStudent, &noPrereqCourse));

    Course onePrereqCourse = {
        .prereq = {
            {"ECE101"}
        },
        .prereqCount = 1
    };

    check(16, true, meetsPrerequisites(&studentWithHistory, &onePrereqCourse));
    check(17, false, meetsPrerequisites(&newStudent, &onePrereqCourse));

    Course twoPrereqCourse = {
        .code = "ROB301",
        .prereq = {
            {"ECE101"},
            {"ECE201"}
        },
        .prereqCount = 2
    };

    check(18, false, meetsPrerequisites(&studentWithHistory, &twoPrereqCourse));


    Catalogue testCatalogue = {
        .courses = {
            { .code = "MATH101", .name = "Calculus 1", .ects =  6},
            {
                .code = "ECE201",
                .name = "Digital Systems",
                .ects = 5,
                .groups = {
                    { "L1", GROUP_LECTURE, 30, 0, {{ MON, 10*60, 12*60 }}, 1},
                    { "Lab A", GROUP_LAB, 20, 0, {{ WED, 14*60, 16*60 }}, 1}    
                },
                .groupCount = 2
            },
            {
                .code = "CSE101",
                .name = "Algorithms",
                .ects = 4,
                .groups = {
                    { "L1", GROUP_LECTURE, 30, 0, {{ TUE, 10*60, 12*60 }}, 1}
                },
                .groupCount = 1
            }
        },
        .courseCount = 3
    };

    const Course *found = findCourseByCode(&testCatalogue, "ECE201");
    check(19, true, found != NULL && strcmp(found->code, "ECE201") == 0);

    const Course *found2 = findCourseByCode(&testCatalogue, "XYZ999");
    check(20, true, found2 == NULL);

    Student registeredStudent = {
        .registrations = {
            { "ECE201", 0, 1 },
            { "CSE101", 0, -1 }
        },
        .registrationCount = 2
    };

    Student ghostStudent = {
        .registrations = {
            { "ECE201", 0, 0 },
            { "XYZ999", 0, -1 }
        },
        .registrationCount = 2
    };

    check(21, true, getRegisteredEcts(&registeredStudent, &testCatalogue) == 9);
    check(22, true, getRegisteredEcts(&newStudent, &testCatalogue) == 0);
    check(23, true, getRegisteredEcts(&ghostStudent, &testCatalogue) == 5);

    check(24, true, isRegistered(&registeredStudent, "ECE201"));
    check(25, false, isRegistered(&registeredStudent, "MATH101"));
    check(26, false, isRegistered(&newStudent, "ECE201"));
    check(27, true, isGroupFull(&groupA));

    Group newMonGroup = {
        .timeSlots = {
            { MON, 11*60, 13*60 }
        },
        .timeSlotCount = 1
    };

    Group newTueGroup = {
        .timeSlots = {
            { TUE, 11*60, 13*60 }
        },
        .timeSlotCount = 1
    };

    Group newWedGroup = {
        .timeSlots = {
            { WED, 15*60, 17*60 }
        },
        .timeSlotCount = 1
    };

    Group newFriGroup = {
        .timeSlots = {
            { FRI, 10*60, 12*60 }
        },
        .timeSlotCount = 1
    };

    const Course *found3 = findConflictingCourse(&registeredStudent, &testCatalogue, &newMonGroup);
    check(28, true, (found3 != NULL) && strcmp(found3->code, "ECE201") == 0);

    const Course *found4 = findConflictingCourse(&registeredStudent, &testCatalogue, &newWedGroup);
    check(29, true, (found4 != NULL) && strcmp(found4->code, "ECE201") == 0);

    const Course *found5 = findConflictingCourse(&registeredStudent, &testCatalogue, &newTueGroup);
    check(30, true, (found5 != NULL) && strcmp(found5->code, "CSE101") == 0);

    const Course *found6 = findConflictingCourse(&registeredStudent, &testCatalogue, &newFriGroup);
    check(31, true, found6 == NULL);

    const Course *found7 = findConflictingCourse(&newStudent, &testCatalogue, &newMonGroup);
    check(32, true, found7 == NULL);

    Course robotics = {
        .code = "ROB301",
        .name = "Robotics",
        .ects = 6,
        .prereq = { {"ECE101"} },
        .prereqCount = 1,
        .groups = {
            {
                .name = "L1",
                .type = GROUP_LECTURE,
                .quota = 30,
                .stuCount = 0,
                .timeSlots = {
                    { THU, 10*60, 12*60 }
                },
                .timeSlotCount = 1
            },
            {
                .name = "L2",
                .type = GROUP_LECTURE,
                .quota = 30,
                .stuCount = 0,
                .timeSlots = {
                    { MON, 11*60, 13*60 }
                },
                .timeSlotCount = 1
            },
            {
                .name = "Lab A",
                .type = GROUP_LAB,
                .quota = 20,
                .stuCount = 20,
                .timeSlots = {
                    { FRI, 10*60, 12*60 }
                },
                .timeSlotCount = 1
            },
            {
                .name = "Lab B",
                .type = GROUP_LAB,
                .quota = 20,
                .stuCount = 0,
                .timeSlots = {
                    { FRI, 14*60, 16*60 }
                },
                .timeSlotCount = 1
            }
        },
        .groupCount = 4
    };

    RegistrationCheck report1 = checkRegistration(&studentWithHistory, &testCatalogue, &robotics, 0, 3);
    check(33, true, canRegister(&report1));

    RegistrationCheck report2 = checkRegistration(&studentWithHistory, &testCatalogue, &robotics, 0, -1);
    check(34, false, report2.groupSelectionOk);

    RegistrationCheck report3 = checkRegistration(&studentWithHistory, &testCatalogue, &robotics, 2, 3);
    check(35, false, report3.groupSelectionOk);

    RegistrationCheck report4 = checkRegistration(&studentWithHistory, &testCatalogue, &robotics, 0, 2);
    check(36, false, report4.quotaOk);

    RegistrationCheck report5 = checkRegistration(&newStudent, &testCatalogue, &robotics, 0, 3);
    check(37, false, report5.prereqOk);

    RegistrationCheck report6 = checkRegistration(&registeredStudent, &testCatalogue, &robotics, 1, 3);
    check(38, false, report6.noConflictOk);

    RegistrationCheck report7 = checkRegistration(&registeredStudent, &testCatalogue, &robotics, 1, 3);
    check(39, true, (report7.conflictCourse != NULL) && (strcmp(report7.conflictCourse->code, "ECE201")) == 0);

    const Course *ece201 = findCourseByCode(&testCatalogue, "ECE201");
    RegistrationCheck report8 = checkRegistration(&registeredStudent, &testCatalogue, ece201, 0, 1);
    check(40, false, report8.notDuplicateOk);

    robotics.ects = 25;
    RegistrationCheck report9 = checkRegistration(&registeredStudent, &testCatalogue, &robotics, 0, 3);
    check(41, false, report9.ectsOk);

    robotics.ects = 6;


    Student enrollStudent = studentWithHistory; /* We are going to change the actual values, therefore we are copying the existing ones so that the other test do not get effected. */
    Catalogue enrollCatalogue = testCatalogue;

    check(42, true, registerCourse(&enrollStudent, &enrollCatalogue, "CSE101", 0, -1));
    check(43, true, enrollStudent.registrationCount == 1);
    check(44, true, strcmp(enrollStudent.registrations[0].courseCode, "CSE101") == 0);

    const Course *enrolledCse101 = findCourseByCode(&enrollCatalogue, "CSE101");
    check(45, true, enrolledCse101->groups[0].stuCount == 1);

    check(46, false, registerCourse(&enrollStudent, &enrollCatalogue, "CSE101", 0, -1)); /* We are trying to register twice, which should fail. */
    check(47, true, enrollStudent.registrationCount == 1);
    check(48, false, registerCourse(&enrollStudent, &enrollCatalogue, "XYZ999", 0, -1)); 
    check(49, true, registerCourse(&enrollStudent, &enrollCatalogue, "ECE201", 0, 1));

    const Course *enrolledEce201 = findCourseByCode(&enrollCatalogue, "ECE201");
    check(50, true, enrolledEce201->groups[1].stuCount == 1);

    check(51, true, dropCourse(&enrollStudent, &enrollCatalogue, "CSE101"));
    check(52, true, enrollStudent.registrationCount == 1);
    check(53, true, strcmp(enrollStudent.registrations[0].courseCode, "ECE201") == 0);
    check(54, true, enrolledCse101->groups[0].stuCount == 0);
    check(55, false, dropCourse(&enrollStudent, &enrollCatalogue, "CSE101"));
    check(56, true, dropCourse(&enrollStudent, &enrollCatalogue, "ECE201"));
    check(57, true, enrolledEce201->groups[1].stuCount == 0);
    check(58, true, enrollStudent.registrationCount == 0);

    check(59, true, findAlternativeGroup(&registeredStudent, &testCatalogue, &robotics, GROUP_LECTURE, 1, 3) == 0);
    check(60, true, findAlternativeGroup(&registeredStudent, &testCatalogue, &robotics, GROUP_LAB, 2, 0) == 3);
    check(61, true, findAlternativeGroup(&registeredStudent, &testCatalogue, &robotics, GROUP_LECTURE, 0, -1) == -1);

    Course altCourse = {
        .code = "ALT101",
        .groups = {
            {
                .name = "L1",
                .type = GROUP_LECTURE,
                .quota = 30,
                .stuCount = 0,
                .timeSlots = { { MON, 8*60, 10*60 } },
                .timeSlotCount = 1
            },
            {
                .name = "Lab A",
                .type = GROUP_LAB,
                .quota = 20,
                .stuCount = 0,
                .timeSlots = { { MON, 9*60, 11*60 } },
                .timeSlotCount = 1
            },
            {
                .name = "Lab B",
                .type = GROUP_LAB,
                .quota = 20,
                .stuCount = 0,
                .timeSlots = { { THU, 8*60, 10*60 } },
                .timeSlotCount = 1
            },
        },
        .groupCount = 3
    };
    check(62, true, findAlternativeGroup(&newStudent, &testCatalogue, &altCourse, GROUP_LAB, -1, 0) == 2);

    Catalogue adminCatalogue = testCatalogue;

    check(63, true, addCourse(&adminCatalogue, &robotics));
    check(64, true, adminCatalogue.courseCount == 4);
    check(65, true, findCourseByCode(&adminCatalogue, "ROB301") != NULL);
    check(66, false, addCourse(&adminCatalogue, &robotics));
    check(67, true, removeCourse(&adminCatalogue, "ECE201"));
    check(68, true, adminCatalogue.courseCount == 3);
    check(69, true, findCourseByCode(&adminCatalogue, "ECE201") == NULL);
    check(70, true, strcmp(adminCatalogue.courses[1].code, "CSE101") == 0);
    check(71, false, removeCourse(&adminCatalogue, "XYZ999"));

    Course adminCourse = altCourse;
    Course busyCourse = robotics;

    check(72, true, addGroup(&adminCourse, &newFriGroup));
    check(73, true, adminCourse.groupCount == 4);
    check(74, true, setGroupQuota(&adminCourse, 0, 50));
    check(75, true, adminCourse.groups[0].quota == 50);
    check(76, false, setGroupQuota(&adminCourse, 9, 50));
    check(77, false, setGroupQuota(&adminCourse, 0, -5));
    check(78, true, removeGroup(&adminCourse, 1));
    check(79, true, adminCourse.groupCount == 3);
    check(80, true, strcmp(adminCourse.groups[1].name, "Lab B") == 0);
    check(81, true, removeGroup(&busyCourse, 3)); /* Groups with students can be removed (single-student model) */
    check(82, false, removeGroup(&adminCourse, 7));

    Course prereqCourse = twoPrereqCourse;

    check(83, true, addPrerequisite(&prereqCourse, "MATH101"));
    check(84, true, prereqCourse.prereqCount == 3);
    check(85, false, addPrerequisite(&prereqCourse, "PHY101"));
    check(86, true, removePrerequisite(&prereqCourse, "ECE101"));
    check(87, true, prereqCourse.prereqCount == 2);
    check(88, true, strcmp(prereqCourse.prereq[0], "ECE201") == 0);
    check(89, false, addPrerequisite(&prereqCourse, "ECE201"));
    check(90, false, addPrerequisite(&prereqCourse, "ROB301"));
    check(91, false, removePrerequisite(&prereqCourse, "XYZ999"));

    check(92, true, strcmp(dayToString(WED), "WED") == 0);
    check(93, true, dayFromString("THU") == THU);
    check(94, true, dayFromString("ABC") == -1);

    char timeText[TIME_TEXT_LENGTH];
    formatTime(8*60, timeText);

    check(95, true, strcmp(timeText, "08:00") == 0);

    formatTime(14*60 + 30, timeText);

    check(96, true, strcmp(timeText, "14:30") == 0);
    check(97, true, parseTime("10:15") == 615);
    check(98, true, parseTime("25:00") == -1);
    check(99, true, parseTime("abc") == -1);

    check(100, true, saveCatalogue(&testCatalogue, "tests/out_catalogue.txt"));

    check(101, true, saveStudent(&studentWithHistory, "tests/out_student.txt"));

    Catalogue loadedCatalogue;

    check(102, true, loadCatalogue(&loadedCatalogue, "tests/out_catalogue.txt"));
    check(103, true, loadedCatalogue.courseCount == 3);

    const Course *loadedEce201 = findCourseByCode(&loadedCatalogue, "ECE201");

    check(104, true, (loadedEce201 != NULL) && (loadedEce201->groupCount == 2));
    check(105, true, (loadedEce201 != NULL) && (loadedEce201->groups[1].timeSlots[0].day == WED) && (loadedEce201->groups[1].timeSlots[0].startTime == 14*60));

    const Course *loadedCse101 = findCourseByCode(&loadedCatalogue, "CSE101");

    check(106, true, (loadedCse101 != NULL) && (loadedCse101->groups[0].quota == 30));
    check(107, false, loadCatalogue(&loadedCatalogue, "tests/no_such_file.txt"));

    check(108, true, saveCatalogue(&adminCatalogue, "tests/out_admin.txt"));

    Catalogue loadedAdmin;

    check(109, true, loadCatalogue(&loadedAdmin, "tests/out_admin.txt"));

    const Course *foundCourse = findCourseByCode(&loadedAdmin, "ROB301");

    check(110, true, (foundCourse != NULL) && (foundCourse->prereqCount == 1) && (strcmp(foundCourse->prereq[0], "ECE101") == 0));

    Student loadedStudent; 

    check(111, true, loadStudent(&loadedStudent, "tests/out_student.txt"));
    check(112, true, loadedStudent.previousCoursesCount == 4);
    check(113, true, strcmp(loadedStudent.name, studentWithHistory.name) == 0);
    check(114, true, almostEqual(calculateGpa(&loadedStudent), 72.5/22.0));

    Student loadedRegistered;

    check(115, true, saveStudent(&registeredStudent, "tests/out_registered.txt"));
    check(116, true, loadStudent(&loadedRegistered, "tests/out_registered.txt"));
    check(117, true, (loadedRegistered.registrationCount == 2) && (loadedRegistered.registrations[0].labGroup == 1) && (loadedRegistered.registrations[1].labGroup == -1));
    check(118, false, loadStudent(&loadedRegistered, "tests/no_such_file.txt"));

    Course schA = {
        .code = "SCH1",
        .groups = {
            { "L1", GROUP_LECTURE, 30, 0, {{ MON, 8*60, 10*60 }}, 1},
            { "L2", GROUP_LECTURE, 30, 0, {{ TUE, 10*60, 12*60 }}, 1}
        },
        .groupCount = 2
    };

    Course schB = {
        .code = "SCH2",
        .groups = {
            { "L1", GROUP_LECTURE, 30, 0, {{ MON, 8*60, 10*60 }}, 1},
            { "L2", GROUP_LECTURE, 30, 0, {{ WED, 12*60, 14*60 }}, 1},
            { "L3", GROUP_LECTURE, 30, 0, {{ THU, 14*60, 16*60 }}, 1}
        },
        .groupCount = 3
    };

    Course schC = {
        .code = "SCH3",
        .groups = {
            { "L1", GROUP_LECTURE, 30, 0, {{ FRI, 8*60, 10*60 }}, 1},
            { "Lab A", GROUP_LAB, 20, 0, {{ FRI, 9*60, 11*60 }}, 1},
            { "Lab B", GROUP_LAB, 20, 0, {{ FRI, 12*60, 14*60 }}, 1}
        },
        .groupCount = 3
    };

    ScheduleList list;
    const Course *plan1[] = {&schA, &schB};

    check(119, true, generateSchedules(plan1, 2, &list) == 5);
    check(120, true, list.schedules[0].lectureGroups[0] == 0 && list.schedules[0].lectureGroups[1] == 1);

    const Course *plan2[] = {&schC};

    check(121, true, generateSchedules(plan2, 1, &list) == 1 && list.schedules[0].lectureGroups[0] == 0 && list.schedules[0].labGroups[0] == 2);

    Course schCFull = schC;
    schCFull.groups[2].stuCount = 20;
    const Course *plan3[] = {&schCFull};

    check(122, true, generateSchedules(plan3, 1,&list) == 0);

    const Course *plan4[] = {&schA, &schC};

    check(123, true, generateSchedules(plan4, 2, &list) == 2 && list.schedules[0].labGroups[0] == -1 && list.schedules[0].labGroups[1] == 2);

    Course statsCourseA = {
        .name = "Digital",
        .groups = {
            {
                .type = GROUP_LECTURE,
                .timeSlots = {{ MON, 8*60, 10*60 }},
                .timeSlotCount = 1
            },
            {
                .type = GROUP_LAB,
                .timeSlots = {{ MON, 12*60, 14*60 }},
                .timeSlotCount = 1
            }
        },
        .groupCount = 2
    };

    Course statsCourseB = {
        .name = "Algorithms",
        .groups = {
            {
                .type = GROUP_LECTURE,
                .timeSlots = {{ TUE, 10*60, 12*60 }},
                .timeSlotCount = 1
            }
        },
        .groupCount = 1
    };

    const Course *planStats[] = {&statsCourseA, &statsCourseB};

    Schedule scheduleStats = {
        .lectureGroups = {0, 0},
        .labGroups = {1, -1}
    };

    Preferences preferenceStats = {
        .earliestStart = 10*60,
        .latestEnd = 18*60
    };

    ScheduleStats testScheduleStats = computeStats(&scheduleStats, planStats, 2, &preferenceStats);

    check(124, true, testScheduleStats.freeDays == 3);
    check(125, true, testScheduleStats.gapMinutes == 120);
    check(126, true, testScheduleStats.morningClasses == 1);
    check(127, true, testScheduleStats.lateClasses == 0);
    check(128, true, testScheduleStats.hasFridayClass == false);

    Preferences allPrefs = {true, true, true, true, 10*60, 18*60};
    Preferences noPrefs = {false, false, false, false, 10*60, 18*60};

    check(129, true, scoreSchedule(&testScheduleStats, &allPrefs) == 83);
    check(130, true, scoreSchedule(&testScheduleStats, &noPrefs) == 100);

    ScheduleStats stats2 = testScheduleStats;
    stats2.hasFridayClass = true;

    check(131, true, scoreSchedule(&stats2, &allPrefs) == 63);

    ScheduleStats badStats = {.morningClasses = 30};

    check(132, true, scoreSchedule(&badStats, &allPrefs) == 0);

    generateSchedules(plan1, 2, &list);
    rankSchedules(plan1, 2, &list, &allPrefs);

    check(133, true, list.schedules[0].score == 92);
    check(134, true, list.schedules[1].score == 92);
    check(135, true, list.schedules[4].score == 87);

    Catalogue listCatalogue = {
        .courses = {
            {
                .code = "ECE201",
                .name = "Digital Systems",
                .ects = 6,
                .type = COURSE_MANDATORY,
                .groups = {
                    { .name = "L1", .type = GROUP_LECTURE, .quota = 30, .stuCount = 30 }
                },
                .groupCount = 1
            },
            {
                .code = "CSE101",
                .name = "Algorithms",
                .ects = 4,
                .type = COURSE_ELECTIVE,
                .groups = {
                    { .name = "L1", .type = GROUP_LECTURE, .quota = 30, .stuCount = 10 }
                },
                .groupCount = 1
            },
            {
                .code = "MATH101",
                .name = "Calculus 1",
                .ects = 5,
                .type = COURSE_MANDATORY,
                .groups = {
                    { .name = "L1", .type = GROUP_LECTURE, .quota = 30, .stuCount = 0 }
                },
                .groupCount = 1
            },
            {
                .code = "CSE202",
                .name = "Human Computer Interaction",
                .ects = 3,
                .type = COURSE_ELECTIVE,
                .groups = {
                    { .name = "L1", .type = GROUP_LECTURE, .quota = 30, .stuCount = 30 },
                    { .name = "Lab A", .type = GROUP_LAB, .quota = 20, .stuCount = 0 }
                },
                .groupCount = 2
            }
        },
        .courseCount = 4
    };

    CourseFilter noFilter = {
        .search = "",
        .courseType = -1,
        .onlyAvailable = false
    };

    CourseList allCourses = filterCatalogue(&listCatalogue, &noFilter);

    check(136, true, allCourses.courseCount == 4);

    CourseFilter cseFilter = {
        .search = "CSE",
        .courseType = -1,
        .onlyAvailable = false
    };

    CourseList cseCourses = filterCatalogue(&listCatalogue, &cseFilter);

    check(137, true, cseCourses.courseCount == 2 && cseCourses.courseNumbers[0] == 1 && cseCourses.courseNumbers[1] == 3);

    CourseFilter systemsFilter = {
        .search = "Systems",
        .courseType = -1,
        .onlyAvailable = false
    };

    CourseList systemsCourses = filterCatalogue(&listCatalogue, &systemsFilter);

    check(138, true, systemsCourses.courseCount == 1);

    CourseFilter electiveFilter = {
        .search = "",
        .courseType = COURSE_ELECTIVE,
        .onlyAvailable = false
    };

    CourseList electiveCourses = filterCatalogue(&listCatalogue, &electiveFilter);

    check(139, true, electiveCourses.courseCount == 2);

    CourseFilter availableFilter = {
        .search = "",
        .courseType = -1,
        .onlyAvailable = true
    };

    CourseList availableCourses = filterCatalogue(&listCatalogue, &availableFilter);

    check(140, true, availableCourses.courseCount == 2);

    CourseFilter combinedFilter = {
        .search = "",
        .courseType = COURSE_ELECTIVE,
        .onlyAvailable = true
    };

    CourseList combinedFilteredCourses = filterCatalogue(&listCatalogue, &combinedFilter);

    check(141, true, combinedFilteredCourses.courseCount == 1);

    CourseList ectsCourseList = allCourses;

    sortCourseList(&listCatalogue, &ectsCourseList, SORT_BY_ECTS);

    check(142, true, ectsCourseList.courseNumbers[0] == 3 && ectsCourseList.courseNumbers[1] == 1 && ectsCourseList.courseNumbers[2] == 2 && ectsCourseList.courseNumbers[3] == 0);

    CourseList codeCourseList = allCourses;

    sortCourseList(&listCatalogue, &codeCourseList, SORT_BY_CODE);

    check(143, true, codeCourseList.courseNumbers[0] == 1 && codeCourseList.courseNumbers[1] == 3 && codeCourseList.courseNumbers[2] == 0 && codeCourseList.courseNumbers[3] == 2);

    CourseList nameCourseList = allCourses;

    sortCourseList(&listCatalogue, &nameCourseList, SORT_BY_NAME);

    check(144, true, nameCourseList.courseNumbers[0] == 1 && nameCourseList.courseNumbers[1] == 2 && nameCourseList.courseNumbers[2] == 0 && nameCourseList.courseNumbers[3] == 3);

    Settings defaultSet = defaultSettings();

    check(145, true, defaultSet.colorsEnabled == true && defaultSet.showAsciiArt == true && defaultSet.defaultSort == SORT_BY_CODE && defaultSet.confirmDrop == true && defaultSet.autoSave == true);

    Settings saved = defaultSettings();

    saved.colorsEnabled = false;
    saved.showAsciiArt = false;
    saved.defaultSort =  SORT_BY_ECTS;
    saved.confirmDrop = false;
    saved.autoSave = false;

    bool isSaved = saveSettings(&saved, "tests/out_settings.txt");

    Settings loaded;

    bool isLoaded = loadSettings(&loaded, "tests/out_settings.txt");

    check(146, true, isLoaded == true && isSaved == true && loaded.colorsEnabled == saved.colorsEnabled && loaded.showAsciiArt == saved.showAsciiArt && loaded.defaultSort == saved.defaultSort && loaded.confirmDrop == saved.confirmDrop && loaded.autoSave == saved.autoSave);

    Settings reverseSet = saved;

    bool isReverse = loadSettings(&reverseSet, "tests/no_such_file.txt");

    check(147, true, isReverse == false && defaultSet.colorsEnabled == reverseSet.colorsEnabled && defaultSet.showAsciiArt == reverseSet.showAsciiArt && defaultSet.defaultSort == reverseSet.defaultSort && defaultSet.confirmDrop == reverseSet.confirmDrop && defaultSet.autoSave == reverseSet.autoSave);

    Catalogue demoCatalogue;
    bool isDemoCatalogueLoaded = loadCatalogue(&demoCatalogue, "data/catalogue.txt");

    check(148, true, isDemoCatalogueLoaded && demoCatalogue.courseCount == 9);

    /* 149: the demo student file loads with 13 past courses, 2 registrations
       and a GPA of 182 / 80 = 2.275 */
    Student demoStudent;
    bool isDemoStudentLoaded = loadStudent(&demoStudent, "data/student.txt");

    check(149, true, isDemoStudentLoaded && demoStudent.previousCoursesCount == 13 && demoStudent.registrationCount == 2 && almostEqual(calculateGpa(&demoStudent), 182.0 / 80.0));

    check(150, true, strcmp(gradeToLetter(4.0), "AA") == 0 && strcmp(gradeToLetter(3.5), "BA") == 0 && strcmp(gradeToLetter(2.75), "CB") == 0 && strcmp(gradeToLetter(0.0), "FF") == 0);

    return 0;
}