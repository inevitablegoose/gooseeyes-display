#pragma once 

class access_point
{
public:
    bool is_active;
    char *ssid;
    char *password;
};

class UART_bus
{
public:
    bool is_active;
};
namespace io
{
    extern access_point active_ap;
    access_point *init_ap();
}
