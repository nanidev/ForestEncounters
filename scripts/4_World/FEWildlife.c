class FEHootSequence
{
	int Kind;
	vector Position;
	int Remaining;
	int GapMinMs;
	int GapMaxMs;

	void FEHootSequence(int kind, vector pos, int count, int gapMinMs, int gapMaxMs)
	{
		Kind = kind;
		Position = pos;
		Remaining = count;
		GapMinMs = gapMinMs;
		GapMaxMs = gapMaxMs;
	}

	void Next()
	{
		FEWildlife.Get().PlayHootStep(this);
	}
}

class FECarrionSite
{
	vector Position;
	float ExpireMs;
	float NextFlockMs;
	// Players inside the scatter radius at the last scan
	ref array<int> Occupants;
	// Birds stay down until this time, set when the area empties
	float ReadyMs = 0;
	// Only a site whose birds have flown has anything to scatter
	bool HasFlocked = false;

	void FECarrionSite(vector pos, float expireMs, float nextFlockMs)
	{
		Position = pos;
		ExpireMs = expireMs;
		NextFlockMs = nextFlockMs;
		Occupants = new array<int>;
	}
}

class FEWildlifeState
{
	float OwlNextMs = 0;
	float WolfNextMs = 0;
	float StickSnapNextMs = 0;
	float ChorusNextMs = 0;
	float SeenMs;

	void FEWildlifeState(float nowMs)
	{
		SeenMs = nowMs;
	}
}

// Night sounds (owls, wolf howls), dawn chorus, forest stick snaps, and scavenger crows over fresh kills
class FEWildlife
{
	static const int KIND_OWL = 0;
	static const int KIND_WOLF = 1;
	static const int KIND_CHORUS = 2;

	// Admin test events are read from this file in the profile folder. See server\test-event.ps1
	static const string TEST_EVENT_PATH = "$profile:ForestEncounters\\test_event.txt";

	static const int WOLF_MIN_HOWLS = 2;
	static const int WOLF_MAX_HOWLS = 3;
	// Each howl turns 120 to 150 degrees from the last, so a pack of three never sounds from one side
	static const float WOLF_MIN_TURN = 2.094;
	static const float WOLF_MAX_TURN = 2.618;
	static const float WOLF_MIN_DIST = 300.0;
	static const float WOLF_MAX_DIST = 500.0;
	static const int WOLF_MIN_ANSWER_MS = 7000;
	static const int WOLF_MAX_ANSWER_MS = 12000;

	static const float CARRION_MERGE_RADIUS = 30.0;
	static const float CARRION_FIRST_FLOCK_MIN_MS = 2000.0;
	static const float CARRION_FIRST_FLOCK_MAX_MS = 6000.0;
	// Flock timing is jittered so the crows don't arrive on a fixed clock
	static const float CARRION_INTERVAL_MIN = 0.8;
	static const float CARRION_INTERVAL_MAX = 1.3;

	// Per-player state is dropped after this long without a scan, so disconnected players don't pile up
	static const float PLAYER_STATE_TTL_MS = 1800000.0;

	private static ref FEWildlife m_Instance;
	private ref map<int, ref FEWildlifeState> m_Players;
	private ref array<ref FECarrionSite> m_Sites;
	private ref array<ref FEHootSequence> m_Sequences;
	private ref array<float> m_CarrionCheckTimes;
	private ref array<float> m_CarrionFlockTimes;
	private ref array<float> m_StickSnapTimes;
	// Reused by the carrion occupancy check each scan
	private ref array<int> m_OccupantScratch;

	int m_Owls = 0;
	int m_WolfPacks = 0;
	int m_DawnChorus = 0;
	int m_CarrionNew = 0;
	int m_CarrionFlocks = 0;
	int m_CarrionScatters = 0;
	int m_CarrionRefreshes = 0;
	int m_StickSnaps = 0;
	int m_TestEvents = 0;

	void FEWildlife()
	{
		m_Players = new map<int, ref FEWildlifeState>;
		m_Sites = new array<ref FECarrionSite>;
		m_Sequences = new array<ref FEHootSequence>;
		m_CarrionCheckTimes = new array<float>;
		m_CarrionFlockTimes = new array<float>;
		m_StickSnapTimes = new array<float>;
		m_OccupantScratch = new array<int>;
	}

	static FEWildlife Get()
	{
		if (!m_Instance)
		{
			m_Instance = new FEWildlife();
		}
		return m_Instance;
	}

	static int GetWorldHour()
	{
		int year;
		int month;
		int day;
		int hour;
		int minute;
		GetGame().GetWorld().GetDate(year, month, day, hour, minute);
		return hour;
	}

	static bool IsNightHour(int hour)
	{
		return hour >= 21 || hour <= 4;
	}

	// --- SERVER SIDE ---

	// Runs once per scan for every alive player, before the speed gates, so standing still still counts
	void TickPlayer(PlayerBase player, float speed, float nowMs, int hour, FEConfigData cfg)
	{
		vector pos = player.GetPosition();
		int playerId = player.GetIdentity().GetPlayerId();
		FEWildlifeState state = GetState(playerId, nowMs);
		float rainMult = GetRainMultiplier(cfg);

		TickStickSnap(state, player, speed, nowMs, rainMult, cfg);

		if (IsNightHour(hour))
		{
			if (cfg.EnableOwls && nowMs >= state.OwlNextMs && Math.RandomFloat01() < cfg.OwlChancePerScan * rainMult)
			{
				TryOwls(state, pos, nowMs, cfg);
			}
			if (cfg.EnableWolfHowls && nowMs >= state.WolfNextMs && Math.RandomFloat01() < cfg.WolfHowlChancePerScan * rainMult)
			{
				TryWolves(state, pos, nowMs, cfg);
			}
		}
		else if (cfg.EnableDawnChorus && IsDawnChorusHour(hour) && nowMs >= state.ChorusNextMs && Math.RandomFloat01() < cfg.DawnChorusChancePerScan * rainMult)
		{
			TryChorus(state, pos, nowMs, cfg);
		}
	}

	// Rain lowers the chance of the woodland calls and snaps. Full rain uses WildlifeRainMultiplier, light rain scales in between
	static float GetRainMultiplier(FEConfigData cfg)
	{
		if (!GetGame().GetWeather()) return 1.0;
		float rain = Math.Clamp(GetGame().GetWeather().GetRain().GetActual(), 0.0, 1.0);
		return Math.Lerp(1.0, cfg.WildlifeRainMultiplier, rain);
	}

	static bool IsDawnChorusHour(int hour)
	{
		return hour >= 5 && hour <= 6;
	}

	// Walking or running in woods can snap a twig under the player. Sneaking is silent. Running rolls more often and carries farther
	private void TickStickSnap(FEWildlifeState state, PlayerBase player, float speed, float nowMs, float rainMult, FEConfigData cfg)
	{
		if (!cfg.EnableStickSnaps) return;
		if (speed < cfg.MinSpeedToTrigger) return;
		if (nowMs < state.StickSnapNextMs) return;
		if (player.IsInVehicle()) return;

		bool running = speed >= cfg.SprintSpeed;
		float chance = cfg.StickSnapWalkChancePerScan * cfg.StickSnapWalkModifier;
		if (running) chance = cfg.StickSnapRunChancePerScan;
		if (Math.RandomFloat01() >= chance * rainMult) return;

		vector pos = player.GetPosition();
		if (!FEManager.Get().GetForestCell(pos, cfg).HasForest) return;
		if (!FEManager.Get().HasEventBudget(m_StickSnapTimes, cfg.StickSnapMaxPerMinute)) return;
		FEManager.Get().RecordEvent(m_StickSnapTimes);

		state.StickSnapNextMs = nowMs + cfg.StickSnapCooldownSeconds * 1000.0;
		m_StickSnaps++;
		BroadcastStickSnap(pos, running, cfg);
	}

	private void TryOwls(FEWildlifeState state, vector pos, float nowMs, FEConfigData cfg)
	{
		if (!FEManager.Get().GetForestCell(pos, cfg).HasForest) return;

		float angle = Math.RandomFloat(0, Math.PI2);
		float dist = Math.RandomFloat(cfg.OwlMinDistance, cfg.OwlMaxDistance);
		vector owlPos = pos + Vector(Math.Cos(angle) * dist, 0, Math.Sin(angle) * dist);
		owlPos[1] = GetGame().SurfaceY(owlPos[0], owlPos[2]);
		if (!FEManager.Get().GetForestCell(owlPos, cfg).HasForest) return;

		int hoots = Math.RandomIntInclusive(cfg.OwlMinHoots, cfg.OwlMaxHoots);
		int gapMinMs = cfg.OwlMinGapSeconds * 1000.0;
		int gapMaxMs = cfg.OwlMaxGapSeconds * 1000.0;
		state.OwlNextMs = nowMs + cfg.OwlCooldownSeconds * 1000.0;
		m_Owls++;
		BroadcastWildlife(KIND_OWL, owlPos, hoots, gapMinMs, gapMaxMs, 0, cfg);
	}

	// A pack is 2 or 3 howls spaced around the player, each answering the last after a few seconds
	private void TryWolves(FEWildlifeState state, vector pos, float nowMs, FEConfigData cfg)
	{
		if (!FEManager.Get().GetForestCell(pos, cfg).HasForest) return;

		state.WolfNextMs = nowMs + cfg.WolfHowlCooldownSeconds * 1000.0;
		m_WolfPacks++;

		int howls = Math.RandomIntInclusive(WOLF_MIN_HOWLS, WOLF_MAX_HOWLS);
		float bearing = Math.RandomFloat(0, Math.PI2);
		int delayMs = 0;
		for (int h = 0; h < howls; h++)
		{
			if (h > 0)
			{
				bearing += Math.RandomFloat(WOLF_MIN_TURN, WOLF_MAX_TURN);
				delayMs += Math.RandomIntInclusive(WOLF_MIN_ANSWER_MS, WOLF_MAX_ANSWER_MS);
			}
			float dist = Math.RandomFloat(WOLF_MIN_DIST, WOLF_MAX_DIST);
			vector howlPos = pos + Vector(Math.Cos(bearing) * dist, 0, Math.Sin(bearing) * dist);
			howlPos[1] = GetGame().SurfaceY(howlPos[0], howlPos[2]);
			BroadcastWildlife(KIND_WOLF, howlPos, 1, 0, 0, delayMs, cfg);
		}
	}

	// Short bursts of songbird-style calls from the trees a little way off. Quiet, so dawn reads as a chorus, not a flock
	private void TryChorus(FEWildlifeState state, vector pos, float nowMs, FEConfigData cfg)
	{
		if (!FEManager.Get().GetForestCell(pos, cfg).HasForest) return;

		float angle = Math.RandomFloat(0, Math.PI2);
		float dist = Math.RandomFloat(cfg.DawnChorusMinDistance, cfg.DawnChorusMaxDistance);
		vector chorusPos = pos + Vector(Math.Cos(angle) * dist, 0, Math.Sin(angle) * dist);
		chorusPos[1] = GetGame().SurfaceY(chorusPos[0], chorusPos[2]);
		if (!FEManager.Get().GetForestCell(chorusPos, cfg).HasForest) return;

		int calls = Math.RandomIntInclusive(cfg.DawnChorusMinCalls, cfg.DawnChorusMaxCalls);
		int gapMinMs = cfg.DawnChorusMinGapSeconds * 1000.0;
		int gapMaxMs = cfg.DawnChorusMaxGapSeconds * 1000.0;
		state.ChorusNextMs = nowMs + cfg.DawnChorusCooldownSeconds * 1000.0;
		m_DawnChorus++;
		BroadcastWildlife(KIND_CHORUS, chorusPos, calls, gapMinMs, gapMaxMs, 0, cfg);
	}

	// An animal, zombie or player died in woods. Crows gather over the spot, longer if a player made the kill. Zombie deaths need CarrionOnZombies
	void OnCreatureKilled(vector deathPos, Object killer, bool isZombie)
	{
		if (!GetGame().IsServer()) return;

		FEConfigData cfg = FEConfig.Get();
		if (!cfg.EnableCarrion) return;
		if (isZombie && !cfg.CarrionOnZombies) return;
		if (!FEManager.Get().HasEventBudget(m_CarrionCheckTimes, cfg.CarrionChecksPerMinute)) return;
		FEManager.Get().RecordEvent(m_CarrionCheckTimes);
		if (cfg.CarrionRequireForest && !FEManager.Get().GetForestCell(deathPos, cfg).HasForest) return;

		float nowMs = GetGame().GetTime();
		float bonusMs = 0;
		if (PlayerBase.Cast(killer)) bonusMs = cfg.CarrionPlayerKillBonusSeconds * 1000.0;
		float expireMs = nowMs + cfg.CarrionSiteSeconds * 1000.0 + bonusMs;

		float mergeRadius = CARRION_MERGE_RADIUS;
		if (cfg.EnableCarrionCircleSpacing) mergeRadius = cfg.CarrionCircleSpacingMeters;
		for (int i = 0; i < m_Sites.Count(); i++)
		{
			FECarrionSite site = m_Sites[i];
			float dist = vector.Distance(site.Position, deathPos);
			if (dist <= mergeRadius)
			{
				if (dist > CARRION_MERGE_RADIUS) m_CarrionRefreshes++;
				if (expireMs > site.ExpireMs) site.ExpireMs = expireMs;
				return;
			}
		}

		if (m_Sites.Count() >= cfg.CarrionMaxSites) return;
		float firstFlockMs = nowMs + Math.RandomFloat(CARRION_FIRST_FLOCK_MIN_MS, CARRION_FIRST_FLOCK_MAX_MS);
		m_Sites.Insert(new FECarrionSite(deathPos, expireMs, firstFlockMs));
		m_CarrionNew++;
		FELog.Write("carrion site at " + deathPos.ToString());
	}

	// Raven flocks over active carrion sites. A player walking up to a carcass scatters the birds, which return once the area has been empty for a quiet period. Called once per scan
	void TickCarrion(FEConfigData cfg)
	{
		if (m_Sites.Count() == 0) return;

		float nowMs = GetGame().GetTime();
		float intervalMs = cfg.CarrionFlockIntervalSeconds * 1000.0;
		array<Man> players = new array<Man>;
		GetGame().GetPlayers(players);
		for (int i = m_Sites.Count() - 1; i >= 0; i--)
		{
			FECarrionSite site = m_Sites[i];
			if (nowMs >= site.ExpireMs)
			{
				m_Sites.Remove(i);
				continue;
			}

			if (cfg.EnableCarrionScatter && UpdateCarrionOccupants(site, players, cfg, nowMs)) continue;
			if (nowMs < site.ReadyMs || nowMs < site.NextFlockMs) continue;

			site.NextFlockMs = nowMs + intervalMs * Math.RandomFloat(CARRION_INTERVAL_MIN, CARRION_INTERVAL_MAX);
			if (!FEManager.Get().HasEventBudget(m_CarrionFlockTimes, cfg.CarrionMaxPerMinute)) continue;
			FEManager.Get().RecordEvent(m_CarrionFlockTimes);

			vector spawnPos = site.Position + CarrionFlockOffset(cfg);
			FEManager.Get().EmitFlock(spawnPos, cfg, "carrion", FEManager.FE_VARIANT_CARRION, site.ExpireMs - nowMs);
			site.HasFlocked = true;
			m_CarrionFlocks++;
		}
	}

	static vector CarrionFlockOffset(FEConfigData cfg)
	{
		return Vector(0, cfg.CarrionFlockHeight + Math.RandomFloat(-cfg.CarrionFlockHeightJitter, cfg.CarrionFlockHeightJitter), 0);
	}

	// Returns true while a player is inside the scatter radius, which holds the birds back. A player who enters triggers one scatter, but one who stays doesn't trigger it again.
	// They must leave and come back. When the area empties, the birds wait CarrionScatterQuietSeconds before returning
	private bool UpdateCarrionOccupants(FECarrionSite site, array<Man> players, FEConfigData cfg, float nowMs)
	{
		m_OccupantScratch.Clear();
		for (int i = 0; i < players.Count(); i++)
		{
			PlayerBase player = PlayerBase.Cast(players[i]);
			if (!player || !player.IsAlive() || !player.GetIdentity()) continue;
			if (vector.Distance(player.GetPosition(), site.Position) > cfg.CarrionScatterRadius) continue;
			m_OccupantScratch.Insert(player.GetIdentity().GetPlayerId());
		}

		if (m_OccupantScratch.Count() == 0)
		{
			if (site.Occupants.Count() > 0) site.ReadyMs = nowMs + cfg.CarrionScatterQuietSeconds * 1000.0;
			site.Occupants.Clear();
			return false;
		}

		bool newcomer = false;
		for (int j = 0; j < m_OccupantScratch.Count(); j++)
		{
			if (site.Occupants.Find(m_OccupantScratch[j]) == -1) newcomer = true;
		}

		site.Occupants.Clear();
		for (int k = 0; k < m_OccupantScratch.Count(); k++)
		{
			site.Occupants.Insert(m_OccupantScratch[k]);
		}

		if (newcomer && site.HasFlocked)
		{
			m_CarrionScatters++;
			BroadcastCarrionScatter(site.Position + Vector(0, cfg.CarrionFlockHeight, 0), cfg);
		}
		return true;
	}

	// Sends the scatter to players who can see the flock, so their circling birds lift off too
	private void BroadcastCarrionScatter(vector pos, FEConfigData cfg)
	{
		float reachMeters = Math.Clamp(cfg.NetworkBroadcastRadius, 50.0, FEManager.FE_MAX_CAW_RANGE);
		array<Man> players = new array<Man>;
		GetGame().GetPlayers(players);
		bool debugLogging = cfg.DebugLogging;

		for (int i = 0; i < players.Count(); i++)
		{
			PlayerBase player = PlayerBase.Cast(players[i]);
			if (!player || !player.GetIdentity()) continue;
			if (vector.Distance(player.GetPosition(), pos) > reachMeters) continue;

			ScriptRPC rpc = new ScriptRPC();
			rpc.Write(pos);
			rpc.Write(debugLogging);
			rpc.Send(player, FERPC.CARRION_SCATTER, true, player.GetIdentity());
		}
	}

	// Drops per-player state for players not seen recently. Called once per scan after the player loop
	void EndScan(float nowMs)
	{
		array<int> stale = new array<int>;
		for (int i = 0; i < m_Players.Count(); i++)
		{
			if (nowMs - m_Players.GetElement(i).SeenMs > PLAYER_STATE_TTL_MS) stale.Insert(m_Players.GetKey(i));
		}
		for (int s = 0; s < stale.Count(); s++)
		{
			m_Players.Remove(stale[s]);
		}
	}

	// Runs an admin-requested event at the first living player. Skips chance, cooldowns and enable flags, but still needs forest where the event requires it. Logs what happened
	void RunTestEvent(FEConfigData cfg)
	{
		if (!FileExist(TEST_EVENT_PATH)) return;

		string eventName = ReadTestEvent();
		DeleteFile(TEST_EVENT_PATH);
		if (eventName == "") return;
		m_TestEvents++;

		array<Man> players = new array<Man>;
		GetGame().GetPlayers(players);
		PlayerBase target;
		for (int i = 0; i < players.Count(); i++)
		{
			PlayerBase player = PlayerBase.Cast(players[i]);
			if (player && player.IsAlive() && player.GetIdentity())
			{
				target = player;
				break;
			}
		}
		if (!target)
		{
			FELog.Write("test event " + eventName + " skipped, no living player");
			return;
		}

		vector pos = target.GetPosition();
		float nowMs = GetGame().GetTime();
		FEWildlifeState state = GetState(target.GetIdentity().GetPlayerId(), nowMs);
		bool inForest = FEManager.Get().GetForestCell(pos, cfg).HasForest;

		if (eventName == "owl") TryOwls(state, pos, nowMs, cfg);
		else if (eventName == "wolf") TryWolves(state, pos, nowMs, cfg);
		else if (eventName == "chorus") TryChorus(state, pos, nowMs, cfg);
		else if (eventName == "snap" && inForest) BroadcastStickSnap(pos, false, cfg);
		else if (eventName == "snaprun" && inForest) BroadcastStickSnap(pos, true, cfg);
		else if (eventName == "flock") FEManager.Get().EmitFlock(pos + Vector(0, FEManager.FE_FLOCK_HEIGHT, 0), cfg, "test flock");
		else if (eventName == "alarm" && inForest) TestPreFlushAlarm(pos, cfg);
		else if (eventName == "preflush" && inForest) TestPreFlushSequence(pos, target.GetIdentity().GetPlayerId(), cfg);
		else if (eventName == "carrion") FEManager.Get().EmitFlock(pos + CarrionFlockOffset(cfg), cfg, "test carrion", FEManager.FE_VARIANT_CARRION, cfg.CarrionSiteSeconds * 1000.0);
		else if (eventName == "scatter") BroadcastCarrionScatter(pos + Vector(0, cfg.CarrionFlockHeight, 0), cfg);
		else
		{
			FELog.Write("test event '" + eventName + "' unknown, or needs a forest (snap, snaprun, owl, wolf, chorus, alarm, preflush)");
			return;
		}

		FELog.Write("test event " + eventName + " at " + pos.ToString() + " forest=" + inForest);
	}

	// One alarm cue at the player's spot, no pending state. Auditions the warning sound on its own
	private void TestPreFlushAlarm(vector pos, FEConfigData cfg)
	{
		FEManager.Get().TestBroadcastPreFlush(pos, 1, cfg, false);
	}

	// Full agitation sequence: starts a real pending flush at the player's spot so the commit or settle path runs for test
	private void TestPreFlushSequence(vector pos, int playerId, FEConfigData cfg)
	{
		FEManager.Get().TestStartAgitation(pos, playerId, cfg);
	}

	private string ReadTestEvent()
	{
		string line = "";
		FileHandle file = OpenFile(TEST_EVENT_PATH, FileMode.READ);
		if (file)
		{
			FGets(file, line);
			CloseFile(file);
		}
		line.ToLower();
		return line;
	}

	string TakeStats()
	{
		string msg = " stickSnaps=" + m_StickSnaps;
		msg += " owls=" + m_Owls;
		msg += " wolfPacks=" + m_WolfPacks;
		msg += " chorus=" + m_DawnChorus;
		msg += " carrionNew=" + m_CarrionNew;
		msg += " carrionFlocks=" + m_CarrionFlocks;
		msg += " carrionScatters=" + m_CarrionScatters;
		msg += " carrionRefreshes=" + m_CarrionRefreshes;
		msg += " carrionActive=" + m_Sites.Count();
		msg += " testEvents=" + m_TestEvents;

		m_StickSnaps = 0;
		m_Owls = 0;
		m_WolfPacks = 0;
		m_DawnChorus = 0;
		m_CarrionNew = 0;
		m_CarrionFlocks = 0;
		m_CarrionScatters = 0;
		m_CarrionRefreshes = 0;
		m_TestEvents = 0;
		return msg;
	}

	private FEWildlifeState GetState(int playerId, float nowMs)
	{
		if (!m_Players.Contains(playerId)) m_Players.Set(playerId, new FEWildlifeState(nowMs));
		FEWildlifeState state = m_Players.Get(playerId);
		state.SeenMs = nowMs;
		return state;
	}

	// Sends the snap to every player within reach, mover included. Running reaches farther than walking
	private void BroadcastStickSnap(vector pos, bool running, FEConfigData cfg)
	{
		float reachMeters = cfg.StickSnapWalkRadius;
		if (running) reachMeters = cfg.StickSnapRunRadius;
		array<Man> players = new array<Man>;
		GetGame().GetPlayers(players);
		bool debugLogging = cfg.DebugLogging;

		for (int i = 0; i < players.Count(); i++)
		{
			PlayerBase player = PlayerBase.Cast(players[i]);
			if (!player || !player.GetIdentity()) continue;
			if (vector.Distance(player.GetPosition(), pos) > reachMeters) continue;

			ScriptRPC rpc = new ScriptRPC();
			rpc.Write(pos);
			rpc.Write(running);
			rpc.Write(debugLogging);
			rpc.Send(player, FERPC.STICK_SNAP, true, player.GetIdentity());
		}
	}

	private int BroadcastWildlife(int kind, vector pos, int count, int gapMinMs, int gapMaxMs, int delayMs, FEConfigData cfg)
	{
		float reachMeters = Math.Clamp(cfg.NetworkBroadcastRadius, 50.0, FEManager.FE_MAX_CAW_RANGE);
		array<Man> players = new array<Man>;
		GetGame().GetPlayers(players);
		bool debugLogging = cfg.DebugLogging;
		int sent = 0;

		for (int i = 0; i < players.Count(); i++)
		{
			PlayerBase player = PlayerBase.Cast(players[i]);
			if (!player || !player.GetIdentity()) continue;
			if (vector.Distance(player.GetPosition(), pos) > reachMeters) continue;

			ScriptRPC rpc = new ScriptRPC();
			rpc.Write(kind);
			rpc.Write(pos);
			rpc.Write(count);
			rpc.Write(gapMinMs);
			rpc.Write(gapMaxMs);
			rpc.Write(delayMs);
			rpc.Write(debugLogging);
			rpc.Send(player, FERPC.WILDLIFE, true, player.GetIdentity());
			sent++;
		}
		return sent;
	}

	// --- CLIENT SIDE ---

	// One RPC starts a sequence. Owls play several hoots with gaps, wolves play one sound after delayMs
	void PlayClientCall(int kind, vector pos, int count, int gapMinMs, int gapMaxMs, int delayMs, bool debugLogging)
	{
		if (GetGame().IsDedicatedServer()) return;

		FEConfig.Get().DebugLogging = debugLogging;
		FEHootSequence seq = new FEHootSequence(kind, pos, count, gapMinMs, gapMaxMs);
		m_Sequences.Insert(seq);
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(seq.Next, delayMs, false);
	}

	// Client only. Plays a vanilla branch snap at the mover's position. Running uses the louder set
	void PlayStickSnapClient(vector pos, bool running, bool debugLogging)
	{
		if (GetGame().IsDedicatedServer()) return;

		FEConfig.Get().DebugLogging = debugLogging;
		string soundSet = "FE_StickSnapWalk_SoundSet";
		if (running) soundSet = "FE_StickSnapRun_SoundSet";
		EffectSound sound = SEffectManager.PlaySound(soundSet, pos);
		if (sound) sound.SetSoundAutodestroy(true);

		string soundState = "missing";
		if (sound) soundState = "ok";
		FELog.Write("stick snap running=" + running + " sound=" + soundState);
	}

	void PlayHootStep(FEHootSequence seq)
	{
		EffectSound sound = SEffectManager.PlaySound(GetSoundSet(seq.Kind), seq.Position);
		if (sound) sound.SetSoundAutodestroy(true);

		seq.Remaining--;
		string soundState = "missing";
		if (sound) soundState = "ok";
		FELog.Write("wildlife kind=" + seq.Kind + " left=" + seq.Remaining + " sound=" + soundState);

		if (seq.Remaining <= 0)
		{
			m_Sequences.RemoveItem(seq);
			return;
		}

		int gapMs = Math.RandomIntInclusive(seq.GapMinMs, seq.GapMaxMs);
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(seq.Next, gapMs, false);
	}

	string GetSoundSet(int kind)
	{
		if (kind == KIND_OWL) return GetRandomOwlSoundSet();
		if (kind == KIND_CHORUS) return "FE_Chorus_SoundSet";
		return GetRandomWolfSoundSet();
	}

	// Three variants (pitch and volume) so repeated hoots don't sound identical
	string GetRandomOwlSoundSet()
	{
		int variant = Math.RandomIntInclusive(0, 2);
		if (variant == 0) return "FE_Owl_SoundSet_Low";
		if (variant == 1) return "FE_Owl_SoundSet";
		return "FE_Owl_SoundSet_High";
	}

	string GetRandomWolfSoundSet()
	{
		int variant = Math.RandomIntInclusive(0, 2);
		if (variant == 0) return "FE_Wolf_SoundSet_Low";
		if (variant == 1) return "FE_Wolf_SoundSet";
		return "FE_Wolf_SoundSet_High";
	}
}
