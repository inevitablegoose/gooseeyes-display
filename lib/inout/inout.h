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
    access_point *init_ap();
}
