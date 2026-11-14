#include "mission2_data.h"

const Agent original_agents[] = {
    {5858, "DOOFENSHMIRTZ", "INVENTOR", 1, 1},
    {745, "EVIL_MORTY", "STRATEGIST", 5, 1},
    {3845, "PLANKTON", "CYBER_OPERATOR", 3, 1},
    {5310, "GRETA_THUNBERG", "MARITIME_SUPPORT", 1, 0},
    {6146, "MRS_NORA_BEADY", "CAMPUS_SURVEILLANCE", 1, 0},
    {969, "BOMBARDIRO_CROCODILO", "IRANIAN_AIR_SUPPORT", 4, 0},
    {7917, "SECURITY_OFFICER", "SECURITY", 5, 1},
    {6022, "TECH_SUPPORT", "TECHNICAL_SUPPORT", 4, 1},
    {8393, "LOGISTICS_STAFF", "LOGISTICS", 2, 1},
    {4776, "MAINTENANCE_STAFF", "MAINTENANCE", 3, 1}
};
const size_t original_agent_count =
    sizeof original_agents / sizeof original_agents[0];

const AgentPatch verified_patches[] = {
    {5858, 4, 1},
    {5310, 1, 1},
    {6146, 2, 1},
    {969, 4, 1}
};
const size_t verified_patch_count =
    sizeof verified_patches / sizeof verified_patches[0];

const AccessEvent access_events[] = {
    {5310, PORT_8080, 5, 0, -1, -1},
    {67, CONTROL_SYSTEM, 5, 1, 5, 17},
    {5858, CONTROL_SYSTEM, 4, 1, 3, 12},
    {6146, BGU_CAMERAS, 3, 0, -1, -1},
    {5310, PORT_8080, 5, 0, -1, -1},
    {5310, PORT_8080, 5, 0, -1, -1},
    {5310, PORT_8080, 5, 0, -1, -1},
    {5310, PORT_8080, 5, 0, -1, -1},
    {5310, PORT_8080, 5, 0, -1, -1},
    {67, EVIL_MORTY_PRIVATE_COMMS, 5, 1, 2, 19},
    {745, EVIL_MORTY_PRIVATE_COMMS, 5, 1, -1, -1},
    {67, SERVER_BACKUP, 4, 1, 7, 3},
    {67, CONTROL_SYSTEM, 4, 1, 1, 3},
    {67, BGU_CAMERAS, 3, 1, 3, 2},
    {5310, PORT_8080, 5, 0, -1, -1},
    {3845, CONTROL_SYSTEM, 2, 0, 5, 7},
    {67, EVIL_MORTY_PRIVATE_COMMS, 3, 1, 6, 15},
    {90001, PORT_8080, 1, 0, 1, 4},
    {67, BGU_CAMERAS, 3, 1, 0, 2},
    {969, AIR_SUPPORT, 4, 1, -1, -1},
    {67, AIR_SUPPORT, 4, 1, 4, 15}
};
const size_t access_event_count =
    sizeof access_events / sizeof access_events[0];
