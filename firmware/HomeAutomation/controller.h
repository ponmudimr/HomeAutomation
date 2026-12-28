#pragma once
void controllerStart(bool voiceOk);  // creates the event queue and the controller task (core 1)
void controllerCreateQueue();        // call before any task can post events
