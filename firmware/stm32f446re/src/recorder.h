#pragma once

#include "adxl345.h"

/*
 * Print every reading as ms,x,y,z until something goes wrong. The sensor must
 * have been started; start it again after this returns.
 */
void recorder_run(adxl345 *sensor);
