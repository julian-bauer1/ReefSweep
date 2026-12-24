#pragma once
#include "reef_app/controller.h"

/* Local network service, only ESP8266 has a usable implementation today. */
void reef_network_begin(ReefController *controller);
void reef_network_loop(void);
const char *reef_network_hostname(void);
void reef_network_print_status(void);
bool reef_network_ap_active(void);

/* Authorize one RSA-signed local OTA upload via USB serial for 5 minutes. */
void reef_network_authorize_ota(void);

/* Evaluate local wall time and hand off any eligible profile before motor tick. */
void reef_network_profile_tick(void);
