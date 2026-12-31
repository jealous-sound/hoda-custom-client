#define NEWS_CLAIMS_PATH "data/news_claims.json"
#define NEWS_CLAIMS_VERSION 1
#define NEWS_CLAIM_ID_CAPACITY 40
#define PLAYER_NEWS_CLAIM_CAPACITY 64

typedef struct {
    char claimed[PLAYER_NEWS_CLAIM_CAPACITY][NEWS_CLAIM_ID_CAPACITY];
    int claimed_count;
} PlayerNewsClaims;

bool NewsClaimsHave(const PlayerNewsClaims *claims, const char *id) {
    for (int i = 0; i < claims->claimed_count; i++)
        if (!strcmp(claims->claimed[i], id)) return true;
    return false;
}

cJSON *NewsClaimsSave(const PlayerNewsClaims *claims) {
    cJSON *root = cJSON_CreateObject();
    cJSON *claimed = cJSON_AddArrayToObject(root, "claimed");
    for (int i = 0; claimed && i < claims->claimed_count; i++)
        cJSON_AddItemToArray(claimed, cJSON_CreateString(claims->claimed[i]));
    if (claimed && cJSON_GetArraySize(claimed) == claims->claimed_count) return root;
    cJSON_Delete(root);
    return NULL;
}

void NewsClaimsLoad(const cJSON *json, PlayerNewsClaims *claims) {
    *claims = (PlayerNewsClaims){0};
    const cJSON *claimed = cJSON_GetObjectItemCaseSensitive(json, "claimed");
    int older_than_fit = cJSON_GetArraySize(claimed) - PLAYER_NEWS_CLAIM_CAPACITY;
    const cJSON *id = NULL;
    cJSON_ArrayForEach(id, claimed) {
        if (older_than_fit-- > 0 || !cJSON_IsString(id)) continue;
        StrCopy(claims->claimed[claims->claimed_count++], NEWS_CLAIM_ID_CAPACITY, id->valuestring);
    }
}
