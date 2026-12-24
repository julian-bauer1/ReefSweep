#pragma once
#include "reef_hal/interfaces.h"
/* The only selection point for motor hardware. Application code is motor-neutral. */
ReefMotor reef_platform_motor(void);
