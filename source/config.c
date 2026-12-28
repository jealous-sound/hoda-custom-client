#define CAMPAIGN_MAX_MAPS 16
#define CAMPAIGN_MAX_NODES 12

#define NEXUS_MAX_EVENTS 40
#define NEXUS_MAX_DIFFICULTIES 6
#define NEXUS_MAX_NODES 8
#define NEXUS_KEY_COUNT 4
#define NEXUS_KEY_FIRST_ID 2001
#define NEXUS_KEY_MAX 99
#define NEXUS_SECONDS_PER_DAY 86400LL

#define GAUNTLET_MAX_MAPS 5
#define GAUNTLET_MAX_NODES 40
#define GAUNTLET_ID_CAPACITY 32
#define NEXUS_GAUNTLET_EVENT NEXUS_MAX_EVENTS
#define NEXUS_EVENT_CAPACITY (NEXUS_MAX_EVENTS + 1)
#define NEXUS_MAP_NODE_CAPACITY GAUNTLET_MAX_NODES

#define PLAYER_MAX_SQUADS 12
#define PLAYER_SQUADS_EVERY_CLIENT_READS 4

typedef struct {
    const int game_width;
    const int game_height;
} Config;

static const Config config = {.game_width = 1280, .game_height = 720};
