modded class PlayerBase
{
	// The server sends TRIGGER_BIRDS to the player object, so the client receives it here.
	override void OnRPC(PlayerIdentity sender, int rpc_type, ParamsReadContext ctx)
	{
		super.OnRPC(sender, rpc_type, ctx);

		if (rpc_type == FERPC.TRIGGER_BIRDS)
		{
			vector spawnPos;
			bool debugLogging;
			int variant;
			float emissionStrength;
			float remainingMs;
			int circleStyle;
			if (!ctx.Read(spawnPos) || !ctx.Read(debugLogging) || !ctx.Read(variant) || !ctx.Read(emissionStrength) || !ctx.Read(remainingMs) || !ctx.Read(circleStyle)) return;

			FEManager.Get().PlayBirdEffectsClient(spawnPos, debugLogging, variant, emissionStrength, remainingMs, circleStyle);
			return;
		}

		if (rpc_type == FERPC.WILDLIFE)
		{
			int kind;
			vector pos;
			int count;
			int gapMinMs;
			int gapMaxMs;
			int delayMs;
			bool wildlifeDebug;
			if (!ctx.Read(kind) || !ctx.Read(pos) || !ctx.Read(count) || !ctx.Read(gapMinMs) || !ctx.Read(gapMaxMs) || !ctx.Read(delayMs) || !ctx.Read(wildlifeDebug)) return;

			FEWildlife.Get().PlayClientCall(kind, pos, count, gapMinMs, gapMaxMs, delayMs, wildlifeDebug);
			return;
		}

		if (rpc_type == FERPC.HINT)
		{
			string hint;
			if (ctx.Read(hint)) FEManager.Get().ShowHint(hint);
			return;
		}

		if (rpc_type == FERPC.STICK_SNAP)
		{
			vector snapPos;
			bool snapRunning;
			bool snapDebug;
			if (!ctx.Read(snapPos) || !ctx.Read(snapRunning) || !ctx.Read(snapDebug)) return;

			FEWildlife.Get().PlayStickSnapClient(snapPos, snapRunning, snapDebug);
		}

		if (rpc_type == FERPC.CARRION_SCATTER)
		{
			vector scatterPos;
			bool scatterDebug;
			if (!ctx.Read(scatterPos) || !ctx.Read(scatterDebug)) return;

			FEManager.Get().PlayCarrionScatter(scatterPos, scatterDebug);
		}

		if (rpc_type == FERPC.PRE_FLUSH)
		{
			vector treePos;
			int cueKind; // Named differently from the WILDLIFE 'kind' above: Enforce Script forbids re-declaring a name in the same method scope
			bool chain;
			bool preFlushDebug;
			if (!ctx.Read(treePos) || !ctx.Read(cueKind) || !ctx.Read(chain) || !ctx.Read(preFlushDebug)) return;

			FEManager.Get().PlayPreFlushCueClient(treePos, cueKind, chain, preFlushDebug);
		}
	}
}
