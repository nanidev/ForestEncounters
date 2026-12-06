enum FERPC
{
    SYNC_CONFIG = 948210,
    TRIGGER_BIRDS,
    HINT,
    WILDLIFE,
    STICK_SNAP,
    CARRION_SCATTER
};

class FEConfigData
{
    bool EnableBirdFlocks = true;

    // Server preset: "custom" uses the values in this file. "quiet", "atmospheric" or "chaotic" override the keys they set while the server runs. Config.json keeps your values on disk. quiet = low frequency, fewer and shorter gunfights. atmospheric = more birds at dawn and dusk, fewer at night and in rain. chaotic = high frequency and long, frequent gunfights (more server load)
    string Preset = "custom";
    
    // Forest detection. On: a spot counts as woods only when enough trees surround it, so the edge of a forest, or a few trees and bushes, don't count. Flocks and gunfire start from the nearest tree. Off: no tree queries run. Every spot counts as woods, and flocks and gunfire start from a random point near the player or shooter
    bool EnableTreeDetector = true;
    float ForestCheckRadius = 25.0;
    int MinTreesForForest = 12;
    // Trees must reach this many of the 8 compass directions around the spot. A player on the edge of a forest only has trees on one side, so this keeps them out. Minimum 1, maximum 8
    int MinForestSectors = 6;
    
    // Scanner & probability
    // How often the scanner visits every player, in seconds. Lower = bush detections react faster, but the player loop runs more often (cost grows with player count). Tree queries are unaffected because they only run after the chance roll passes. Minimum 0.2
    float ScanIntervalSeconds = 0.5;
    // Chance per scan while walking or jogging. Sneaking and sprinting multiply this. It is per scan, so lower it when you lower ScanIntervalSeconds to keep the same rate per second
    float BaseTriggerChance = 0.01;
    float SectorCooldownSeconds = 600.0;
    float SectorGridSize = 150.0;

    // How often flocks happen: "low", "medium" or "high". Scales the trigger chance and the sector cooldown (see FEManager.GetFrequency)
    string FlockFrequency = "medium";

    // Particle density per flock (1.0 = default). Scales the birth rate of each emitter. MaxNum still caps the total, so very high values stop adding birds
    float EmissionStrength = 1.0;

    // Loudness: movement speed (m/s) sets the chance of a flock. Standing still never triggers (gunshots still do)
    float StillSpeed = 0.3; // Below this the player is standing still
    float SneakChanceMultiplier = 0.25; // Between StillSpeed and MinSpeedToTrigger (creeping, crouch walking)
    float SprintSpeed = 4.5; // At or above this the player is sprinting
    float SprintChanceMultiplier = 2.0; // Sprinting is the loudest movement
    float MinSprintSeconds = 8.0; // Continuous sprint needed before a sprint roll can fire. Each flock resets the sprint clock

    // Server performance: cache forest lookups per grid cell and cap events per minute
    float ForestCacheSeconds = 60.0;
    int MaxEventsPerMinute = 8;
    
    // Speed & gunshot triggers
    float MinSpeedToTrigger = 1.8; // ~Walking/jogging speed (m/s); crouching is slower

    // Gunfire: each flock lands this many meters (random between min and max) from the shooter, in woods
    float GunshotMinDistance = 5.0;
    float GunshotMaxDistance = 35.0;
    // A gunfight ends once no shot has been fired for GunfightQuietSeconds. Flocks only play while shots are still coming in
    float GunfightQuietSeconds = 3.0;
    // Shots within GunfightQuietSeconds and GunfightJoinRadius of the last shot count as one gunfight
    float GunfightJoinRadius = 150.0;
    // Soft lock per shooter: after a gunfight starts, that player can't start another until this many seconds pass. Shots still join a fight that is already running
    float GunfightPlayerCooldownSeconds = 30.0;
    // Location cooldown: after a gunfight starts at a spot, new gunfights can't start within LocationCooldownRadius meters of it. The spot stays locked until the shooter who set it has moved LocationResetDistance meters away, or has died or left. Shots that join a running fight still count. Cost is a short loop over the active spots, capped at 12, checked once per shot that could start a fight
    bool EnableLocationCooldown = true;
    float LocationCooldownRadius = 25.0;
    float LocationResetDistance = 50.0;
    // Chance that a suppressed shot counts toward a gunfight. Suppressed weapons are much quieter
    float SilencedShotChance = 0.1;
    // Each gunfight plays a random number of flocks between min and max, spaced by random gaps. Gunfire ignores the sector cooldown
    int GunfightMinTriggers = 3;
    int GunfightMaxTriggers = 5;
    float GunfightMinGapSeconds = 2.0;
    float GunfightMaxGapSeconds = 5.0;
    // Separate cap for gunfire flocks, so they don't use up the MaxEventsPerMinute budget of normal flocks
    int GunfireMaxPerMinute = 12;

    // Gunfight timing and load. The defaults keep flocks crisp. Raise the delays or lower the cap to reduce server load during firefights
    // How often gunfights are processed, in ms. Lower = flocks land closer to their scheduled time. Only ticks when fights are active do any work, so the cost is small. Minimum 20
    int GunfightTickMs = 100;
    // Delay from a shot to the first flock of its gunfight, in ms. Lower = faster response. Keep under 500 for crisp timing. Changes timing only, not how many tree queries run
    float GunfightFirstFlockDelayMs = 400.0;
    // Wait before retrying after a check finds no woods, in ms. Each retry is one tree query, so a higher value cuts queries when a fight is in open ground, but flocks after a miss come later. Minimum 50
    float GunfightRetryDelayMs = 200.0;
    // Failed checks before a gunfight ends. Higher = more retries before giving up, which means more tree queries in open ground
    int GunfightMaxMisses = 10;
    // Cap on gunfire tree queries per minute, counting every check (hit or miss). This is the main limit on server load during long firefights. Lower = cheaper, but flocks are skipped once the cap is hit
    int GunfireChecksPerMinute = 240;

    // Environment: time of day, season and rain scale the ambient chance only (gunfire is not affected). Each is a multiplier, so 1.0 turns that effect off. Read once per scan tick, so the cost is negligible
    // In-game hours 05:00 to 07:59 and 18:00 to 20:59
    float DawnDuskChanceMultiplier = 1.5;
    // In-game hours 21:00 to 04:59
    float NightChanceMultiplier = 0.6;
    // Multiplier at full rain. Light rain scales in between
    float RainChanceMultiplier = 0.5;
    // December to February
    float WinterChanceMultiplier = 0.8;
    // June to August
    float SummerChanceMultiplier = 1.25;
    // Rain also quiets the woods for owls, wolves, stick snaps and dawn chorus. Multiplier at full rain (1.0 = off). Light rain scales in between
    float WildlifeRainMultiplier = 0.4;

    // Predators: ambient flocks don't start while a wolf or bear is within PredatorAvoidRadius of the player. Gunfire is not affected. A larger radius skips more rolls. Cost is one area query per flock roll that passes the other gates
    bool PredatorsSuppressFlocks = true;
    float PredatorAvoidRadius = 60.0;

    // A short on-screen message to the player who caused a flock (walking through woods or shooting). Off by default. At most one message per PlayerHintCooldownSeconds per player. Each message is one small RPC, so the cost is negligible
    bool PlayerHints = false;
    float PlayerHintCooldownSeconds = 60.0;

    // How far away caws and flocks reach players (meters). The crow sound is 800 m max, so values above that are capped
    float NetworkBroadcastRadius = 800.0;

    // Fog: extra chance per scan at full fog, added after the multipliers above. Light fog adds less. 0 turns it off
    float FogChanceBonus = 0.003;

    // Stick snaps: a twig snaps under a walking or running player in woods, using the game's branch footstep sounds. Sneaking is silent. Running rolls more often and carries farther. Each player has a cooldown, and StickSnapMaxPerMinute caps all snaps on the server. Cost is one forest lookup per roll that passes the speed and cooldown gates
    bool EnableStickSnaps = true;
    float StickSnapWalkChancePerScan = 0.02;
    float StickSnapRunChancePerScan = 0.06;
    // Scales the walking chance only, so walking snaps are rarer than running ones
    float StickSnapWalkModifier = 0.5;
    float StickSnapCooldownSeconds = 2.0;
    float StickSnapWalkRadius = 50.0;
    float StickSnapRunRadius = 90.0;
    int StickSnapMaxPerMinute = 60;

    // Owls (night only, 21:00 to 04:59). Each player rolls every scan (0.5 s), so 0.00015 is about one call per 55 minutes of night in the woods. Performance: a tree lookup only happens when a roll passes
    bool EnableOwls = true;
    float OwlChancePerScan = 0.00015;
    float OwlCooldownSeconds = 300.0;
    // Hoots per owl call, with a random gap between them
    int OwlMinHoots = 2;
    int OwlMaxHoots = 4;
    float OwlMinGapSeconds = 1.8;
    float OwlMaxGapSeconds = 4.0;
    // Distance from the player where the owl sits
    float OwlMinDistance = 40.0;
    float OwlMaxDistance = 120.0;

    // Wolf howls (night only, rare). Each player rolls every scan (0.5 s), so 0.00006 is about one pack per 2.3 hours of night. A pack is 2 to 3 howls from different directions, 300 to 500 m away. Performance: same cost as owls, plus one RPC per howl
    bool EnableWolfHowls = true;
    float WolfHowlChancePerScan = 0.00006;
    float WolfHowlCooldownSeconds = 1200.0;

    // Dawn chorus (05:00 to 06:59). Short bursts of quiet songbird-style calls from the trees a little way off. Each player rolls every scan, with a cooldown. Same cost as owls
    bool EnableDawnChorus = true;
    float DawnChorusChancePerScan = 0.0005;
    float DawnChorusCooldownSeconds = 900.0;
    int DawnChorusMinCalls = 3;
    int DawnChorusMaxCalls = 5;
    float DawnChorusMinGapSeconds = 0.4;
    float DawnChorusMaxGapSeconds = 0.9;
    float DawnChorusMinDistance = 30.0;
    float DawnChorusMaxDistance = 90.0;

    // Scavengers: an animal or player that dies in woods draws crows to its spot (zombies too with CarrionOnZombies). Player kills last CarrionPlayerKillBonusSeconds longer. Performance: CarrionChecksPerMinute caps the tree queries run on deaths, CarrionMaxSites caps active spots, and CarrionMaxPerMinute caps their flocks
    bool EnableCarrion = true;
    float CarrionSiteSeconds = 180.0;
    float CarrionPlayerKillBonusSeconds = 120.0;
    float CarrionFlockIntervalSeconds = 25.0;
    int CarrionMaxSites = 4;
    int CarrionMaxPerMinute = 6;
    int CarrionChecksPerMinute = 60;
    // false lets carrion start on open ground too, not only in forests
    bool CarrionRequireForest = false;
    // Zombie deaths draw crows too. Off by default: zombies die often, so a crow over every corpse gets noisy. Animal and player kills still count
    bool CarrionOnZombies = false;
    // Height of carrion flocks above the carcass, in metres. Each flock is placed randomly within CarrionFlockHeightJitter of this, so neighbouring carcasses don't share one layer of birds
    float CarrionFlockHeight = 14.0;
    float CarrionFlockHeightJitter = 3.0;
    // Which circle styles can appear around a carcass. Full is the original ring, Sparse has fewer birds, Thin has the fewest. At least one must stay on
    bool CarrionCircleFull = true;
    bool CarrionCircleSparse = true;
    bool CarrionCircleThin = true;
    // When on, a carcass that lands within CarrionCircleSpacingMeters of a live circle only extends that circle's time instead of starting a second one. When off, circles merge only within 30 metres
    bool EnableCarrionCircleSpacing = false;
    float CarrionCircleSpacingMeters = 60.0;

    // Carrion birds lift off when a player enters CarrionScatterRadius of a carcass whose birds have already flown. They return only after the area has been empty for CarrionScatterQuietSeconds. A player who stays inside doesn't re-trigger it, they must leave and come back. One RPC per scatter
    bool EnableCarrionScatter = true;
    float CarrionScatterRadius = 60.0;
    float CarrionScatterQuietSeconds = 40.0;

    // Testing and logging. Debug output goes to ForestEncounters\Debug.log in the server profile folder.
    bool DebugLogging = false;
    bool TestMode = false; // Skips the speed and roll gates and uses TestCooldownSeconds
    // Runs event requests the admin writes to test_event.txt (server\test-event.ps1). Leave off on public servers
    bool AdminTestEvents = false;
    float TestCooldownSeconds = 15.0;
    float StatsIntervalSeconds = 30.0;
}

class FEConfig
{
    private static const string DIR_PATH = "$profile:ForestEncounters";
    private static const string FILE_PATH = "$profile:ForestEncounters\\Config.json";
    static const float EMISSION_MIN = 0.25;
    static const float EMISSION_MAX = 3.0;
    
    static ref FEConfigData m_Data;
    
    static FEConfigData Get()
    {
        if (!m_Data)
        {
            m_Data = new FEConfigData();
        }
        return m_Data;
    }
    
    static void Load()
    {
        if (!GetGame().IsServer()) return;
        
        if (!FileExist(DIR_PATH))
        {
            MakeDirectory(DIR_PATH);
        }
        
        if (FileExist(FILE_PATH))
        {
            FEConfigData data = Get();
            JsonFileLoader<FEConfigData>.JsonLoadFile(FILE_PATH, data);
        }

        FEConfigData d = Get();
        d.EmissionStrength = Math.Clamp(d.EmissionStrength, EMISSION_MIN, EMISSION_MAX);
        // Keep ranges valid so a min above max in the config can't break the random picks
        if (d.GunshotMinDistance < 1.0) d.GunshotMinDistance = 1.0;
        if (d.GunshotMaxDistance < d.GunshotMinDistance) d.GunshotMaxDistance = d.GunshotMinDistance;
        if (d.GunfightMinTriggers < 1) d.GunfightMinTriggers = 1;
        if (d.GunfightMaxTriggers < d.GunfightMinTriggers) d.GunfightMaxTriggers = d.GunfightMinTriggers;
        if (d.GunfightMinGapSeconds < 0.5) d.GunfightMinGapSeconds = 0.5;
        if (d.GunfightMaxGapSeconds < d.GunfightMinGapSeconds) d.GunfightMaxGapSeconds = d.GunfightMinGapSeconds;
        if (d.GunfireMaxPerMinute < 1) d.GunfireMaxPerMinute = 1;
        if (d.GunfightPlayerCooldownSeconds < 0.0) d.GunfightPlayerCooldownSeconds = 0.0;
        d.LocationCooldownRadius = Math.Clamp(d.LocationCooldownRadius, 0.0, 500.0);
        d.LocationResetDistance = Math.Clamp(d.LocationResetDistance, 1.0, 1000.0);
        if (d.ScanIntervalSeconds < 0.2) d.ScanIntervalSeconds = 0.2;
        if (d.GunfightTickMs < 20) d.GunfightTickMs = 20;
        if (d.GunfightFirstFlockDelayMs < 0.0) d.GunfightFirstFlockDelayMs = 0.0;
        if (d.GunfightRetryDelayMs < 50.0) d.GunfightRetryDelayMs = 50.0;
        if (d.GunfightMaxMisses < 1) d.GunfightMaxMisses = 1;
        if (d.GunfireChecksPerMinute < 1) d.GunfireChecksPerMinute = 1;
        if (d.GunfightQuietSeconds < 0.5) d.GunfightQuietSeconds = 0.5;
        d.SilencedShotChance = Math.Clamp(d.SilencedShotChance, 0.0, 1.0);
        d.DawnDuskChanceMultiplier = Math.Clamp(d.DawnDuskChanceMultiplier, 0.0, 3.0);
        d.NightChanceMultiplier = Math.Clamp(d.NightChanceMultiplier, 0.0, 3.0);
        d.RainChanceMultiplier = Math.Clamp(d.RainChanceMultiplier, 0.0, 3.0);
        d.WinterChanceMultiplier = Math.Clamp(d.WinterChanceMultiplier, 0.0, 3.0);
        d.SummerChanceMultiplier = Math.Clamp(d.SummerChanceMultiplier, 0.0, 3.0);
        d.PredatorAvoidRadius = Math.Clamp(d.PredatorAvoidRadius, 5.0, 200.0);
        if (d.PlayerHintCooldownSeconds < 0.0) d.PlayerHintCooldownSeconds = 0.0;

        d.FogChanceBonus = Math.Clamp(d.FogChanceBonus, 0.0, 0.05);
        d.StickSnapWalkChancePerScan = Math.Clamp(d.StickSnapWalkChancePerScan, 0.0, 1.0);
        d.StickSnapRunChancePerScan = Math.Clamp(d.StickSnapRunChancePerScan, 0.0, 1.0);
        d.StickSnapWalkModifier = Math.Clamp(d.StickSnapWalkModifier, 0.0, 1.0);
        if (d.StickSnapCooldownSeconds < 0.0) d.StickSnapCooldownSeconds = 0.0;
        d.StickSnapWalkRadius = Math.Clamp(d.StickSnapWalkRadius, 5.0, 120.0);
        d.StickSnapRunRadius = Math.Clamp(d.StickSnapRunRadius, d.StickSnapWalkRadius, 120.0);
        if (d.StickSnapMaxPerMinute < 1) d.StickSnapMaxPerMinute = 1;
        d.OwlChancePerScan = Math.Clamp(d.OwlChancePerScan, 0.0, 1.0);
        if (d.OwlCooldownSeconds < 0.0) d.OwlCooldownSeconds = 0.0;
        if (d.OwlMinHoots < 1) d.OwlMinHoots = 1;
        if (d.OwlMaxHoots < d.OwlMinHoots) d.OwlMaxHoots = d.OwlMinHoots;
        if (d.OwlMinGapSeconds < 0.2) d.OwlMinGapSeconds = 0.2;
        if (d.OwlMaxGapSeconds < d.OwlMinGapSeconds) d.OwlMaxGapSeconds = d.OwlMinGapSeconds;
        if (d.OwlMinDistance < 5.0) d.OwlMinDistance = 5.0;
        if (d.OwlMaxDistance < d.OwlMinDistance) d.OwlMaxDistance = d.OwlMinDistance;
        d.WolfHowlChancePerScan = Math.Clamp(d.WolfHowlChancePerScan, 0.0, 1.0);
        if (d.WolfHowlCooldownSeconds < 0.0) d.WolfHowlCooldownSeconds = 0.0;
        if (d.CarrionSiteSeconds < 1.0) d.CarrionSiteSeconds = 1.0;
        if (d.CarrionPlayerKillBonusSeconds < 0.0) d.CarrionPlayerKillBonusSeconds = 0.0;
        if (d.CarrionFlockIntervalSeconds < 2.0) d.CarrionFlockIntervalSeconds = 2.0;
        if (d.CarrionMaxSites < 1) d.CarrionMaxSites = 1;
        if (d.CarrionMaxPerMinute < 1) d.CarrionMaxPerMinute = 1;
        if (d.CarrionChecksPerMinute < 1) d.CarrionChecksPerMinute = 1;
        d.CarrionFlockHeight = Math.Clamp(d.CarrionFlockHeight, 5.0, 60.0);
        d.CarrionFlockHeightJitter = Math.Clamp(d.CarrionFlockHeightJitter, 0.0, d.CarrionFlockHeight - 4.0);
        if (!d.CarrionCircleFull && !d.CarrionCircleSparse && !d.CarrionCircleThin) d.CarrionCircleFull = true;
        d.CarrionCircleSpacingMeters = Math.Clamp(d.CarrionCircleSpacingMeters, 10.0, 300.0);
        d.WildlifeRainMultiplier = Math.Clamp(d.WildlifeRainMultiplier, 0.0, 1.0);
        d.DawnChorusChancePerScan = Math.Clamp(d.DawnChorusChancePerScan, 0.0, 1.0);
        if (d.DawnChorusCooldownSeconds < 0.0) d.DawnChorusCooldownSeconds = 0.0;
        if (d.DawnChorusMinCalls < 1) d.DawnChorusMinCalls = 1;
        if (d.DawnChorusMaxCalls < d.DawnChorusMinCalls) d.DawnChorusMaxCalls = d.DawnChorusMinCalls;
        if (d.DawnChorusMinGapSeconds < 0.2) d.DawnChorusMinGapSeconds = 0.2;
        if (d.DawnChorusMaxGapSeconds < d.DawnChorusMinGapSeconds) d.DawnChorusMaxGapSeconds = d.DawnChorusMinGapSeconds;
        if (d.DawnChorusMinDistance < 5.0) d.DawnChorusMinDistance = 5.0;
        if (d.DawnChorusMaxDistance < d.DawnChorusMinDistance) d.DawnChorusMaxDistance = d.DawnChorusMinDistance;
        d.CarrionScatterRadius = Math.Clamp(d.CarrionScatterRadius, 5.0, 200.0);
        d.CarrionScatterQuietSeconds = Math.Clamp(d.CarrionScatterQuietSeconds, 5.0, 600.0);
        if (d.MinForestSectors < 1) d.MinForestSectors = 1;
        if (d.MinForestSectors > 8) d.MinForestSectors = 8;

        // Save before applying the preset, so Config.json keeps the server's own values and a preset never overwrites them on disk
        Save();
        ApplyPreset(d);
        FELog.Write("config loaded, preset=" + d.Preset + ", flock frequency=" + d.FlockFrequency + ", emission strength=" + d.EmissionStrength.ToString());
    }
    
    // Presets overwrite the keys they name. "custom" leaves the file alone. Unknown names are reported and ignored
    static void ApplyPreset(FEConfigData d)
    {
        string name = d.Preset;
        name.ToLower();
        if (name == "custom") return;

        if (name == "quiet")
        {
            d.FlockFrequency = "low";
            d.EmissionStrength = 0.7;
            d.MaxEventsPerMinute = 4;
            d.GunfightMinTriggers = 2;
            d.GunfightMaxTriggers = 3;
            d.GunfightPlayerCooldownSeconds = 45.0;
            d.SilencedShotChance = 0.05;
            return;
        }
        if (name == "atmospheric")
        {
            d.FlockFrequency = "medium";
            d.EmissionStrength = 1.2;
            d.MaxEventsPerMinute = 8;
            d.DawnDuskChanceMultiplier = 2.0;
            d.NightChanceMultiplier = 0.5;
            d.RainChanceMultiplier = 0.5;
            d.GunfightMinTriggers = 3;
            d.GunfightMaxTriggers = 5;
            return;
        }
        if (name == "chaotic")
        {
            d.FlockFrequency = "high";
            d.EmissionStrength = 1.5;
            d.MaxEventsPerMinute = 12;
            d.GunfightMinTriggers = 4;
            d.GunfightMaxTriggers = 7;
            d.GunfightPlayerCooldownSeconds = 15.0;
            d.SilencedShotChance = 0.2;
            d.GunfireChecksPerMinute = 360;
            return;
        }

        Print("[ForestEncounters] unknown Preset '" + d.Preset + "', using the values in Config.json");
    }

    static void Save()
    {
        if (!GetGame().IsServer()) return;
        JsonFileLoader<FEConfigData>.JsonSaveFile(FILE_PATH, Get());
    }
}

class FELog
{
    static const string LOG_PATH = "$profile:ForestEncounters\\Debug.log";

    static void Write(string msg)
    {
        if (!FEConfig.Get().DebugLogging) return;

        string line = "[ForestEncounters] " + msg;
        Print(line);

        if (!GetGame().IsServer()) return;
        FileHandle file = OpenFile(LOG_PATH, FileMode.APPEND);
        if (file != 0)
        {
            FPrintln(file, line);
            CloseFile(file);
        }
    }
}
