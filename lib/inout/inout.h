namespace io
{
    access_point *init_ap();
}

class access_point
{
    bool is_active;
    char *ssid;
    char *password;
};

class UART_bus
{
    bool is_active;
};
