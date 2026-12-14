class FESectorCooldown
{
    vector Position;
    float ExpireTime;
    
    void FESectorCooldown(vector pos, float expireTime)
    {
        Position = pos;
        ExpireTime = expireTime;
    }
}

class FEForestCell
{
    bool HasForest;
    float ExpireTime;

    void FEForestCell(bool hasForest, float expireTime)
    {
        HasForest = hasForest;
        ExpireTime = expireTime;
    }
}

class FECawSequence
{
    vector Position;
    int Remaining;
    int Variant;

    void FECawSequence(vector pos, int count, int variant)
    {
        Position = pos;
        Remaining = count;
        Variant = variant;
    }

    void Next()
    {
        FEManager.Get().PlayCrowCaw(this);
    }
}

class FECarrionOrbit
{
    vector Center;
    float Radius;
    float Angle;
    float AngleStep;
    float Emission;
    float StartMs;
    float EndMs;
    int ParticleId;
    bool Cancelled = false;
    // Ring is slightly oval, set once per formation
    float Stretch = 1.0;
    // Render-only wander, so the birds don't orbit an exact point
    float DriftX = 0;
    float DriftZ = 0;

    void FECarrionOrbit(vector center, float radius, float angle, float angleStep, float emission, float startMs, float endMs, int particleId)
    {
        Center = center;
        Radius = radius;
        Angle = angle;
        AngleStep = angleStep;
        Emission = emission;
        StartMs = startMs;
        EndMs = endMs;
        ParticleId = particleId;
    }

    void Step()
    {
        FEManager.Get().PlayCarrionOrbitStep(this);
    }
}

class FEBushRustle
{
    vector Position;

    void FEBushRustle(vector pos)
    {
        Position = pos;
    }

    void Play()
    {
        FEManager.Get().PlayBushRustle(this);
    }
}

// One client-side alarm cue at an agitated tree. Each cue schedules the next itself, so a cancelled agitation simply stops receiving server cues and the sequence ends on its own
class FEAlarmSequence
{
    vector Position;
    int Kind; // 1 = alarm caw with rustle, 0 = settle call

    void FEAlarmSequence(vector pos, int kind)
    {
        Position = pos;
        Kind = kind;
    }

    void Next()
    {
        FEManager.Get().PlayPreFlushCue(this);
    }
}

class FEGunfight
{
    vector Origin;
    float LastShotMs;
    float NextTriggerMs;
    int TriggersLeft;
    int Misses = 0;
    int ShooterId;

    void FEGunfight(vector origin, float shotMs, int triggers, int shooterId)
    {
        Origin = origin;
        LastShotMs = shotMs;
        TriggersLeft = triggers;
        ShooterId = shooterId;
    }
}

class FELocationLock
{
    vector Origin;
    int OwnerId;

    void FELocationLock(vector origin, int ownerId)
    {
        Origin = origin;
        OwnerId = ownerId;
    }
}

// A flock the server has decided on but not yet flushed. The tree gets alarm caws and rustles first, then commits if its owner keeps moving nearby
class FEPendingFlush
{
    vector TreePos;
    int OwnerId;
    float WindowEndMs;
    float NextCueMs;

    void FEPendingFlush(vector treePos, int ownerId, float windowEndMs)
    {
        TreePos = treePos;
        OwnerId = ownerId;
        WindowEndMs = windowEndMs;
    }
}

class FEManager
{
    static const int FE_MAX_CACHE_CELLS = 256;
    // Compass sectors around a spot. A forest needs trees in enough of them, see FindForestTrees
    static const int FE_FOREST_SECTORS = 8;
    static const float FE_EVENT_WINDOW_MS = 60000.0;

    // Each flock plays a random number of caws, spaced by a random delay (ms).
    // Max gap x 4 gaps keeps the whole sequence within about 1.4 s of the flock triggering
    static const int FE_CAW_MIN_COUNT = 2;
    static const int FE_CAW_MAX_COUNT = 5;
    static const int FE_CAW_MIN_DELAY_MS = 200;
    static const int FE_CAW_MAX_DELAY_MS = 350;

    // Height above tree base where the flock spawns. Above the canopy and ridgelines so birds read against the sky
    static const float FE_FLOCK_HEIGHT = 28.0;
    // Must match the range of FE_Crow_SoundShader in config.cpp
    static const float FE_MAX_CAW_RANGE = 800.0;

    // The server picks one variant per flock and sends it to clients: burst (crows from the canopy), scatter (wide slow spread with ravens and forest crows), raven (a few large, slow birds that peel off the treeline)
    static const int FE_VARIANT_BURST = 0;
    static const int FE_VARIANT_SCATTER = 1;
    static const int FE_VARIANT_RAVEN = 2;
    static const int FE_VARIANT_COUNT = 3;
    // Carrion flocks circle a carcass instead of fleeing. Not in the random pick (FE_VARIANT_COUNT), so only carrion sites send it
    static const int FE_VARIANT_CARRION = 3;
    static const int FE_CARRION_CAW_MIN_COUNT = 2;
    static const int FE_CARRION_CAW_MAX_COUNT = 3;
    static const int FE_CARRION_CAW_MIN_DELAY_MS = 900;
    static const int FE_CARRION_CAW_MAX_DELAY_MS = 1500;
    // Circle styles a carrion flock can use. The server picks one from the enabled CarrionCircle settings and sends it to clients
    static const int FE_CARRION_STYLE_FULL = 0;
    static const int FE_CARRION_STYLE_SPARSE = 1;
    static const int FE_CARRION_STYLE_THIN = 2;
    // Each carcass has one circling formation. A burst is placed every FE_ORBIT_STEP_MS at the next of FE_ORBIT_STEPS points on the ring. It keeps going until the site expires or a scatter clears it
    // One revolution takes FE_ORBIT_STEPS * FE_ORBIT_STEP_MS. The crow LifeTime in carrion_circle.ptc must match it, or part of the ring disappears
    static const int FE_ORBIT_STEPS = 20;
    static const int FE_ORBIT_STEP_MS = 300;
    static const float FE_ORBIT_RADIUS_MIN = 5.5;
    static const float FE_ORBIT_RADIUS_MAX = 10.0;
    static const float FE_ORBIT_DRIFT_MAX = 2.5;
    // The formation never changes height. It widens from FE_ORBIT_START_RADIUS of its full radius over FE_ORBIT_RISE_MS
    static const float FE_ORBIT_RISE_MS = 6000.0;
    static const float FE_ORBIT_START_RADIUS = 0.3;
    // A flock within this distance of an existing orbit extends it instead of starting another
    static const float FE_ORBIT_MATCH_RADIUS = 5.0;
    // Orbits whose centre is this close to a scatter point lift off. Sites are at least CARRION_MERGE_RADIUS (30 m) apart, so this only reaches one site's birds
    static const float FE_SCATTER_CLEAR_RADIUS = 30.0;

    // Bushes rustle around the tree base as the flock bursts out
    static const int FE_RUSTLE_MIN_COUNT = 2;
    static const int FE_RUSTLE_MAX_COUNT = 4;
    static const int FE_RUSTLE_SPREAD_MS = 1500;
    static const float FE_RUSTLE_RADIUS = 10.0;

    // Gunfights running at once. Timing and per-minute limits are in FEConfig
    static const int FE_GUNFIGHT_MAX_CONCURRENT = 4;
    // Location locks kept at once. The oldest is dropped when full, which bounds the per-shot check cost
    static const int FE_LOCATION_LOCK_MAX = 12;

    // A cancelled agitation keeps this long before the same player can agitate again nearby, so walking back and forth can't farm cues
    static const float FE_AGITATION_MEMORY_MS = 60000.0;

    // Client-side alarm cues wait for the server's next send. If no send arrives within this window (commit or settle), the sequence ends on its own
    static const int FE_PRE_FLUSH_FOLLOWUP_MIN_MS = 4000;
    static const int FE_PRE_FLUSH_FOLLOWUP_MAX_MS = 7000;
    // Pending alarm cues within this distance of a committed flock are dropped, so cues don't overlap the burst
    static const float FE_PRE_FLUSH_CANCEL_RADIUS = 35.0;

    private static ref FEManager m_Instance;
    private ref array<ref FESectorCooldown> m_Cooldowns;
    private ref map<int, ref FEForestCell> m_ForestCache;
    // Returned for every spot when the tree detector is off, so the forest gates pass without a query
    private ref FEForestCell m_WoodsEverywhere;
    private ref array<float> m_EventTimes;
    private ref array<ref FECawSequence> m_CawSequences;
    // Circling carrion orbits still running, so a scatter can stop them
    private ref array<ref FECarrionOrbit> m_CarrionOrbits;
    private ref array<ref FEBushRustle> m_Rustles;
    private ref array<ref FEGunfight> m_Gunfights;
    // Gunfire flocks use their own budget so they don't share MaxEventsPerMinute with normal flocks
    private ref array<float> m_GunfireTimes;
    // Every gunfire tree query (hit or miss) is recorded here, so the check cap limits server load
    private ref array<float> m_GunfireCheckTimes;
    // Reused each scan so the player list isn't reallocated every tick
    private ref array<Man> m_ScanPlayers;
    // Reused by the tree queries so they don't allocate arrays on every check
    private ref array<Object> m_TreeScratch;
    private ref array<Object> m_ObjectScratch;
    private ref array<CargoBase> m_CargoScratch;
    // Time (ms) until each shooter can start a new gunfight, keyed by player id
    private ref map<int, float> m_GunfightLockUntil;
    // Time (ms) each player started their current continuous sprint, keyed by player id
    private ref map<int, float> m_SprintStart;
    // Time (ms) before which a player won't get another hint, keyed by player id
    private ref map<int, float> m_HintNextMs;
    // Spots where a gunfight started. New gunfights can't start near them until the owner moves away
    private ref array<ref FELocationLock> m_LocationLocks;
    // Agitations waiting to commit or settle, so the scan tick can check their owners each pass
    private ref array<ref FEPendingFlush> m_PendingFlushes;
    // Alarm cues still scheduled on clients for agitations that may still cancel. A commit cancels nearby ones so cues don't overlap the burst
    private ref array<ref FEAlarmSequence> m_AlarmSequences;
    // Agitations started per minute, so warnings can't be spammed even when they never flush
    private ref array<float> m_PreFlushTimes;
    // Time (ms) each player last agitated a spot, keyed by player id. A cancelled agitation leaves the tree free, but not for this player right away
    private ref map<int, float> m_AgitatedUntil;

    // Counters for the periodic stats line, reset each interval
    int m_Scans = 0;
    int m_SkipSpeed = 0;
    int m_SkipRoll = 0;
    int m_SkipSprint = 0;
    int m_NoForest = 0;
    int m_OnCooldown = 0;
    int m_OverBudget = 0;
    int m_Triggers = 0;
    int m_Gunshots = 0;
    int m_RpcSent = 0;
    int m_GunfightsStarted = 0;
    int m_GunfireTriggers = 0;
    int m_SilencedSkipped = 0;
    int m_GunfightLocked = 0;
    int m_LocationLocked = 0;
    int m_GunfireChecks = 0;
    int m_GunfireCapSkipped = 0;
    int m_PredatorSkipped = 0;
    int m_Agitations = 0;
    int m_PreFlushCommits = 0;
    int m_PreFlushCancels = 0;
    float m_LastStatsTime = 0;

    void FEManager()
    {
        m_Cooldowns = new array<ref FESectorCooldown>;
        m_ForestCache = new map<int, ref FEForestCell>;
        m_WoodsEverywhere = new FEForestCell(true, 0.0);
        m_EventTimes = new array<float>;
        m_CawSequences = new array<ref FECawSequence>;
        m_CarrionOrbits = new array<ref FECarrionOrbit>;
        m_Rustles = new array<ref FEBushRustle>;
        m_Gunfights = new array<ref FEGunfight>;
        m_GunfireTimes = new array<float>;
        m_GunfireCheckTimes = new array<float>;
        m_ScanPlayers = new array<Man>;
        m_TreeScratch = new array<Object>;
        m_ObjectScratch = new array<Object>;
        m_CargoScratch = new array<CargoBase>;
        m_GunfightLockUntil = new map<int, float>;
        m_SprintStart = new map<int, float>;
        m_HintNextMs = new map<int, float>;
        m_LocationLocks = new array<ref FELocationLock>;
        m_PendingFlushes = new array<ref FEPendingFlush>;
        m_AlarmSequences = new array<ref FEAlarmSequence>;
        m_PreFlushTimes = new array<float>;
        m_AgitatedUntil = new map<int, float>;
    }
    
    static FEManager Get()
    {
        if (!m_Instance)
        {
            m_Instance = new FEManager();
        }
        return m_Instance;
    }
    
    // Presets are fixed values, so a typo can't turn flocks off or flood the server. Unknown names fall back to medium
    float GetFrequency(FEConfigData cfg)
    {
        string level = cfg.FlockFrequency;
        level.ToLower();
        if (level == "low") return 0.5;
        if (level == "high") return 2.0;
        return 1.0;
    }

    // --- SERVER SIDE ---
    
    void OnServerTick()
    {
        if (!GetGame().IsServer()) return;

        FEConfigData cfg = FEConfig.Get();
        if (cfg.AdminTestEvents) FEWildlife.Get().RunTestEvent(cfg);
        if (!cfg.EnableBirdFlocks) return;

        CleanupCooldowns();
        CleanupPlayerTimers();
        FlushStats(cfg);
        TickPendingFlushes(cfg);

        m_ScanPlayers.Clear();
        GetGame().GetPlayers(m_ScanPlayers);
        float envMult = GetAmbientEnvironmentMultiplier(cfg);
        float fogBonus = GetFogBonus(cfg);
        int hour = FEWildlife.GetWorldHour();
        FEWildlife.Get().TickCarrion(cfg);

        for (int i = 0; i < m_ScanPlayers.Count(); i++)
        {
            PlayerBase player = PlayerBase.Cast(m_ScanPlayers[i]);
            if (!player || !player.IsAlive() || !player.GetIdentity()) continue;
            m_Scans++;

            float speed = GetVelocity(player).Length();
            int playerId = player.GetIdentity().GetPlayerId();
            float nowMs = GetGame().GetTime();
            bool sprinting = speed >= cfg.SprintSpeed;

            // The sprint clock only runs during continuous sprinting
            if (!sprinting && m_SprintStart.Contains(playerId)) m_SprintStart.Remove(playerId);

            // Wildlife features (owls, wolves, stick snaps) run before the speed gates. Stick snaps check their own speed
            FEWildlife.Get().TickPlayer(player, speed, nowMs, hour, cfg);

            // Loudness tiers. Test mode skips these gates.
            float chanceMult = 1.0;
            if (!cfg.TestMode)
            {
                // Standing still is silent
                if (speed < cfg.StillSpeed)
                {
                    m_SkipSpeed++;
                    continue;
                }

                if (speed < cfg.MinSpeedToTrigger)
                {
                    chanceMult = cfg.SneakChanceMultiplier;
                }
                else if (sprinting)
                {
                    if (!m_SprintStart.Contains(playerId)) m_SprintStart.Set(playerId, nowMs);
                    float sprintMs = nowMs - m_SprintStart.Get(playerId);
                    float minSprintMs = cfg.MinSprintSeconds * 1000.0;
                    if (sprintMs < minSprintMs)
                    {
                        m_SkipSprint++;
                        continue;
                    }
                    chanceMult = cfg.SprintChanceMultiplier;
                }

                // Roll RNG before doing expensive spatial object queries
                float chance = cfg.BaseTriggerChance * GetFrequency(cfg);
                chance = Math.Clamp(chance * chanceMult * envMult + fogBonus, 0.0, 1.0);
                if (Math.RandomFloat01() > chance)
                {
                    m_SkipRoll++;
                    continue;
                }
            }

            // Wolves and bears nearby keep the birds quiet. Checked after the roll, so the area query runs only for rolls that passed
            if (cfg.PredatorsSuppressFlocks && IsPredatorNearby(player.GetPosition(), cfg.PredatorAvoidRadius))
            {
                m_PredatorSkipped++;
                continue;
            }

            string result = TryTriggerNearPosition(player.GetPosition(), playerId);
            if (result == "triggered")
            {
                // Each flock restarts the sprint clock, so the next sprint trigger needs another full MinSprintSeconds
                if (m_SprintStart.Contains(playerId)) m_SprintStart.Remove(playerId);
                SendHint(playerId, cfg, "Birds burst out of the treeline");
            }
            if (cfg.TestMode) FELog.Write("test check " + player.GetPosition().ToString() + ": " + result);
        }

        FEWildlife.Get().EndScan(GetGame().GetTime());
    }
    
    // shooterId is the player who fired, or -1 if unknown. Each shooter can only start a gunfight once per cooldown
    void OnGunshotFired(vector shotPos, bool silenced, int shooterId)
    {
        if (!GetGame().IsServer()) return;

        FEConfigData cfg = FEConfig.Get();
        if (!cfg.EnableBirdFlocks) return;

        m_Gunshots++;

        // Suppressed shots only sometimes count, so they start fewer gunfights
        if (silenced && Math.RandomFloat01() > cfg.SilencedShotChance)
        {
            m_SilencedSkipped++;
            return;
        }

        // A shot close to a recent gunfight joins it. Joining doesn't add flocks, so the fight keeps its planned size
        float nowMs = GetGame().GetTime();
        float quietMs = cfg.GunfightQuietSeconds * 1000.0;
        for (int i = 0; i < m_Gunfights.Count(); i++)
        {
            FEGunfight active = m_Gunfights[i];
            if (nowMs - active.LastShotMs <= quietMs && vector.Distance(shotPos, active.Origin) <= cfg.GunfightJoinRadius)
            {
                active.LastShotMs = nowMs;
                if (cfg.TestMode) FELog.Write("test gunshot joined gunfight at " + active.Origin.ToString());
                return;
            }
        }
        if (shooterId >= 0)
        {
            float lockUntil;
            if (m_GunfightLockUntil.Find(shooterId, lockUntil) && nowMs < lockUntil)
            {
                m_GunfightLocked++;
                return;
            }
        }
        if (cfg.EnableLocationCooldown)
        {
            PruneLocationLocks(cfg);
            if (IsLocationLocked(shotPos, cfg))
            {
                m_LocationLocked++;
                if (cfg.TestMode) FELog.Write("test gunshot blocked by location lock at " + shotPos.ToString());
                return;
            }
        }
        if (m_Gunfights.Count() >= FE_GUNFIGHT_MAX_CONCURRENT) return;
        if (shooterId >= 0) m_GunfightLockUntil.Set(shooterId, nowMs + cfg.GunfightPlayerCooldownSeconds * 1000.0);
        if (cfg.EnableLocationCooldown && shooterId >= 0) AddLocationLock(shotPos, shooterId);

        int triggers = Math.RandomIntInclusive(cfg.GunfightMinTriggers, cfg.GunfightMaxTriggers);
        FEGunfight fight = new FEGunfight(shotPos, nowMs, triggers, shooterId);
        fight.NextTriggerMs = nowMs + cfg.GunfightFirstFlockDelayMs;
        m_Gunfights.Insert(fight);
        m_GunfightsStarted++;

        // One short burst of urgent caws near the shot before the first flock, so the gunfire doesn't jump straight to birds. Later flocks in the fight are unchanged
        if (cfg.EnableGunfirePreAlarm && cfg.GunfirePreAlarmDelayMs < cfg.GunfightFirstFlockDelayMs)
        {
            float alarmDelay = Math.Clamp(cfg.GunfirePreAlarmDelayMs, 0.0, cfg.GunfightFirstFlockDelayMs - 50.0);
            GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(this.FE_GunfirePreAlarm, alarmDelay, false, shotPos, shooterId);
        }

        FELog.Write("gunfight started at " + shotPos.ToString() + " flocks=" + triggers);
    }

    // Sends the gunfight pre-alarm to players who can hear the shot: one urgent caw from the woods nearest it. Fire and forget, no state to track
    void FE_GunfirePreAlarm(vector shotPos, int shooterId)
    {
        if (!GetGame().IsServer()) return;

        FEConfigData cfg = FEConfig.Get();
        if (!cfg.EnableBirdFlocks || !cfg.EnableGunfirePreAlarm) return;

        // Place the alarm near the nearest tree to the shot, so it reads as coming from the woods, not thin air
        vector alarmPos = shotPos;
        if (cfg.EnableTreeDetector)
        {
            array<Object> trees = new array<Object>;
            GetGame().GetObjectsAtPosition3D(shotPos, cfg.GunshotMaxDistance + 10.0, trees, m_CargoScratch);
            float nearest = 0.0;
            int bestIndex = -1;
            for (int t = 0; t < trees.Count(); t++)
            {
                Object obj = trees[t];
                if (!obj || !(obj.IsInherited(TreeHard) || obj.IsInherited(TreeSoft))) continue;
                float dist = vector.Distance(shotPos, obj.GetPosition());
                if (bestIndex >= 0 && dist >= nearest) continue;
                bestIndex = t;
                nearest = dist;
            }
            if (bestIndex >= 0) alarmPos = trees[bestIndex].GetPosition();
        }

        // One caw, then silence until the first flock lands. chain=false keeps this a single isolated cue with no client-side follow-ups
        BroadcastPreFlush(alarmPos, 1, cfg, false);
        FELog.Write("gunfire pre-alarm at " + alarmPos.ToString());
    }

    // Drops locks whose owner left, died, or moved at least LocationResetDistance from the spot
    private void PruneLocationLocks(FEConfigData cfg)
    {
        if (m_LocationLocks.Count() == 0) return;
        array<Man> players = new array<Man>;
        GetGame().GetPlayers(players);
        for (int i = m_LocationLocks.Count() - 1; i >= 0; i--)
        {
            FELocationLock spot = m_LocationLocks[i];
            PlayerBase owner = null;
            for (int p = 0; p < players.Count(); p++)
            {
                PlayerBase candidate = PlayerBase.Cast(players[p]);
                if (candidate && candidate.GetIdentity() && candidate.GetIdentity().GetPlayerId() == spot.OwnerId)
                {
                    owner = candidate;
                    break;
                }
            }
            if (!owner || !owner.IsAlive() || vector.Distance(owner.GetPosition(), spot.Origin) >= cfg.LocationResetDistance)
                m_LocationLocks.Remove(i);
        }
    }

    private bool IsLocationLocked(vector pos, FEConfigData cfg)
    {
        for (int i = 0; i < m_LocationLocks.Count(); i++)
        {
            if (vector.Distance(pos, m_LocationLocks[i].Origin) <= cfg.LocationCooldownRadius) return true;
        }
        return false;
    }

    private void AddLocationLock(vector pos, int ownerId)
    {
        if (m_LocationLocks.Count() >= FE_LOCATION_LOCK_MAX) m_LocationLocks.Remove(0);
        m_LocationLocks.Insert(new FELocationLock(pos, ownerId));
    }

    string TryTriggerNearPosition(vector originPos, int playerId = -1)
    {
        FEConfigData cfg = FEConfig.Get();
        if (IsOnCooldown(originPos, cfg.SectorGridSize))
        {
            m_OnCooldown++;
            return "cooldown";
        }
        if (!HasEventBudget(m_EventTimes, cfg.MaxEventsPerMinute))
        {
            m_OverBudget++;
            return "event budget used";
        }

        if (!cfg.EnableTreeDetector) return TriggerWithoutTreeDetector(originPos, cfg);

        // Trees are queried fresh so the flock starts from a tree that exists right now, not a cached one
        m_TreeScratch.Clear();
        if (!FindForestTrees(originPos, cfg.ForestCheckRadius, cfg.MinTreesForForest, cfg.MinForestSectors, m_TreeScratch))
        {
            m_NoForest++;
            return "no forest (trees=" + m_TreeScratch.Count() + ")";
        }

        // Nearest tree to the player that is not in a sector cooldown. Cooled trees are skipped, so the flock falls back to the next nearest
        int treeIndex = FindNearestTreeIndex(m_TreeScratch, originPos, cfg.SectorGridSize);
        if (treeIndex < 0)
        {
            m_OnCooldown++;
            return "cooldown";
        }
        vector treePos = m_TreeScratch[treeIndex].GetPosition();

        // The woods often react before the birds flush. An agitation costs no flock budget and leaves the tree free if it settles away
        if (cfg.EnablePreFlushWarnings && TryStartAgitation(treePos, playerId, cfg)) return "agitated";

        vector spawnPos = treePos + Vector(0, FE_FLOCK_HEIGHT, 0); // Above the canopy so the flock shows over the treeline

        RecordEvent(m_EventTimes);
        float cooldown = cfg.SectorCooldownSeconds / GetFrequency(cfg);
        if (cfg.TestMode) cooldown = cfg.TestCooldownSeconds;
        AddCooldown(treePos, cooldown);
        m_Triggers++;
        EmitFlock(spawnPos, cfg, "ambient trees=" + m_TreeScratch.Count());
        return "triggered";
    }

    // Starts an agitation at the tree that would host the flock. Returns false when the caps are full or the roll says flush now, so the caller falls through to an instant flock
    private bool TryStartAgitation(vector treePos, int playerId, FEConfigData cfg)
    {
        if (m_PendingFlushes.Count() >= cfg.PreFlushMaxActive) return false;
        if (!HasEventBudget(m_PreFlushTimes, cfg.PreFlushMaxPerMinute)) return false;

        // The same player can't agitate the same spot twice in a row right away. A cancelled agitation leaves the tree free for everyone else
        float nowMs = GetGame().GetTime();
        float memoryUntil;
        if (playerId >= 0 && m_AgitatedUntil.Find(playerId, memoryUntil) && nowMs < memoryUntil) return false;

        // Not every passed roll gets warnings. Some flush straight away, so the pattern never becomes predictable
        if (Math.RandomFloat01() > cfg.PreFlushProbability) return false;

        RecordEvent(m_PreFlushTimes);
        if (playerId >= 0) m_AgitatedUntil.Set(playerId, nowMs + FE_AGITATION_MEMORY_MS);

        float windowEndMs = nowMs + cfg.PreFlushWindowSeconds * 1000.0;
        FEPendingFlush pending = new FEPendingFlush(treePos, playerId, windowEndMs);
        m_PendingFlushes.Insert(pending);
        m_Agitations++;
        FELog.Write("agitation at " + treePos.ToString() + " owner=" + playerId);

        // First cue now, the rest scheduled from each client. Gaps tighten as the window runs down, so urgency builds
        BroadcastPreFlush(pending.TreePos, 1, cfg);
        pending.NextCueMs = nowMs + GetAgitationGapMs(pending, cfg);
        return true;
    }

    // Cues get denser through the window: the gap shrinks from full range at the start to a fraction of it near the end
    private float GetAgitationGapMs(FEPendingFlush pending, FEConfigData cfg)
    {
        float nowMs = GetGame().GetTime();
        float progress = Math.Clamp((nowMs - (pending.WindowEndMs - cfg.PreFlushWindowSeconds * 1000.0)) / (cfg.PreFlushWindowSeconds * 1000.0), 0.0, 1.0);
        float minGap = cfg.PreFlushCueMinGapSeconds * Math.Lerp(1.0, 0.5, progress) * 1000.0;
        float maxGap = cfg.PreFlushCueMaxGapSeconds * Math.Lerp(1.0, 0.5, progress) * 1000.0;
        return Math.RandomFloat(minGap, maxGap);
    }

    // Called every scan. Commits the flush when the window ends with its owner still moving nearby, settles it away otherwise
    private void TickPendingFlushes(FEConfigData cfg)
    {
        if (m_PendingFlushes.Count() == 0) return;

        float nowMs = GetGame().GetTime();
        for (int i = m_PendingFlushes.Count() - 1; i >= 0; i--)
        {
            FEPendingFlush pending = m_PendingFlushes[i];
            PlayerBase owner = FindPlayerById(pending.OwnerId);

            // Owner gone, dead or too far: the danger passed. The tree stays free and the cues settle away
            if (!owner || !owner.IsAlive() || vector.Distance(owner.GetPosition(), pending.TreePos) > cfg.PreFlushCancelRadius)
            {
                m_PendingFlushes.Remove(i);
                m_PreFlushCancels++;
                BroadcastPreFlush(pending.TreePos, 0, cfg); // kind 0 = settle cue: one lone distant call, so the quiet reads as the danger passing
                FELog.Write("agitation settled at " + pending.TreePos.ToString());
                continue;
            }

            if (nowMs < pending.NextCueMs) continue;

            if (nowMs >= pending.WindowEndMs)
            {
                // Window over with the owner still nearby: commit the flock at the agitated tree
                m_PendingFlushes.Remove(i);
                m_PreFlushCommits++;
                vector spawnPos = pending.TreePos + Vector(0, FE_FLOCK_HEIGHT, 0);
                RecordEvent(m_EventTimes);
                float cooldown = cfg.SectorCooldownSeconds / GetFrequency(cfg);
                if (cfg.TestMode) cooldown = cfg.TestCooldownSeconds;
                AddCooldown(pending.TreePos, cooldown);
                m_Triggers++;
                EmitFlock(spawnPos, cfg, "pre-flush committed");
                continue;
            }

            BroadcastPreFlush(pending.TreePos, 1, cfg);
            pending.NextCueMs = nowMs + GetAgitationGapMs(pending, cfg);
        }
    }
    
    // Tree detector off: the flock starts from a random point within ForestCheckRadius of the player, at ground level plus FE_FLOCK_HEIGHT. No tree query runs
    private string TriggerWithoutTreeDetector(vector originPos, FEConfigData cfg)
    {
        float angle = Math.RandomFloat(0, Math.PI2);
        float dist = Math.RandomFloat(0.0, cfg.ForestCheckRadius);
        vector groundPos = originPos + Vector(Math.Cos(angle) * dist, 0, Math.Sin(angle) * dist);
        groundPos[1] = GetGame().SurfaceY(groundPos[0], groundPos[2]);
        if (IsOnCooldown(groundPos, cfg.SectorGridSize))
        {
            m_OnCooldown++;
            return "cooldown";
        }

        RecordEvent(m_EventTimes);
        float cooldown = cfg.SectorCooldownSeconds / GetFrequency(cfg);
        if (cfg.TestMode) cooldown = cfg.TestCooldownSeconds;
        AddCooldown(groundPos, cooldown);
        m_Triggers++;
        EmitFlock(groundPos + Vector(0, FE_FLOCK_HEIGHT, 0), cfg, "ambient no detector");
        return "triggered";
    }

    // Logs counts since the last flush so a quiet log still shows the scanner is running
    private void FlushStats(FEConfigData cfg)
    {
        float now = GetGame().GetTime();
        float elapsedMs = now - m_LastStatsTime;
        float intervalMs = cfg.StatsIntervalSeconds * 1000.0;
        if (elapsedMs < intervalMs) return;
        m_LastStatsTime = now;

        string msg = "stats:";
        msg += " scans=" + m_Scans;
        msg += " skipSpeed=" + m_SkipSpeed;
        msg += " skipRoll=" + m_SkipRoll;
        msg += " skipSprint=" + m_SkipSprint;
        msg += " noForest=" + m_NoForest;
        msg += " cooldown=" + m_OnCooldown;
        msg += " overBudget=" + m_OverBudget;
        msg += " triggers=" + m_Triggers;
        msg += " gunshots=" + m_Gunshots;
        msg += " gunfightsStarted=" + m_GunfightsStarted;
        msg += " gunfightsActive=" + m_Gunfights.Count();
        msg += " gunfireTriggers=" + m_GunfireTriggers;
        msg += " silencedSkipped=" + m_SilencedSkipped;
        msg += " gunfightLocked=" + m_GunfightLocked;
        msg += " locationLocked=" + m_LocationLocked;
        msg += " gunfireChecks=" + m_GunfireChecks;
        msg += " gunfireCapSkipped=" + m_GunfireCapSkipped;
        msg += " predatorSkipped=" + m_PredatorSkipped;
        msg += " agitations=" + m_Agitations;
        msg += " preFlushCommits=" + m_PreFlushCommits;
        msg += " preFlushCancels=" + m_PreFlushCancels;
        msg += FEWildlife.Get().TakeStats();
        msg += " rpcsSent=" + m_RpcSent;
        FELog.Write(msg);

        m_Scans = 0;
        m_SkipSpeed = 0;
        m_SkipRoll = 0;
        m_SkipSprint = 0;
        m_NoForest = 0;
        m_OnCooldown = 0;
        m_OverBudget = 0;
        m_Triggers = 0;
        m_Gunshots = 0;
        m_RpcSent = 0;
        m_GunfightsStarted = 0;
        m_GunfireTriggers = 0;
        m_SilencedSkipped = 0;
        m_GunfightLocked = 0;
        m_LocationLocked = 0;
        m_GunfireChecks = 0;
        m_GunfireCapSkipped = 0;
        m_PredatorSkipped = 0;
        m_Agitations = 0;
        m_PreFlushCommits = 0;
        m_PreFlushCancels = 0;
    }

    // Grid key for a position. Shared by the forest cache and the wildlife per-player cell tracking
    int GetCellKey(vector pos, float gridSize)
    {
        int cx = Math.Floor(pos[0] / gridSize);
        int cz = Math.Floor(pos[2] / gridSize);
        return (cx + 1000) * 10000 + (cz + 1000);
    }

    FEForestCell GetForestCell(vector pos, FEConfigData cfg)
    {
        if (!cfg.EnableTreeDetector) return m_WoodsEverywhere;

        int key = GetCellKey(pos, cfg.SectorGridSize);
        float now = GetGame().GetTime();

        if (m_ForestCache.Contains(key))
        {
            FEForestCell cached = m_ForestCache.Get(key);
            if (now < cached.ExpireTime) return cached;
        }

        if (m_ForestCache.Count() >= FE_MAX_CACHE_CELLS)
            m_ForestCache.Clear();

        array<Object> trees = new array<Object>;
        bool hasForest = FindForestTrees(pos, cfg.ForestCheckRadius, cfg.MinTreesForForest, cfg.MinForestSectors, trees);
        float cacheMs = cfg.ForestCacheSeconds * 1000.0;
        FEForestCell cell = new FEForestCell(hasForest, now + cacheMs);

        m_ForestCache.Set(key, cell);
        return cell;
    }

    bool HasEventBudget(array<float> eventTimes, int maxPerMinute)
    {
        float now = GetGame().GetTime();
        for (int i = eventTimes.Count() - 1; i >= 0; i--)
        {
            if (now - eventTimes[i] >= FE_EVENT_WINDOW_MS)
                eventTimes.Remove(i);
        }
        return eventTimes.Count() < maxPerMinute;
    }

    void RecordEvent(array<float> eventTimes)
    {
        eventTimes.Insert(GetGame().GetTime());
    }

    // A forest needs enough trees within the radius, and they must reach minSectors of the compass sectors around pos. That rejects the edge of a forest, where trees sit on one side only
    private bool FindForestTrees(vector pos, float radius, int minTrees, int minSectors, out array<Object> outTrees)
    {
        m_ObjectScratch.Clear();
        m_CargoScratch.Clear();
        GetGame().GetObjectsAtPosition3D(pos, radius, m_ObjectScratch, m_CargoScratch);

        int sectorMask = 0;
        for (int i = 0; i < m_ObjectScratch.Count(); i++)
        {
            Object obj = m_ObjectScratch[i];
            if (!obj) continue;
            
            if (obj.IsInherited(TreeHard) || obj.IsInherited(TreeSoft))
            {
                outTrees.Insert(obj);
                vector treePos = obj.GetPosition();
                float bearing = Math.Atan2(treePos[2] - pos[2], treePos[0] - pos[0]) + Math.PI;
                int sector = Math.Floor(bearing / (Math.PI2 / FE_FOREST_SECTORS));
                if (sector >= FE_FOREST_SECTORS) sector = FE_FOREST_SECTORS - 1;
                sectorMask = sectorMask | (1 << sector);
            }
        }
        
        int coveredSectors = 0;
        for (int s = 0; s < FE_FOREST_SECTORS; s++)
        {
            if ((sectorMask & (1 << s)) != 0) coveredSectors++;
        }

        return outTrees.Count() >= minTrees && coveredSectors >= minSectors;
    }

    // Index of the nearest tree to origin. A cooldownRadius above zero skips trees inside an active sector cooldown. Returns -1 when no tree qualifies
    private int FindNearestTreeIndex(array<Object> trees, vector origin, float cooldownRadius)
    {
        int nearestIndex = -1;
        float nearest = 0.0;
        for (int t = 0; t < trees.Count(); t++)
        {
            vector candidate = trees[t].GetPosition();
            float candidateDist = vector.Distance(origin, candidate);
            // Cooldown is only checked for trees that would beat the current nearest, which keeps the cooldown list scan rare
            if (nearestIndex >= 0 && candidateDist >= nearest) continue;
            if (cooldownRadius > 0.0 && IsOnCooldown(candidate, cooldownRadius)) continue;

            nearestIndex = t;
            nearest = candidateDist;
        }
        return nearestIndex;
    }
    
    private bool IsOnCooldown(vector pos, float gridRadius)
    {
        for (int i = 0; i < m_Cooldowns.Count(); i++)
        {
            if (vector.Distance(pos, m_Cooldowns[i].Position) < gridRadius)
                return true;
        }
        return false;
    }
    
    private void AddCooldown(vector pos, float durationSec)
    {
        float expire = GetGame().GetTime() + (durationSec * 1000.0);
        m_Cooldowns.Insert(new FESectorCooldown(pos, expire));
    }
    
    private void CleanupCooldowns()
    {
        float now = GetGame().GetTime();
        for (int i = m_Cooldowns.Count() - 1; i >= 0; i--)
        {
            if (now >= m_Cooldowns[i].ExpireTime)
            {
                m_Cooldowns.Remove(i);
            }
        }
    }
    
    // Drops expired per-player timers so the maps don't keep an entry for every player who has ever fired or been hinted
    private void CleanupPlayerTimers()
    {
        float now = GetGame().GetTime();
        CleanupExpiredTimers(m_GunfightLockUntil, now);
        CleanupExpiredTimers(m_HintNextMs, now);
        CleanupExpiredTimers(m_AgitatedUntil, now);
    }

    private void CleanupExpiredTimers(map<int, float> timers, float now)
    {
        array<int> expired = new array<int>;
        for (int i = 0; i < timers.Count(); i++)
        {
            if (now >= timers.GetElement(i)) expired.Insert(timers.GetKey(i));
        }
        for (int e = 0; e < expired.Count(); e++)
        {
            timers.Remove(expired[e]);
        }
    }

    // Scales the ambient chance by time of day, season and rain. Gunfire is not affected
    private float GetAmbientEnvironmentMultiplier(FEConfigData cfg)
    {
        float mult = 1.0;

        int year;
        int month;
        int day;
        int hour;
        int minute;
        GetGame().GetWorld().GetDate(year, month, day, hour, minute);
        if ((hour >= 5 && hour <= 7) || (hour >= 18 && hour <= 20)) mult *= cfg.DawnDuskChanceMultiplier;
        else if (hour >= 21 || hour <= 4) mult *= cfg.NightChanceMultiplier;

        if (month == 12 || month <= 2) mult *= cfg.WinterChanceMultiplier;
        else if (month >= 6 && month <= 8) mult *= cfg.SummerChanceMultiplier;

        if (GetGame().GetWeather())
        {
            float rain = Math.Clamp(GetGame().GetWeather().GetRain().GetActual(), 0.0, 1.0);
            mult *= Math.Lerp(1.0, cfg.RainChanceMultiplier, rain);
        }
        return mult;
    }

    // Fog adds to the chance instead of multiplying it, so foggy nights don't cancel out the other reductions
    private float GetFogBonus(FEConfigData cfg)
    {
        if (!GetGame().GetWeather()) return 0.0;
        float fog = Math.Clamp(GetGame().GetWeather().GetFog().GetActual(), 0.0, 1.0);
        return cfg.FogChanceBonus * fog;
    }

    // True if a living wolf or bear is within radius of pos
    private bool IsPredatorNearby(vector pos, float radius)
    {
        array<Object> nearby = new array<Object>;
        array<CargoBase> proxyCargos = new array<CargoBase>;
        GetGame().GetObjectsAtPosition3D(pos, radius, nearby, proxyCargos);

        for (int i = 0; i < nearby.Count(); i++)
        {
            Object obj = nearby[i];
            if (!obj) continue;
            if (!obj.IsInherited(Animal_CanisLupus) && !obj.IsInherited(Animal_UrsusArctos)) continue;

            EntityAI animal = EntityAI.Cast(obj);
            if (animal && animal.IsAlive()) return true;
        }
        return false;
    }

    private PlayerBase FindPlayerById(int playerId)
    {
        array<Man> players = new array<Man>;
        GetGame().GetPlayers(players);
        for (int i = 0; i < players.Count(); i++)
        {
            PlayerBase player = PlayerBase.Cast(players[i]);
            if (player && player.GetIdentity() && player.GetIdentity().GetPlayerId() == playerId) return player;
        }
        return null;
    }

    // Sends one short notification to the player who caused a flock. Off unless PlayerHints is on, at most once per PlayerHintCooldownSeconds
    private void SendHint(int playerId, FEConfigData cfg, string text)
    {
        if (!cfg.PlayerHints || playerId < 0) return;

        float nowMs = GetGame().GetTime();
        float nextAllowed;
        if (m_HintNextMs.Find(playerId, nextAllowed) && nowMs < nextAllowed) return;

        PlayerBase target = FindPlayerById(playerId);
        if (!target) return;
        m_HintNextMs.Set(playerId, nowMs + cfg.PlayerHintCooldownSeconds * 1000.0);

        ScriptRPC rpc = new ScriptRPC();
        rpc.Write(text);
        rpc.Send(target, FERPC.HINT, true, target.GetIdentity());
    }

    // Called every GunfightTickMs. Each gunfight plays its next flock once its gap is up
    void OnGunfightTick()
    {
        if (!GetGame().IsServer()) return;
        if (m_Gunfights.Count() == 0) return;

        FEConfigData cfg = FEConfig.Get();
        if (!cfg.EnableBirdFlocks) return;

        float nowMs = GetGame().GetTime();
        float quietMs = cfg.GunfightQuietSeconds * 1000.0;
        for (int i = m_Gunfights.Count() - 1; i >= 0; i--)
        {
            FEGunfight fight = m_Gunfights[i];

            // No recent shots means the fight is over, so any flocks still planned are dropped
            if (nowMs - fight.LastShotMs > quietMs)
            {
                m_Gunfights.Remove(i);
                continue;
            }

            if (nowMs < fight.NextTriggerMs) continue;

            if (TryGunfireTrigger(fight.Origin, cfg))
            {
                fight.TriggersLeft--;
                fight.Misses = 0;
                fight.NextTriggerMs = nowMs + GetGunfightGapMs(cfg);
                SendHint(fight.ShooterId, cfg, "Gunfire startled the birds in the woods");
            }
            else
            {
                fight.Misses++;
                fight.NextTriggerMs = nowMs + cfg.GunfightRetryDelayMs;
            }

            if (fight.TriggersLeft <= 0 || fight.Misses >= cfg.GunfightMaxMisses)
            {
                m_Gunfights.Remove(i);
            }
        }
    }

    private float GetGunfightGapMs(FEConfigData cfg)
    {
        return Math.RandomFloat(cfg.GunfightMinGapSeconds, cfg.GunfightMaxGapSeconds) * 1000.0;
    }

    // Gunfire picks a random point in range of the shooter and needs woods there. It skips the sector cooldown and uses its own budget
    private bool TryGunfireTrigger(vector origin, FEConfigData cfg)
    {
        float angle = Math.RandomFloat(0, Math.PI2);
        float dist = Math.RandomFloat(cfg.GunshotMinDistance, cfg.GunshotMaxDistance);
        vector checkPos = origin + Vector(Math.Cos(angle) * dist, 0, Math.Sin(angle) * dist);
        checkPos[1] = GetGame().SurfaceY(checkPos[0], checkPos[2]);

        if (!HasEventBudget(m_GunfireTimes, cfg.GunfireMaxPerMinute))
        {
            m_OverBudget++;
            return false;
        }

        // Tree detector off: the random point is the flock's start, so no tree query runs and the check cap doesn't apply
        if (!cfg.EnableTreeDetector)
        {
            RecordEvent(m_GunfireTimes);
            m_GunfireTriggers++;
            EmitFlock(checkPos + Vector(0, FE_FLOCK_HEIGHT, 0), cfg, "gunfire no detector");
            return true;
        }

        // Every check costs a tree query, hit or miss, so checks get their own per-minute cap
        if (!HasEventBudget(m_GunfireCheckTimes, cfg.GunfireChecksPerMinute))
        {
            m_GunfireCapSkipped++;
            return false;
        }
        RecordEvent(m_GunfireCheckTimes);
        m_GunfireChecks++;

        // Trees are queried directly (not cached) so each gunfire check sees the current area
        array<Object> trees = new array<Object>;
        if (!FindForestTrees(checkPos, cfg.ForestCheckRadius, cfg.MinTreesForForest, cfg.MinForestSectors, trees))
        {
            m_NoForest++;
            if (cfg.TestMode) FELog.Write("test gunfire check " + checkPos.ToString() + ": no forest");
            return false;
        }

        // The flock starts from the tree nearest the shooter that lies inside the gunshot min and max range, so it reads as coming from the nearby woods
        int treeIndex = -1;
        float nearest = 0.0;
        for (int t = 0; t < trees.Count(); t++)
        {
            float treeDist = vector.Distance(origin, trees[t].GetPosition());
            if (treeDist < cfg.GunshotMinDistance || treeDist > cfg.GunshotMaxDistance) continue;
            if (treeIndex >= 0 && treeDist >= nearest) continue;
            treeIndex = t;
            nearest = treeDist;
        }
        if (treeIndex < 0) return false;
        vector treePos = trees[treeIndex].GetPosition();

        vector spawnPos = treePos + Vector(0, FE_FLOCK_HEIGHT, 0);
        RecordEvent(m_GunfireTimes);
        m_GunfireTriggers++;
        EmitFlock(spawnPos, cfg, "gunfire trees=" + trees.Count());
        return true;
    }

    // Test hooks for FEWildlife.RunTestEvent. They skip the caps and the probability roll so an admin can audition the warning on demand
    void TestBroadcastPreFlush(vector pos, int kind, FEConfigData cfg, bool chain = true)
    {
        BroadcastPreFlush(pos, kind, cfg, chain);
    }

    void TestStartAgitation(vector treePos, int playerId, FEConfigData cfg)
    {
        float nowMs = GetGame().GetTime();
        float windowEndMs = nowMs + cfg.PreFlushWindowSeconds * 1000.0;
        FEPendingFlush pending = new FEPendingFlush(treePos, playerId, windowEndMs);
        m_PendingFlushes.Insert(pending);
        m_Agitations++;
        BroadcastPreFlush(treePos, 1, cfg);
        pending.NextCueMs = nowMs + GetAgitationGapMs(pending, cfg);
        FELog.Write("test agitation at " + treePos.ToString() + " owner=" + playerId);
    }

    // Sends one alarm cue (kind 1) or the settle cue (kind 0) to players who can hear the tree. When chain is true each client schedules its own follow-up cues until the server stops sending them, so a cancel needs no extra RPC. Gunfire pre-alarms send chain=false for a single isolated cue
    private int BroadcastPreFlush(vector treePos, int kind, FEConfigData cfg, bool chain = true)
    {
        float reachMeters = Math.Clamp(cfg.NetworkBroadcastRadius, 50.0, FE_MAX_CAW_RANGE);
        array<Man> players = new array<Man>;
        GetGame().GetPlayers(players);

        bool debugLogging = cfg.DebugLogging;
        int sent = 0;
        for (int i = 0; i < players.Count(); i++)
        {
            PlayerBase player = PlayerBase.Cast(players[i]);
            if (!player || !player.GetIdentity()) continue;
            if (vector.Distance(player.GetPosition(), treePos) > reachMeters) continue;

            ScriptRPC rpc = new ScriptRPC();
            rpc.Write(treePos);
            rpc.Write(kind);
            rpc.Write(chain);
            rpc.Write(debugLogging);
            rpc.Send(player, FERPC.PRE_FLUSH, true, player.GetIdentity());
            sent++;
        }
        m_RpcSent += sent;
        return sent;
    }

    // Picks a variant and sends the flock to players in range. Returns how many players were sent the event
    int EmitFlock(vector spawnPos, FEConfigData cfg, string source, int forcedVariant = -1, float remainingMs = 0)
    {
        float reachMeters = Math.Clamp(cfg.NetworkBroadcastRadius, 50.0, FE_MAX_CAW_RANGE);
        int variant = Math.RandomInt(0, FE_VARIANT_COUNT);
        if (forcedVariant >= 0) variant = forcedVariant;
        int circleStyle = FE_CARRION_STYLE_FULL;
        if (variant == FE_VARIANT_CARRION) circleStyle = PickCarrionCircleStyle(cfg);
        int sent = BroadcastBirdEvent(spawnPos, reachMeters, variant, remainingMs, circleStyle);
        m_RpcSent += sent;
        FELog.Write("TRIGGER " + source + " spawn=" + spawnPos.ToString() + " variant=" + variant + " circle=" + circleStyle + " receivers=" + sent);
        return sent;
    }

    // Picks uniformly from the circle styles the server has enabled. Config.Load guarantees at least one is on
    private int PickCarrionCircleStyle(FEConfigData cfg)
    {
        int count = 0;
        if (cfg.CarrionCircleFull) count++;
        if (cfg.CarrionCircleSparse) count++;
        if (cfg.CarrionCircleThin) count++;

        int pick = Math.RandomInt(0, count);
        if (cfg.CarrionCircleFull)
        {
            if (pick == 0) return FE_CARRION_STYLE_FULL;
            pick--;
        }
        if (cfg.CarrionCircleSparse)
        {
            if (pick == 0) return FE_CARRION_STYLE_SPARSE;
            pick--;
        }
        return FE_CARRION_STYLE_THIN;
    }

    private int BroadcastBirdEvent(vector spawnPos, float broadcastRadius, int variant, float remainingMs, int circleStyle)
    {
        array<Man> players = new array<Man>;
        GetGame().GetPlayers(players);
        
        bool debugLogging = FEConfig.Get().DebugLogging;
        float emissionStrength = Math.Clamp(FEConfig.Get().EmissionStrength, FEConfig.EMISSION_MIN, FEConfig.EMISSION_MAX);
        int sent = 0;

        for (int i = 0; i < players.Count(); i++)
        {
            PlayerBase player = PlayerBase.Cast(players[i]);
            if (!player || !player.GetIdentity()) continue;

            if (vector.Distance(player.GetPosition(), spawnPos) <= broadcastRadius)
            {
                ScriptRPC rpc = new ScriptRPC();
                rpc.Write(spawnPos);
                rpc.Write(debugLogging);
                rpc.Write(variant);
                rpc.Write(emissionStrength);
                rpc.Write(remainingMs);
                rpc.Write(circleStyle);
                rpc.Send(player, FERPC.TRIGGER_BIRDS, true, player.GetIdentity());
                sent++;
            }
        }
        return sent;
    }
    
    // --- CLIENT SIDE ---
    
    void PlayBirdEffectsClient(vector spawnPos, bool debugLogging, int variant, float emissionStrength, float remainingMs, int circleStyle)
    {
        if (GetGame().IsDedicatedServer()) return;

        // Clients have no config file, so they take the server's logging flag from each event
        FEConfig.Get().DebugLogging = debugLogging;

        if (variant == FE_VARIANT_CARRION)
        {
            PlayCarrionFeeding(spawnPos, emissionStrength, remainingMs, circleStyle);
            FELog.Write("client carrion flock at " + spawnPos.ToString());
            return;
        }

        // 1. Spawn custom fleeing bird flock particle
        int particleId = ParticleList.FE_FLEEING_BIRDS;
        if (variant == FE_VARIANT_SCATTER) particleId = ParticleList.FE_FLEEING_BIRDS_SCATTER;
        else if (variant == FE_VARIANT_RAVEN) particleId = ParticleList.FE_FLEEING_BIRDS_RAVEN;
        ParticleSource birds = ParticleManager.GetInstance().PlayInWorld(particleId, spawnPos);
        if (birds) birds.ScaleParticleParamFromOriginal(EmitorParam.BIRTH_RATE, Math.Clamp(emissionStrength, FEConfig.EMISSION_MIN, FEConfig.EMISSION_MAX));
        FELog.Write("client flock variant=" + variant + " emission=" + emissionStrength.ToString());

        // Pending alarm cues near this spot end here, so the burst replaces them instead of overlapping
        CancelAlarmSequencesNear(spawnPos);

        // 2. Start a random sequence of caws; the first plays now, the rest are scheduled
        int count = Math.RandomIntInclusive(FE_CAW_MIN_COUNT, FE_CAW_MAX_COUNT);
        FECawSequence seq = new FECawSequence(spawnPos, count, variant);
        m_CawSequences.Insert(seq);
        seq.Next();

        // 3. Bushes rustle near the tree base at staggered times, so the flock reads as fleeing cover
        vector groundPos = spawnPos;
        groundPos[1] = spawnPos[1] - FE_FLOCK_HEIGHT;
        int rustleCount = Math.RandomIntInclusive(FE_RUSTLE_MIN_COUNT, FE_RUSTLE_MAX_COUNT);
        for (int r = 0; r < rustleCount; r++)
        {
            float angle = Math.RandomFloat(0, Math.PI2);
            float dist = Math.RandomFloat(2.0, FE_RUSTLE_RADIUS);
            vector rustlePos = groundPos + Vector(Math.Cos(angle) * dist, 0, Math.Sin(angle) * dist);
            rustlePos[1] = GetGame().SurfaceY(rustlePos[0], rustlePos[2]);

            FEBushRustle rustle = new FEBushRustle(rustlePos);
            m_Rustles.Insert(rustle);
            int rustleDelayMs = Math.RandomInt(0, FE_RUSTLE_SPREAD_MS);
            GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(rustle.Play, rustleDelayMs, false);
        }

        // 4. A tree creak as the flock takes off, so the birds read as startled from the trees
        EffectSound creak = SEffectManager.PlaySound("FE_Takeoff_SoundSet", groundPos);
        if (creak) creak.SetSoundAutodestroy(true);

        FELog.Write("client flock at " + spawnPos.ToString() + " caws=" + count + " variant=" + variant);
    }

    // Client side. One RPC cue per server send: play it now, then schedule the next one a few seconds out when chain is true. When an agitation commits, the flock RPC lands and cancels the pending cues; when it settles, no more cues arrive and the sequence ends quietly
    void PlayPreFlushCueClient(vector treePos, int kind, bool chain, bool debugLogging)
    {
        if (GetGame().IsDedicatedServer()) return;

        FEConfig.Get().DebugLogging = debugLogging;

        // The settle cue is a single lone call. It never schedules follow-ups, so it can't outlive the quiet that caused it
        if (kind == 0)
        {
            if (!FEConfig.Get().PreFlushSettleCue) return;
            EffectSound settle = SEffectManager.PlaySound(GetRandomCrowSoundSet(), treePos + Vector(0, FE_FLOCK_HEIGHT * 0.5, 0));
            if (settle) settle.SetSoundAutodestroy(true);
            FELog.Write("pre-flush settle cue");
            return;
        }

        // Gunfire pre-alarms are single isolated cues with no pending agitation behind them
        if (!chain)
        {
            PlayPreFlushCaw(treePos, false);
            return;
        }

        // Alarm cues chain themselves: each one schedules the next a few seconds out. When an agitation commits, the flock RPC cancels nearby sequences; when it settles, no more server cues arrive and the chain ends on its own
        FEAlarmSequence seq = new FEAlarmSequence(treePos, kind);
        m_AlarmSequences.Insert(seq);
        GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(seq.Next, 0, false);
    }

    // Plays one alarm cue and schedules the next. About half of the chained cues get a soft rustle at the tree base, so the brush reads as stirring before anything flies
    void PlayPreFlushCue(FEAlarmSequence seq)
    {
        m_AlarmSequences.RemoveItem(seq);

        PlayPreFlushCaw(seq.Position, true);

        // The next cue waits for the server's next send. If this was the last one (commit or settle), nothing follows and the chain ends here
        int followUpMs = Math.RandomInt(FE_PRE_FLUSH_FOLLOWUP_MIN_MS, FE_PRE_FLUSH_FOLLOWUP_MAX_MS);
        GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(seq.Next, followUpMs, false);
    }

    // One caw at the tree, with an optional soft rustle nearby. Chained cues rustle about half the time; isolated gunfire pre-alarms never do, so they stay a clean single beat
    private void PlayPreFlushCaw(vector treePos, bool allowRustle)
    {
        vector groundPos = treePos;
        groundPos[1] = GetGame().SurfaceY(groundPos[0], groundPos[2]);

        EffectSound caw = SEffectManager.PlaySound(GetRandomCrowSoundSet(), groundPos + Vector(0, FE_FLOCK_HEIGHT * 0.5, 0));
        if (caw) caw.SetSoundAutodestroy(true);

        if (allowRustle && Math.RandomFloat01() < 0.5)
        {
            float angle = Math.RandomFloat(0, Math.PI2);
            float dist = Math.RandomFloat(2.0, FE_RUSTLE_RADIUS);
            vector rustlePos = groundPos + Vector(Math.Cos(angle) * dist, 0, Math.Sin(angle) * dist);
            rustlePos[1] = GetGame().SurfaceY(rustlePos[0], rustlePos[2]);

            FEBushRustle rustle = new FEBushRustle(rustlePos);
            m_Rustles.Insert(rustle);
            int rustleDelayMs = Math.RandomInt(300, 1500);
            GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(rustle.Play, rustleDelayMs, false);
        }

        FELog.Write("pre-flush alarm cue");
    }

    // Cancels pending alarm cues near a position. Called when the flock commits so cues don't overlap the burst
    private void CancelAlarmSequencesNear(vector pos)
    {
        for (int i = m_AlarmSequences.Count() - 1; i >= 0; i--)
        {
            if (vector.Distance(m_AlarmSequences[i].Position, pos) <= FE_PRE_FLUSH_CANCEL_RADIUS)
            {
                m_AlarmSequences.Remove(i);
            }
        }
    }

    void PlayCrowCaw(FECawSequence seq)
    {
        EffectSound sound = SEffectManager.PlaySound(GetCawSoundSet(seq.Variant), seq.Position);
        if (sound) sound.SetSoundAutodestroy(true);

        seq.Remaining--;
        string soundState = "missing";
        if (sound) soundState = "ok";
        FELog.Write("caw left=" + seq.Remaining + " sound=" + soundState);

        if (seq.Remaining <= 0)
        {
            m_CawSequences.RemoveItem(seq);
            return;
        }

        int delayMs = Math.RandomInt(FE_CAW_MIN_DELAY_MS, FE_CAW_MAX_DELAY_MS);
        if (seq.Variant == FE_VARIANT_CARRION) delayMs = Math.RandomInt(FE_CARRION_CAW_MIN_DELAY_MS, FE_CARRION_CAW_MAX_DELAY_MS);
        GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(seq.Next, delayMs, false);
    }

    // Carrion birds don't flush from the trees, so there is no take-off creak, bush rustle, or flee particle. They call a few times and circle the carcass
    private void PlayCarrionFeeding(vector spawnPos, float emissionStrength, float remainingMs, int circleStyle)
    {
        int count = Math.RandomIntInclusive(FE_CARRION_CAW_MIN_COUNT, FE_CARRION_CAW_MAX_COUNT);
        FECawSequence seq = new FECawSequence(spawnPos, count, FE_VARIANT_CARRION);
        m_CawSequences.Insert(seq);
        seq.Next();

        // One formation per carcass. Later flocks only move its end time, so the circling doesn't restart
        float nowMs = GetGame().GetTime();
        float endMs = nowMs + remainingMs;
        for (int i = 0; i < m_CarrionOrbits.Count(); i++)
        {
            FECarrionOrbit existing = m_CarrionOrbits[i];
            // Matched on the ground plane, because each flock's height is jittered
            vector flatCenter = existing.Center;
            flatCenter[1] = spawnPos[1];
            if (vector.Distance(flatCenter, spawnPos) <= FE_ORBIT_MATCH_RADIUS)
            {
                existing.EndMs = endMs;
                return;
            }
        }

        // Each formation picks its own turn direction, so circles don't all rotate the same way
        float angleStep = Math.PI2 / FE_ORBIT_STEPS;
        if (Math.RandomFloat01() < 0.5) angleStep = -angleStep;
        float radius = Math.RandomFloat(FE_ORBIT_RADIUS_MIN, FE_ORBIT_RADIUS_MAX);
        float startAngle = Math.RandomFloat(0, Math.PI2);
        FECarrionOrbit orbit = new FECarrionOrbit(spawnPos, radius, startAngle, angleStep, emissionStrength, nowMs, endMs, PickCarrionCircleParticle(circleStyle));
        orbit.Stretch = Math.RandomFloat(0.7, 1.3);
        m_CarrionOrbits.Insert(orbit);
        PlayCarrionOrbitStep(orbit);
    }

    private int PickCarrionCircleParticle(int circleStyle)
    {
        if (circleStyle == FE_CARRION_STYLE_SPARSE) return ParticleList.FE_CARRION_CIRCLE_SPARSE;
        if (circleStyle == FE_CARRION_STYLE_THIN) return ParticleList.FE_CARRION_CIRCLE_THIN;
        return ParticleList.FE_CARRION_CIRCLE;
    }

    // Server sends this when a player walks up to a carcass. Circling birds lift off, the flee effect plays at the carcass and ravens call. Birds return after the server's quiet period
    void PlayCarrionScatter(vector pos, bool debugLogging)
    {
        if (GetGame().IsDedicatedServer()) return;

        FEConfig.Get().DebugLogging = debugLogging;
        int cleared = 0;
        for (int i = m_CarrionOrbits.Count() - 1; i >= 0; i--)
        {
            FECarrionOrbit orbit = m_CarrionOrbits[i];
            if (vector.Distance(orbit.Center, pos) > FE_SCATTER_CLEAR_RADIUS) continue;
            orbit.Cancelled = true;
            m_CarrionOrbits.Remove(i);
            cleared++;
        }

        ParticleManager.GetInstance().PlayInWorld(ParticleList.FE_FLEEING_BIRDS, pos);

        FECawSequence seq = new FECawSequence(pos, 2, FE_VARIANT_RAVEN);
        m_CawSequences.Insert(seq);
        seq.Next();

        FELog.Write("carrion scatter at " + pos.ToString() + " orbits=" + cleared);
    }

    void PlayCarrionOrbitStep(FECarrionOrbit orbit)
    {
        if (orbit.Cancelled) return;

        float nowMs = GetGame().GetTime();
        if (nowMs >= orbit.EndMs)
        {
            orbit.Cancelled = true;
            m_CarrionOrbits.RemoveItem(orbit);
            return;
        }

        // Widening eases in and out, so the ring grows without a jump
        float rise = Math.Clamp((nowMs - orbit.StartMs) / FE_ORBIT_RISE_MS, 0.0, 1.0);
        float ease = rise * rise * (3.0 - 2.0 * rise);
        float widen = FE_ORBIT_START_RADIUS + (1.0 - FE_ORBIT_START_RADIUS) * ease;

        // Each burst gets its own angle and radius jitter, and the drift is a slow random walk, so the ring looks loose and uneven
        float angle = orbit.Angle + Math.RandomFloat(-0.15, 0.15);
        float radius = orbit.Radius * widen * Math.RandomFloat(0.75, 1.25);
        orbit.DriftX = Math.Clamp(orbit.DriftX * 0.9 + Math.RandomFloat(-0.6, 0.6), -FE_ORBIT_DRIFT_MAX, FE_ORBIT_DRIFT_MAX);
        orbit.DriftZ = Math.Clamp(orbit.DriftZ * 0.9 + Math.RandomFloat(-0.6, 0.6), -FE_ORBIT_DRIFT_MAX, FE_ORBIT_DRIFT_MAX);
        vector pos = orbit.Center + Vector(Math.Cos(angle) * radius + orbit.DriftX, 0, Math.Sin(angle) * radius * orbit.Stretch + orbit.DriftZ);

        // Each burst is aimed along the ring tangent so the birds travel around the carcass.
        // Yaw is the heading, pitch 90 lays the emitter flat.
        float dir = 1.0;
        if (orbit.AngleStep < 0) dir = -1.0;
        float heading = Math.Atan2(-Math.Sin(angle) * dir, Math.Cos(angle) * dir * orbit.Stretch) * Math.RAD2DEG;
        ParticleSource group = ParticleManager.GetInstance().PlayInWorldEx(orbit.ParticleId, null, pos, Vector(heading, 90, 0), true);
        if (group) group.ScaleParticleParamFromOriginal(EmitorParam.BIRTH_RATE, Math.Clamp(orbit.Emission, FEConfig.EMISSION_MIN, FEConfig.EMISSION_MAX));

        // Speed varies per burst, so the birds don't move at a fixed pace
        orbit.Angle += orbit.AngleStep * Math.RandomFloat(0.6, 1.4);
        GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(orbit.Step, FE_ORBIT_STEP_MS, false);
    }

    void PlayBushRustle(FEBushRustle rustle)
    {
        EffectSound sound = SEffectManager.PlaySound("FE_Bush_SoundSet", rustle.Position);
        if (sound) sound.SetSoundAutodestroy(true);
        m_Rustles.RemoveItem(rustle);
    }

    // Burst uses the vanilla crow calls. Scatter mixes ravens and forest crows. Raven uses only ravens
    string GetCawSoundSet(int variant)
    {
        if (variant == FE_VARIANT_SCATTER)
        {
            if (Math.RandomInt(0, 2) == 0) return GetRandomRavenSoundSet();
            return GetRandomForestCrowSoundSet();
        }
        if (variant == FE_VARIANT_RAVEN || variant == FE_VARIANT_CARRION) return GetRandomRavenSoundSet();
        return GetRandomCrowSoundSet();
    }

    // Three sound variants (pitch and volume) so repeated caws don't sound identical
    string GetRandomCrowSoundSet()
    {
        int variant = Math.RandomIntInclusive(0, 2);
        if (variant == 0) return "FE_Crow_SoundSet_Low";
        if (variant == 1) return "FE_Crow_SoundSet";
        return "FE_Crow_SoundSet_High";
    }

    string GetRandomRavenSoundSet()
    {
        int variant = Math.RandomIntInclusive(0, 2);
        if (variant == 0) return "FE_Raven_SoundSet_Low";
        if (variant == 1) return "FE_Raven_SoundSet";
        return "FE_Raven_SoundSet_High";
    }

    string GetRandomForestCrowSoundSet()
    {
        int variant = Math.RandomIntInclusive(0, 2);
        if (variant == 0) return "FE_ForestCrow_SoundSet_Low";
        if (variant == 1) return "FE_ForestCrow_SoundSet";
        return "FE_ForestCrow_SoundSet_High";
    }

    // Shows the server hint on the client. Dedicated servers have no UI
    void ShowHint(string text)
    {
        if (GetGame().IsDedicatedServer()) return;
        NotificationSystem.AddNotificationExtended(5.0, "Forest Encounters", text);
    }
}
