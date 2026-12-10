#ifndef SIMULATION_H
#define SIMULATION_H

#include <global.h>

extern volatile unsigned int sim_adc;

void TaskSimulation(void *pvParameter);

#endif
