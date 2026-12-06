#ifndef CONTROLLER_H
#define CONTROLLER_H

#include "view.h"

bool initApp(AppState *appState);

bool saveAppData(const AppState *appState);

void handleAction(AppState *appState, const Action action, const View *view);

bool runApp(AppState *appState, const View *view);

bool courseHasFreePlace(const Course *course);

#endif