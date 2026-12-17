# Heroes of Dragon Age client

A native Heroes of Dragon Age client in C on raylib 5.5. It reads the original 4.4.0 game data, runs a
deterministic battle simulation, and plays offline or against the Go server in `../hoda-custom-backend`.

## Setup

- raylib 5.5 (`brew install raylib`; set `RAYLIB_DIR=` for another install), Python 3, and `uv` for the bakers.
- The original 4.4.0 data in `client-additional-data/` (git-ignored, never commit it):
  - `Heroes-of-Dragon-Age-v4-4-0-cache-androidp1/`: the Unity bundle cache (textures, audio, localization).
  - `Heroes-of-Dragon-Age-v4-4-0-androidp1.com.apk`: the APK (fonts, boot UI).
  - Derived files: `meshes/`, `char_pack/`, `characters.json`, `player_starter.json`,
    `anim_tools/display_scales.json`.
  - `extra/`: what the 4.4.0 data lacks, including generated art. It ships with `make content`.

Without a local copy the game downloads its data on first launch (see [Content](#content)).

## Commands

| Command | |
| --- | --- |
| `make` | builds `Heroes of Dragon Age.app`; `PLATFORM=linux` or `PLATFORM=windows` (MinGW-w64) build into `build/` |
| `make run`, `make play` | builds the game and a local backend from `../hoda-custom-backend` (`BACKEND_DIR=`) and runs both: Local Game plays `player_save.dat`, Online Game plays on the local server. Without that checkout it only runs the game, which plays Online Game on production; a `BACKEND_DIR` you set that has no `scripts/play-local.sh` stops with an error instead |
| `make test` | every check; needs the local asset cache |
| `make ci-test` | the checks that need no asset cache: golden replays, squad strengths, content, update and install tests, table validators |
| `make golden` | regenerates the battle corpus in `tests/golden/` |
| `make squad-strength` | re-measures the PvP opponent squads into `data/pvp_squad_strength.json` and `data/pvp_rules.json` |
| `make balance` | PvP balance report from `tests/balance_check.c` (`BALANCE_ARGS=` passes options; see [Balance](#balance)) |
| `make format-check` | clang-format check; `make format` rewrites |
| `make dist` | a playable copy in `../hoda-custom-dist` (`DIST_DIR=`, `DIST_BACKEND_URL=`) |
| `make content` | publishes the data packs to R2 (`CONTENT_BUCKET=`, default `hoda-assets`; `npx wrangler login` once) |
| `make content-cache` | rebuilds the ignored asset cache from the published content packs, for a checkout without it |
| `make web`, `make web-serve`, `make web-publish` | the experimental [browser build](#browser-build) in `build/web/`, a local server for it, and its upload to the CDN |
| `python3 tools/check_comments.py` | fails on any comment or docstring in owned code |

Build variables: `SERVER_URL` (default `https://api.hodareborn.com`; empty means local play only), `CONTENT_URL`
(default `https://cdn.hodareborn.com`), `CLIENT_VERSION` (default `git describe --tags`), and
`RAYLIB_LINK=$RAYLIB_DIR/lib/libraylib.a` to link raylib statically, plus `RELEASE_URL` and `RELEASE_PUBLIC_KEY`
for [self-update](#self-update). The game looks for `data/` and
`client-additional-data/` next to the app bundle or executable.

## Layout

- `source/`: one module per screen or system. `main.c` is the single translation unit and `battle_sim.c` the
  simulation. OS calls sit in `platform.c`, built separately so `<windows.h>` never meets raylib, and
  `release_signature.c` wraps the vendored TweetNaCl (`vendors/tweetnacl.c`, public domain) the same way.
- `tests/`: C tests, the golden battle corpus and Python unit tests.
- `tools/`: `build_*.py` writes a table in `data/` (`--check`, run by `make test`, verifies it); `validate_*.py`
  checks one.
- `data/`: version-pinned rule tables, maps and rosters, `localization/` and `custom_heroes/`.
- `client-additional-data/`: tracked bakers next to the ignored asset cache.

## Running

At launch the player picks Local Game, saved in `player_save.dat`, or Online Game against `SERVER_URL`, where the
server owns the save and the clock. A first online launch asks whether to play as a guest or log in; either way the
device keeps its key in `account.dat`, and a new guest runs the tutorial.

Profile, the button beside the settings gear in the top bar, shows the player card and renames the player. Online it
also manages the account: a guest picks a login and a password to play on other devices, and a player with a login can
change the password, which logs out every other device, log out or delete the account. A device that was logged out
elsewhere returns to the log-in choice at its next server request. A forgotten password needs a reset by the server's
admin. The button's icon is `extra/gui/hud/profile.png`; without that file the bar shows the original social button.

| Variable | |
| --- | --- |
| `HOD_BACKEND_URL` | skips the choice and plays online against this server |
| `HOD_SERVER_URL` | the server Online Game plays on, in place of `SERVER_URL`; the choice stays |
| `HOD_LANGUAGE` | `en`, `fr`, `de`, `ja`, `zh-hant`, ...; overrides the system language and the saved choice |
| `HOD_SKIP_TUTORIAL=1` | skips the tutorial |
| `HOD_NEW_PLAYER` | a starting roster in place of `data/new_player.json`, such as `client-additional-data/player_starter.json` |
| `HOD_SAVE_PATH`, `HOD_ACCOUNT_PATH` | the local save and the device's account file |
| `HOD_CONTENT_URL`, `HOD_CONTENT_DIR` | the content server, and a data folder to download into even in a checkout |
| `HOD_RELEASE_URL` | where a release's `client-update.json` and zips are fetched from, in place of the GitHub releases |
| `HOD_NO_SELF_UPDATE=1` | never downloads a build or hands over to a downloaded one; update prompts open the website |
| `HOD_SHOT=<file.png>` `HOD_SHOT_SCREEN=<name>` | renders one screen with sample data and saves it; names in `source/debug_harness.c` |
| `HOD_SHOT_INSTALL=<state>` | with an update screen: `offer`, `downloading`, `restarting` or `failed` previews the self-update popup, `live` installs for real |

## Original assets

Name every original object with `CACHE_RESOURCE("name")`, `CACHE_BUNDLE_RESOURCE("bundle", "name")` or
`APK_RESOURCE("name")`. Any other string is read as a file path and fails silently when it is missing;
`tools/validate_cache_refs.py` rejects literal refs that miss the cache. Prefer an original object, and put anything
the 4.4.0 data lacks in `client-additional-data/extra/`.

`make dist`, `make content` and `make web` ship only the cache bundles the game can read (`tools/cache_reach.py`):
the first bundle holding a name that a C string or a shipped JSON or text file (translations aside) spells, a bundle
a `bundle/name` string points into, or a bundle the C code names that holds a name some string spells. A new ref in
code or data ships its bundle by itself; a name built at runtime from pieces needs a `%` format or a `#define`d
prefix ending in `_` or `.` for the check to see it. Meshes are an explicit list, `RUNTIME_MESHES` in
`tools/build_dist.py`, plus the consume scene's meshes, and `make test` fails when C code names a mesh that is not
on it.

Text comes from the original `Loc_*.txt` tables. New strings go in `data/localization/<area>/Loc_*.txt`, one file per
language for all twelve languages, with `HODA_` keys. `tools/validate_localization.py` checks keys and placeholders,
checks that every key the C code looks up exists, and rejects Russian literals in C outside the debug harness.

News that is not a Nexus event goes in `data/announcements.json`: `starts_at` and `ends_at` in Unix seconds and the
`title`, `subtitle`, `summary` and `message` keys, with the text in `data/localization/news`. An announcement leads the
What's New feed while it runs and counts toward the feed button's badge. The home banner shows only the current PvP
event, as in 4.4.0, so announcements never appear there. Clients older than v0.9.0 ignore the file.

## Server sync

Online, the server owns the economy and decides battles. Purchases and refills wait for its answer. Other actions apply
at once and queue in `source/server_actions.c`, and the server's profile wins once the queue drains. For a battle, the
server issues a seed, replays its Go port of `battle_sim.c`, and pays its own result.

- The wire contract is `source/backend.c` here and `internal/api` in the backend; change both together.
- The backend embeds copies of most `data/` tables and the golden corpus. After changing them, run
  `scripts/sync-client-data.sh` in the backend; its tests fail on drift.
- A duel opponent, a guildmate or a ladder rival, is that player's current squad. With `"hero_builds": true` each of
  its units carries `consume_xp`, `ascended`, five `gear` slots and its `fortify` children beside `slot`, `id`, `tier`
  and `level`. The client fields those builds and sends them back as the `enemy` of `battle_start` with the same
  flag, and both simulations build that side like the attacker's. Bots and PvE rosters carry no builds.
- After changing the simulation or its inputs, run `make squad-strength`, then `make golden` and then the sync.
  `make test` fails while the squad strengths or the corpus are stale and names the first corpus entry and field that
  differ. To find where two builds diverge, diff their `./tests/battle_replay_golden --trace <battle name>` output.
- Results must not depend on the compiler. Builds use `-ffp-contract=off`, and the corpus generator draws each random
  value in its own statement, because GCC and clang evaluate function arguments in opposite orders.

## Balance

PvP fights on the heroes' original stats: the numbers on a hero's card are the numbers in battle, and runes, gear,
passives, formation bonuses and event buffs work as they do in PvE. A battle whose enemy roster carries the PvP rules
reads them from `data/stat_budget.json` and `data/stat_budget_heroes.json`. PvP opponents carry them while
`battle.stat_budget` in `data/pvp_rules.json` is on (set in `tools/build_pvp_rules.py`), as it ships. The backend
replays PvP under the same rules and the same switches, so change them in both through the data sync, with a client
release and a raised minimum client version on the backend.

- `scale_stats` in `data/stat_budget.json` picks the mode and ships `false`. The one PvP rule left is then the trim list
  in `data/stat_budget_heroes.json`: a listed hero fights with that percent of its stats, and its status chances (stun,
  slow, curse, levy, assassinate, mark), what its ability grants allies and what its passives and hero aura
  (`data/hero_auras.json`) give or take are cut by the same share; gear it wears is not. A hero that is not listed
  fights as in PvE. The golden corpus records this mode and leads each side of
  a battle under the rules with a trimmed hero.
- `./tests/balance_check --calibrate 10 --ceiling 90 --squads 64 --seeds 12` rewrites the trim list. It lowers only the
  heroes that win more than 90% against a peer in the same seat, until they stop, and writes only those. It starts from
  the list in the file, so run it again after adding a hero that dominates, then run `make squad-strength` and
  `make golden`.
- With `scale_stats` set to `true` the stat budget scales every hero to one cost instead, and
  `data/stat_budget_heroes.json` becomes a handicap for every hero. That mode is switched off as it ships; the unit
  tests cover it and the golden corpus does not. The rules below, down to the handicap table, apply only to it.
- `data/stat_budget.json` holds the scaling rules: one stat cost per hero (`power x health_per_power + health`), a
  higher power cost for attacks that hit a row, a column or everyone, and a budget cut for the health, power and bonus
  damage a hero's passives hand out. The cost is priced on the hero fully grown: its top tier at that tier's level cap,
  before ascension and fortify. The same scale is then applied to the stats the hero really has, so a hero missing
  levels or a tier fights with that share of its budget, and ascension levels and fortify add on top.
  `rarity_budget_pct` is each rarity's share of the budget. Auras stop at `aura_cap_pct` and the health and power that
  gear adds to a hero or takes from it stop at `gear_cap_pct`, each on its own. Every hero adds the same formation bonus
  and event buffs stop at `changer_cap_pct`. Every rune works except the flat damage shield, which is larger than a PvP
  hit.
- The same file keeps one item or one rune from deciding a fight on its own. `data/gear.json` and `data/runes.json` stay
  as the original game had them and a battle without the stat budget reads none of these keys, so PvE is untouched.
  Runes of power, health and damage resist count `rune_stat_share_pct` percent of their value, and a rune of speed moves
  initiative by `rune_initiative_share_pct` percent of a class step. Flat damage resist, sized for PvE hits, becomes
  percent resist at `flat_resist_per_pct` points per percent. What one item hands out when the battle starts (power,
  health, double damage chance, bonus damage and damage resist, summed over every hero it touches on either side) is
  scaled down to `gear_item_cap_pct` percent of a hero. What one item's triggers give during the battle (healing that
  restores missing health, power gained or drained, damage and the same stat points, each as a share of the receiving
  hero's stat) is metered against `gear_trigger_cap_pct` percent of a hero: the firing that would pass it is scaled to
  what is left, and later firings of those effects give nothing. Status resists, initiative and targeting effects are
  not limited.
- A new key in `data/stat_budget.json` raises `STAT_BUDGET_VERSION` in `source/stat_budget.c` and `statBudgetVersion` in
  the backend, and a client built for the old version refuses the file. Release the client and raise the minimum client
  version on the backend before publishing content that carries the new file.
- Under scaling, `data/stat_budget_heroes.json` holds one handicap per hero, a percent of the budget from 33 to 300.
  Below 100 it also cuts the hero's status chances and what it grants allies by the same share. `./tests/balance_check
  --calibrate 16 --neutral --squads 48 --seeds 6` rewrites the whole table.
- `./tests/balance_check` seats every hero in reference squads of its faction against a peer in the same seat and prints
  win rates by class. `--holdout` uses squads and peers the calibration never saw, `--stacks` fields four copies,
  `--squad-report` fights the reference squads against each other and `--search 3000` climbs to the strongest squad it
  can find per faction.
- `./tests/balance_check --adversarial 8` measures what the reference squads cannot: how far a squad built to win gets.
  Each round it climbs, by single swaps and seat changes, to the squads that best beat the current meta, one climb from
  the strongest pooled squad and one from a random squad for every faction and for squads across factions, in parallel.
  It adds them to the pool and solves the meta again: the mix of pooled squads that no pooled squad beats. Round 1's
  meta is the reference pool, so its row is how hard the ladder's squads can be farmed. The report ends on the meta's
  squads, its faction shares and its most fielded heroes; a level game has a wide meta with every faction in it. It
  changes no table. `--swaps N` sets the length of a climb and `--unique` forbids copies of a hero.
- Under scaling, `./tests/balance_check --adversarial 2 --swaps 1000 --calibrate 40`, run after the seat calibration,
  rewrites the handicaps against that meta. It runs 40 passes of the search and carries the squads it found from pass to
  pass. Each pass lowers a hero's handicap by its share of the meta and lets it recover toward the handicap it started
  with, so a hero pays for the squads it wins in rather than for its average squad. The table written is the mean of the
  last half of the passes.
- A new hero under scaling: `./tests/balance_check --calibrate 12 --hero UNIT_ID` settles its handicap against the
  existing table, and `./tests/balance_check --hero UNIT_ID` exits non-zero while it wins outside 45-55%. On original
  stats a new hero needs no entry unless it wins more than the ceiling.
- `./tests/balance_check --progress` measures what a player's work is worth: reference squads fight themselves with one
  side changed, and the report lists the win rate of each growth stage, rarity, fortify load, rune and gear item. Runes
  and items are ranked from the strongest with the battles behind each win rate and the mean win rate of each rarity,
  which should rise with rarity; `--all` lists every rune and item instead of the first twelve. An item only one
  reference squad can wear fights few battles, so read its row with `--seeds 16` and with that in mind. The limits above
  aim at no single rune and no single item on one hero winning more than about 65%. Every other mode judges fully grown
  heroes at one rarity share, so the handicaps stay a measure of the kit alone.
- Every squad in `squad_pool` carries a `strength`: its wins per 10000 battles against the rest of the pool, attacking
  and defending once against each, fielded as the ladder fields it. A bot's trophies pick its squads: a bot at zero
  draws from the weakest squads and the top bot from the strongest, so opponents get harder as trophies rise, whatever
  the player's level. Pooled squads fight at the tier and level of their PvE roster, and the three-hero rosters are what
  a new account meets. `make squad-strength` measures them again after a change to the simulation, the handicaps or the
  pool, and `./tests/pvp_squad_strength --report` prints the spread and the strength met at each trophy count. The
  strengths hold for the `battle.stat_budget` switch they were measured under, so measure again after flipping it. The
  pool keeps its order, with the three-hero squads after the rest, so a squad index stored in a save or a pending match
  still names the same squad.

## Custom heroes

A custom hero is a shipped hero with new stats, name, model and portraits. Its spec is
`data/custom_heroes/<name>.json`; `veilwarden.json` is the worked example.

```sh
python3 tools/build_custom_heroes.py
uv run --offline --with numpy --with Pillow --with UnityPy python tools/bake_custom_heroes.py
```

The first command writes `data/custom_heroes.json`. The second bakes the git-ignored models, portraits and scales into
`client-additional-data/`. `build_custom_heroes.py --check` fails when a bake is missing or older than its spec.

## Content

When no `client-additional-data/` sits next to the game, the game keeps its data, saves and `account.dat` in a
per-user folder: `~/Library/Application Support/Heroes of Dragon Age`, `~/.local/share/Heroes of Dragon Age` (or
`$XDG_DATA_HOME`), or `%APPDATA%\Heroes of Dragon Age`. Each launch reads `manifest.json` from `CONTENT_URL` and
downloads only the packs that changed.

`make content` packs the files `make dist` would ship into deterministic zips named by SHA-256, uploads only the
changed packs, and uploads the manifest last. `python3 tools/publish_content.py --dry-run` builds the packs without
uploading them. Whenever a data table changes shape, bump `CONTENT_MANIFEST_FORMAT` in `source/content_update.c`
and `MANIFEST_FORMAT` in `tools/build_content_packs.py` together.

## Browser build

Experimental: the same C code compiled to WebAssembly with Emscripten (`brew install emscripten`), WebGL2 and
pthreads. Needs the local asset cache.

```sh
make web-serve
```

Then open http://127.0.0.1:8077/ in Chrome or Safari. `--latency-ms 90` on `tools/serve_web.py` acts like the CDN's
round trip and `--rate-mbps 40` like a player's connection, shared by every answer.
`WEB_BACKEND=http://127.0.0.1:<port>` makes the server forward `/api/` to a backend; add
`?HOD_BACKEND_URL=http://127.0.0.1:8077/api` to the page URL to play Online through it. Any `HOD_*` query parameter
becomes an environment variable for the game.

- `make web` clones raylib 5.5 into `build/` once and builds it for the web. It writes `build/web/index.{html,js,wasm}`,
  an `objects/` folder holding each file `make dist` ships under its MD5 (links, one per distinct content), and
  `game_files.txt`, the list the page mounts. Each line is `<location>  <size>  <path>`: where the bytes are,
  relative to the list (`objects/<md5>` here, `../objects/<md5>` once published), their size in bytes, and the path
  the game opens.
- Game files are not downloaded up front. They start as empty files in memory; `fopen` is wrapped
  (`-Wl,--wrap=fopen`) so the first open of a game file downloads it whole from its location with one GET. On the
  main thread the download yields to the browser through Asyncify; worker threads use a synchronous request. Reaching
  the tutorial battle reads about 735 files, 155 MB.
- Cache bundles are read by object, not whole. Objects go through `PlatformReadFileRanges`, which on the web asks
  the bundle's location for just their bytes with `Range: bytes=N-M` (a yielding `fetch` on the main thread, a
  synchronous request on workers). An image batch is grouped by bundle, and objects of one bundle less than 64 KB
  apart share one request. A bundle is downloaded whole instead, and later reads of it are local, when it is at most
  64 KB, when the read needs three quarters of it, or when it has been read in pieces three times and those pieces
  cover less than half of it (`CAB-audio_pool`, which battles keep reading). Native builds read the same objects from
  disk.
- Measured from the Local Game click to the home screen in headless Chrome with a fresh profile, `serve_web.py
  --latency-ms 120`: bundles went from 117 MB to 80 MB and the whole download from 154 MB to 117 MB (737 → 814
  requests); the startup-image prefetch reads 69 MB instead of 106 MB. With `--rate-mbps 40` that is 50.9 s →
  45.1 s (the prefetch 24.9 s → 16.9 s); with no bandwidth limit both take about 20 s, since the time then goes to
  round trips.
- WebKit (Safari and every iPhone browser) sends worker threads' requests and storage calls through the page's main
  thread, so the main thread must never wait for a worker that is waiting on the network or on storage. That is why
  main-thread downloads yield, `PlatformJoinThread` yields while it waits, browser storage is mounted from a worker
  and saves are copied into it by a background thread.
- raylib 5.5 resizes the canvas without telling GLFW, which then maps the mouse into the window's creation size.
  `WindowFitToDisplay` follows browser resizes through `SetWindowSize` instead.
- The native game writes `resource_index.txt` (`HOD_RESOURCE_INDEX_OUT=<path>`), the cache bundle catalog. The
  browser build loads it, cut down to the bundles that ship, instead of opening every bundle at startup.
- Threads need cross-origin isolation: the page must be served with `Cross-Origin-Opener-Policy: same-origin` and
  `Cross-Origin-Embedder-Policy: require-corp`. `tools/serve_web.py` sends both.
- Local Game saves, `account.dat` and `settings.json` are copied into the browser's origin-private file system
  (`/saves`) after each `PlatformReplaceFile` and restored at startup.
- Phones: the page ships `manifest.json` (fullscreen, landscape) and icons from `packaging/web/`, so Add to Home
  Screen opens the game without browser bars, held sideways on Android. In a phone browser the first tap asks for
  fullscreen and a landscape lock where the browser has them (Android Chrome; iPhone Safari has neither). An upright
  touch screen turns the page's stage a quarter turn (`Module.hodPageTurned`) and `WindowPointer` turns pointer input
  back. The web build leaves out `FLAG_WINDOW_RESIZABLE`, so raylib's own resize handler, which would size the
  canvas to the upright window, stays off and `WindowFillPage` alone sizes it from the canvas's layout box.
- `WindowFillPage` sizes the canvas in device pixels (layout box × `devicePixelRatio`, at most 2), since raylib 5.5's
  web backend has no high-DPI support. The UI scales with screen height, so a denser canvas only looks sharper.
- Every frame is drawn into a 4× multisampled offscreen framebuffer and copied to the canvas whole
  (`WindowBeginFrame` / `WindowEndFrame`). A download that yields mid-frame then leaves the last finished frame on
  screen; drawing straight to the canvas showed the half-drawn frame, a white flash on each first-time attack effect.
  Screens call the window pair, never raylib's `BeginDrawing` / `EndDrawing` (`tests/test_web_build.py` checks).
- A phone needs HTTPS for cross-origin isolation, so `http://<LAN address>:8077` does not start there; test through
  an HTTPS tunnel such as `cloudflared tunnel --url http://localhost:8077`.
- Frames follow the display: the web link wraps raylib's `WindowShouldClose` (`-Wl,--wrap=WindowShouldClose`),
  whose 16 ms sleep ran the game at about 54 uneven fps, so each frame waits for `requestAnimationFrame` instead
  (or 100 ms while the tab is hidden). The frame rate limit skips display frames rather than letting raylib busy-wait;
  screens set it through `WindowSetFrameRateLimit`, never `SetTargetFPS`.
- The page, not the canvas, draws the loading ring: a CSS animation the browser turns on its compositor, so it keeps
  spinning while the game thread downloads or decodes. It shows until the first frame, on every frame a loading
  screen draws (`WindowShowPageLoader`, with the original `loadingSmooth` art handed over as a PNG) and whenever
  no frame has reached the screen for 400 ms. Until then the page has a drawn stand-in for the art. During loading,
  the status line counts the bytes received so far (`Module.hodDownloadedBytes`): a main-thread `fetch` adds each
  chunk as it arrives, while a worker's synchronous request can only add its bytes when it ends. Before the menu the
  game names the files it is about to read (`PlatformExpectGameFile`: the language files and the APK), so the line
  also shows the total, "12.3 of 27.8 MB" (`Module.hodExpectedBytes`); later loading shows the plain count.

### Hosting

The page is `https://hodareborn.com/play/` (the website pulls `index.{html,js,wasm}`, `manifest.json` and the
`icon-*.png` files for a pinned release), each release's page and `game_files.txt` are on the CDN under
`web/<release>/`, the game files are under `web/objects/`, shared by every release, and the backend answers CORS for
that origin (`-web-origins`).

```sh
make web WEB_RELEASE=2026-11-26
make web-publish WEB_RELEASE=2026-11-26 WEB_PREVIOUS=2026-11-20 WEB_DRY_RUN=1
make web-publish WEB_RELEASE=2026-11-26 WEB_PREVIOUS=2026-11-20
```

Name releases by date: a published folder is never replaced, so a version name would block that tag's own web
release later.

A `v*` tag's Build workflow does this itself in its `web` job, after the GitHub release: it names the release by the
UTC date (`2026-12-07`, then `2026-12-07.2`, ... when that date is taken), reads `WEB_PREVIOUS` from the live page's
`index.js?release=` link, rebuilds the asset cache with `make content-cache`, builds with Emscripten
`EMSCRIPTEN_VERSION`, publishes, and opens the website pull request that pins the release once its `index.wasm`
answers. It needs the repository secrets `R2_ACCOUNT_ID`, `R2_ACCESS_KEY_ID` and `R2_SECRET_ACCESS_KEY`; with
`WEBSITE_PR_TOKEN` (a fine-grained token with Contents and Pull requests read and write on the website repository) it
also opens the pin pull request, otherwise the run ends with a notice to pin by hand. Merging that pull request stays a
manual step. Run Build by hand with `web: dry-run` on any branch to rehearse (without the R2 secrets it stops after the
build and its comparison with the live release), or `web: publish` on a tag for a fresh web release of that tag, for
example after `make content` published art the tag's run did not have. The cache comes from the content packs, so the
web release ships what `make content` last published under `client-additional-data/`, next to the tag's own `data/`. `WEB_REUSE_GAME_FILES=1` publishes a page-only release: it lists exactly `WEB_PREVIOUS`'s game files,
uploads only the list and the page, and does not read the local asset cache. It keeps the sizes `WEB_PREVIOUS`'s list
gives; a list published without them (up to `2026-11-26.3`) still loads, but the page then reads its small bundles in
pieces rather than whole.

- `WEB_RELEASE` bakes `HOD_GAME_FILES_URL=$(CONTENT_URL)/web/$(WEB_RELEASE)/` into the page; without it the files are
  read next to the page. `?HOD_GAME_FILES_URL=` overrides it.
- `tools/publish_web.py` writes only under `web/<release>/` and `web/objects/` through R2's S3 API, so
  `manifest.json` and the content packs are untouched. It needs `R2_ACCOUNT_ID`, `R2_ACCESS_KEY_ID` and
  `R2_SECRET_ACCESS_KEY` from an R2 API token with Object Read & Write on the bucket.
- A game file is published once, as `web/objects/<md5>`: its key comes from its bytes, so every release that ships
  those bytes points at the same URL and a returning player's browser keeps it across releases (everything is
  `immutable`); only files a release changes download again. An object's `Content-Type` comes from the first path
  that names it, so the CDN still compresses text. Missing objects go first, then `game_files.txt` and the page
  files, `index.html` last. A rerun skips what is there, and an object or release file already published with other
  bytes stops it, so a changed build needs a new release. Nothing deletes objects: a kept release needs every object
  its `game_files.txt` names.
- Releases up to `2026-11-26.3` keep their game files in their own `web/<release>/game/` tree. With one of them as
  `WEB_PREVIOUS`, objects it already holds are copied inside the bucket instead of uploaded (matched by its
  `game_files.md5`), which makes the first release on `web/objects/` cheap, page-only ones included.
- The bucket's CORS policy must allow the page's origin: `GET` and `HEAD`, header `Range`, exposing
  `Content-Length`, `Content-Range`, `Accept-Ranges` and `ETag`. A single `bytes=N-M` range is a CORS-safelisted
  header in current Chrome, Safari and Firefox, so ranged reads send no preflight; the policy's `Range` entry is
  for older browsers.
- Partial responses are cached like whole ones: Chrome serves a repeat visit's ranges from its HTTP cache, and
  WebKit keys a cached 206 by its exact `Range` value. A visit asks for the same ranges as the last one because
  bundles are grouped and coalesced the same way each time.
- To rehearse locally, run an S3 endpoint that keeps the bucket in a folder, publish into it, then serve that folder
  as the CDN, which answers files with the same `Cache-Control` as R2 and an `ETag`, and the release's page on its own
  origin:

  ```sh
  python3 tests/fake_s3.py --root build/bucket --port 8079
  make web WEB_RELEASE=r1 WEB_FILES_URL=http://127.0.0.1:8078/web/r1/
  R2_ACCESS_KEY_ID=local R2_SECRET_ACCESS_KEY=local python3 tools/publish_web.py --root build/web --bucket hoda-assets \
      --content-url http://127.0.0.1:8078 --endpoint http://127.0.0.1:8079 --release r1
  python3 tools/serve_web.py --root build/bucket --port 8078 --allow-origin http://127.0.0.1:8080
  python3 tools/serve_web.py --root build/bucket/web/r1 --port 8080
  ```

  `http://127.0.0.1:8078/__stats` counts what the CDN served, so a second release opened in the same browser shows
  what its players download again. The website's Docker build can stand in for the page origin as well.

## Releases

`.github/workflows/build.yml` builds macOS, Linux and Windows packages, without game data, on every pull request and
every push to `master`, and runs `make ci-test`. Merging publishes nothing. To release, push a tag:

```sh
git tag v0.7.0
git push origin v0.7.0
```

The tag's run publishes a GitHub Release. The website and the server's `GET /v1/client` follow the latest release,
so players see an update prompt. A suffix such as `v0.7.0-rc.1` makes a pre-release that `releases/latest` skips.
Bump the minor version for features and the patch version for fixes. To block old clients from online play, raise
`HOD_MIN_CLIENT_VERSION` on the backend.

The same endpoint announces a server restart. Online players get a popup and a countdown in its last half hour, and
battles cannot start from 3 minutes before it until the server is back; `scripts/schedule-maintenance.sh` in the
backend sets the time.

### Self-update

The update prompt's **Update** button installs the new release without the website. The installed app stays where
the player put it and acts as the launcher: new builds are unpacked into `client/<version>/` in the game's data
folder, and every launch hands over to the newest one there (`source/client_install.c`).

- The tag's run writes `client-update.json` (`tools/build_release_manifest.py`: each platform zip's size, SHA-256
  and executable) and signs it with the Ed25519 key in the `RELEASE_SIGNING_KEY` secret; the run fails without it.
  The matching public key is `RELEASE_PUBLIC_KEY` in the `Makefile`. To replace the key, change both, and note that
  builds carrying the old public key can only update through the website.
- The game accepts a manifest only if the signature matches, its version is the tag it asked for and that tag is
  newer than the running build; the zip must match the manifest's size and SHA-256.
- A downloaded build that fails to open a window on two launches in a row is dropped and the installed app runs
  instead. Any failure to install falls back to the website button.
- Only tagged builds update themselves; a `git describe` build with commits past its tag, a run from a checkout
  and `HOD_NO_SELF_UPDATE=1` never do.

## License

The code in this repository is licensed under the GNU General Public License v3.0 (GPL-3.0-only); see `LICENSE`.

Heroes of Dragon Age is a trademark of Electronic Arts. The original game data, art, audio, fonts and APK that the
game reads or downloads are © Electronic Arts Inc. and are not covered by this license. This is a non-commercial fan
project and is not affiliated with or endorsed by Electronic Arts or BioWare.
