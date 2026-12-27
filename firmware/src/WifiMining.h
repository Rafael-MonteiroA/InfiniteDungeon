#pragma once
namespace dungeon {
struct WifiDisplay {
 bool setup, connected;
 char network[40], password[16], address[16], message[48];
};
bool wifiDefaultMode();
void wifiRememberMode(bool wifi);
void wifiBegin();
void wifiButtonPoll();
WifiDisplay wifiDisplay();
}
