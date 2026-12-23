#include "board.h"

static PanelDesc panel = {"some_round_240", 240, 240, true};
static const BoardInfo qualia = {"Qualia"};  // example pins
const BoardInfo &board::info = qualia;

Arduino_GFX *init_display(){

}
