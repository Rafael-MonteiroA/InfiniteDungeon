#pragma once
namespace dungeon {
struct DashboardAccess {bool ready;char address[16],password[16];};
void dashboardBegin();
void dashboardPoll();
void dashboardStop();
DashboardAccess dashboardAccess();
}
