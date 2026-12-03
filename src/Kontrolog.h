// Kontrolog BSP: include the header of your board instead of this one.
//   #include <KontrologMini.h>     Kontrolog Mini
//   #include <KontrologMax.h>      Kontrolog MAX
// PlatformIO projects may pass -D KONTROLOG_MINI or -D KONTROLOG_MAX and include <Kontrolog.h>.
#ifndef Kontrolog_h
#define Kontrolog_h

#include "kontrolog/board.h"
#include "kontrolog/sensors.h"
#include "kontrolog/command.h"
#include "kontrolog/modbus_rtu.h"
#include "kontrolog/com_module.h"

#endif
