#include <WiFi.h>
#include "inout.h"

class access_point
{
    bool is_active;
    char *ssid;
    char *password;
};
